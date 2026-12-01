#include <catch2/catch_test_macros.hpp>
#include <erpl_adt/adt/adt_session.hpp>
#include <httplib.h>
#include "../../src/adt/http_transport.hpp"
#include <openssl/pem.h>
#include <openssl/x509v3.h>

#include <atomic>
#include <array>
#include <vector>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

#ifdef _WIN32
#include <windows.h>
#include <wincrypt.h>
#else
#include <cerrno>
#include <csignal>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

using namespace erpl_adt;

namespace {
// Fresh certificates make expiry tests independent of the date CI runs.
// This self-signed test identity is trusted explicitly by both TLS peers.
class TestIdentity {
public:
    explicit TestIdentity(long validity = 3600, const std::string& common_name = "localhost",
                          const std::string& alternative_names = "DNS:localhost,IP:127.0.0.1",
                          int key_type = EVP_PKEY_RSA) {
        const auto nonce = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
        directory_ = std::filesystem::temp_directory_path() / ("erpl-mtls-" + nonce);
        REQUIRE(std::filesystem::create_directory(directory_));
        cert = (directory_ / "cert.pem").string();
        key = (directory_ / "key.pem").string();
        const std::unique_ptr<EVP_PKEY_CTX, decltype(&EVP_PKEY_CTX_free)> context(
            EVP_PKEY_CTX_new_id(key_type, nullptr), EVP_PKEY_CTX_free);
        REQUIRE(context);
        REQUIRE(EVP_PKEY_keygen_init(context.get()) == 1);
        if (key_type == EVP_PKEY_RSA) REQUIRE(EVP_PKEY_CTX_set_rsa_keygen_bits(context.get(), 2048) == 1);
        EVP_PKEY* generated = nullptr;
        REQUIRE(EVP_PKEY_keygen(context.get(), &generated) == 1);
        const std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)> identity(generated, EVP_PKEY_free);
        const std::unique_ptr<X509, decltype(&X509_free)> certificate(X509_new(), X509_free);
        REQUIRE(certificate);
        REQUIRE(X509_set_version(certificate.get(), 2) == 1);
        REQUIRE(ASN1_INTEGER_set(X509_get_serialNumber(certificate.get()), 1) == 1);
        REQUIRE(X509_gmtime_adj(X509_getm_notBefore(certificate.get()), -7200));
        REQUIRE(X509_gmtime_adj(X509_getm_notAfter(certificate.get()), validity));
        REQUIRE(X509_set_pubkey(certificate.get(), identity.get()) == 1);
        auto* subject = X509_get_subject_name(certificate.get());
        REQUIRE(X509_NAME_add_entry_by_txt(subject, "CN", MBSTRING_ASC,
                                          reinterpret_cast<const unsigned char*>(common_name.c_str()), -1, -1, 0) == 1);
        REQUIRE(X509_set_issuer_name(certificate.get(), subject) == 1);
        AddExtension(certificate.get(), NID_basic_constraints, "critical,CA:TRUE");
        AddExtension(certificate.get(), NID_subject_alt_name, alternative_names.c_str());
        REQUIRE(X509_sign(certificate.get(), identity.get(), key_type == EVP_PKEY_ED25519 ? nullptr : EVP_sha256()) > 0);
        const std::unique_ptr<BIO, decltype(&BIO_free)> cert_file(BIO_new_file(cert.c_str(), "w"), BIO_free);
        const std::unique_ptr<BIO, decltype(&BIO_free)> key_file(BIO_new_file(key.c_str(), "w"), BIO_free);
        REQUIRE(cert_file);
        REQUIRE(key_file);
        REQUIRE(PEM_write_bio_X509(cert_file.get(), certificate.get()) == 1);
        REQUIRE(PEM_write_bio_PrivateKey(key_file.get(), identity.get(), nullptr, nullptr, 0, nullptr, nullptr) == 1);
    }
    ~TestIdentity() {
        std::error_code ignored;
        std::filesystem::remove_all(directory_, ignored);
    }
    std::string cert;
    std::string key;
private:
    static void AddExtension(X509* certificate, int nid, const char* value) {
        const std::unique_ptr<X509_EXTENSION, decltype(&X509_EXTENSION_free)> extension(
            X509V3_EXT_conf_nid(nullptr, nullptr, nid, value), X509_EXTENSION_free);
        REQUIRE(extension);
        REQUIRE(X509_add_ext(certificate, extension.get(), -1) == 1);
    }
    std::filesystem::path directory_;
};

class RunningServer {
public:
    explicit RunningServer(httplib::Server& server, std::optional<int> fixed_port = std::nullopt,
                           const char* bind_host = "127.0.0.1") : server_(server) {
        if (fixed_port) {
            port = *fixed_port;
            REQUIRE(server_.bind_to_port(bind_host, port));
        } else {
            port = server_.bind_to_any_port(bind_host);
            REQUIRE(port > 0);
        }
        thread_ = std::thread([this] { server_.listen_after_bind(); });
        server_.wait_until_ready();
    }
    ~RunningServer() {
        server_.stop();
        if (thread_.joinable()) thread_.join();
    }
    int port;
private:
    httplib::Server& server_;
    std::thread thread_;
};

AdtSessionOptions CertificateOptions(const TestIdentity& identity) {
    AdtSessionOptions options;
    options.client_certificate_path = identity.cert;
    options.client_key_path = identity.key;
    options.ca_certificate_path = identity.cert;
    options.connect_timeout = std::chrono::seconds(2);
    options.read_timeout = std::chrono::seconds(2);
    return options;
}

std::unique_ptr<AdtSession> Session(int port, bool https, const AdtSessionOptions& options) {
    return std::make_unique<AdtSession>("127.0.0.1", static_cast<uint16_t>(port), https,
        "AMBIENT_USER", "ambient-password", SapClient::Create("001").Value(), options);
}
} // namespace

TEST_CASE("Direct HTTPS uses DNS SAN identity without case sensitivity or CN override", "[adt][session][tls-hostname]") {
    std::string san = "DNS:LOCALHOST";
    bool accepted = true;
    SECTION("DNS names ignore case") {}
    SECTION("DNS SAN overrides a matching common name") {
        san = "DNS:unrelated.invalid";
        accepted = false;
    }
    TestIdentity identity(3600, accepted ? "unrelated.invalid" : "localhost", san);
    httplib::SSLServer server(identity.cert.c_str(), identity.key.c_str());
    REQUIRE(server.is_valid());
    std::atomic<int> calls{0};
    server.Get("/identity", [&](const httplib::Request&, httplib::Response& response) {
        ++calls;
        response.set_content("verified", "text/plain");
    });
    RunningServer running(server, std::nullopt, "localhost");
    AdtSessionOptions options;
    options.ca_certificate_path = identity.cert;
    auto transport = detail::CreateHttpTransport("localhost", static_cast<uint16_t>(running.port),
                                                 true, "", "", options);
    REQUIRE(transport.IsOk());
    detail::TransportRequest request;
    request.method = "GET";
    request.path = "/identity";
    const auto result = transport.Value()->Send(request);
    REQUIRE(result.IsOk() == accepted);
    if (accepted) CHECK(result.Value().body == "verified");
    else CHECK(result.Error().transport_failure_phase == TransportFailurePhase::Tls);
    CHECK(calls == (accepted ? 1 : 0));
}

TEST_CASE("mTLS authenticates with a client certificate and never sends Basic", "[adt][session][mtls]") {
    TestIdentity identity;
    httplib::SSLServer server(identity.cert.c_str(), identity.key.c_str(), identity.cert.c_str());
    REQUIRE(server.is_valid());
    std::atomic<int> calls{0};
    std::atomic<bool> authorization{false};
    server.Get("/sap/bc/adt/discovery", [&](const httplib::Request& request, httplib::Response& response) {
        ++calls;
        authorization = request.has_header("Authorization");
        response.set_content("<discovery/>", "application/xml");
    });
    RunningServer running(server);
    auto session = Session(running.port, true, CertificateOptions(identity));
    auto result = session->Get("/sap/bc/adt/discovery");
    REQUIRE(result.IsOk());
    CHECK(result.Value().status_code == 200);
    CHECK(result.Value().body == "<discovery/>");
    CHECK(calls == 1);
    CHECK_FALSE(authorization);
}

TEST_CASE("mTLS configuration fails before any plaintext request", "[adt][session][mtls]") {
    TestIdentity identity;
    auto options = CertificateOptions(identity);
    httplib::Server server;
    std::atomic<int> calls{0};
    server.Get(".*", [&](const httplib::Request&, httplib::Response&) { ++calls; });
    RunningServer running(server);
    auto session = Session(running.port, false, options);
    const auto result = session->Get("/sap/bc/adt/discovery");
    REQUIRE(result.IsErr());
    CHECK(result.Error().message.find("HTTPS") != std::string::npos);
    CHECK(calls == 0);
    CHECK(session->Post("/target", "body", "text/plain").IsErr());
    CHECK(session->Put("/target", "body", "text/plain").IsErr());
    CHECK(session->Delete("/target").IsErr());
    CHECK(session->FetchCsrfToken().IsErr());
    CHECK(session->Get("/sap/public/bc/icf/logoff").IsErr());
    CHECK(calls == 0);
}

TEST_CASE("mTLS invalid identity and trust never reach an HTTP handler", "[adt][session][mtls]") {
    TestIdentity identity;
    TestIdentity other;
    httplib::SSLServer server(identity.cert.c_str(), identity.key.c_str(), identity.cert.c_str());
    REQUIRE(server.is_valid());
    std::atomic<int> calls{0};
    server.Get(".*", [&](const httplib::Request&, httplib::Response&) { ++calls; });
    RunningServer running(server);
    auto options = CertificateOptions(identity);
    SECTION("missing key") { options.client_key_path.reset(); }
    SECTION("missing certificate") { options.client_certificate_path.reset(); }
    SECTION("unreadable certificate") { options.client_certificate_path = identity.cert + ".missing"; }
    SECTION("mismatched key") { options.client_key_path = other.key; }
    SECTION("untrusted client") {
        options.client_certificate_path = other.cert;
        options.client_key_path = other.key;
    }
    SECTION("untrusted server") { options.ca_certificate_path = other.cert; }
    SECTION("missing CA file") { options.ca_certificate_path = identity.cert + ".missing"; }
    SECTION("empty certificate") { options.client_certificate_path = ""; }
    SECTION("encrypted key cannot prompt") {
        std::ofstream key_file(other.key);
        key_file << "-----BEGIN ENCRYPTED PRIVATE KEY-----\n";
        key_file.close();
        options.client_key_path = other.key;
    }
    auto session = Session(running.port, true, options);
    const auto result = session->Get("/sap/bc/adt/discovery");
    REQUIRE(result.IsErr());
    CHECK(calls == 0);
}

TEST_CASE("mTLS rejects an expired server certificate", "[adt][session][mtls]") {
    TestIdentity expired(-60);
    TestIdentity client;
    httplib::SSLServer server(expired.cert.c_str(), expired.key.c_str(), client.cert.c_str());
    REQUIRE(server.is_valid());
    std::atomic<int> calls{0};
    server.Get(".*", [&](const httplib::Request&, httplib::Response&) { ++calls; });
    RunningServer running(server);
    auto options = CertificateOptions(client);
    options.ca_certificate_path = expired.cert;
    auto session = Session(running.port, true, options);
    const auto result = session->Get("/sap/bc/adt/discovery");
    REQUIRE(result.IsErr());
    CHECK(calls == 0);
}

TEST_CASE("mTLS carries CSRF and session cleanup without Basic credentials", "[adt][session][mtls]") {
    TestIdentity identity;
    httplib::SSLServer server(identity.cert.c_str(), identity.key.c_str(), identity.cert.c_str());
    REQUIRE(server.is_valid());
    std::atomic<bool> authorization{false};
    std::atomic<int> writes{0};
    std::atomic<int> logoffs{0};
    server.Get("/sap/bc/adt/discovery", [&](const httplib::Request& request, httplib::Response& response) {
        if (request.has_header("Authorization")) authorization = true;
        // Real SAP rejects this request with HTTP 400 when Accept is absent.
        if (request.get_header_value("Accept") != "*/*" ||
            request.get_header_value_count("Accept") != 1) {
            response.status = 400;
            response.set_content("Accept header missing or duplicated", "text/plain");
            return;
        }
        response.set_header("x-csrf-token", "certificate-token");
        response.set_header("Set-Cookie", "SAP_SESSIONID_TEST_001=test-session; Path=/; Secure");
        response.set_content("<discovery/>", "application/xml");
    });
    server.Post("/sap/bc/adt/test", [&](const httplib::Request& request, httplib::Response& response) {
        if (request.has_header("Authorization")) authorization = true;
        if (request.get_header_value("x-csrf-token") != "certificate-token" ||
            request.get_header_value("Cookie").find("test-session") == std::string::npos ||
            request.get_header_value("X-sap-adt-sessiontype") != "stateful") {
            response.status = 400;
            return;
        }
        ++writes;
        response.status = 201;
    });
    server.Get("/sap/public/bc/icf/logoff", [&](const httplib::Request& request, httplib::Response&) {
        if (request.has_header("Authorization")) authorization = true;
        if (request.get_header_value("Cookie").find("test-session") != std::string::npos) ++logoffs;
    });
    RunningServer running(server);
    {
        auto session = Session(running.port, true, CertificateOptions(identity));
        session->SetStateful(true);
        const auto result = session->Post("/sap/bc/adt/test", "<test/>", "application/xml");
        REQUIRE(result.IsOk());
        CHECK(result.Value().status_code == 201);
    }
    CHECK(writes == 1);
    CHECK(logoffs == 1);
    CHECK_FALSE(authorization);
}

TEST_CASE("Windows certificate mode never falls back to HTTP or PEM", "[adt][session][mtls][windows-certificate]") {
    AdtSessionOptions options;
    options.windows_certificate_thumbprint = std::string(40, 'A');
    SECTION("HTTPS required") {
        auto session = Session(1, false, options);
        const auto result = session->Get("/sap/bc/adt/discovery");
        REQUIRE(result.IsErr());
        CHECK(result.Error().message.find("HTTPS") != std::string::npos);
    }
    SECTION("PEM conflict") {
        options.client_certificate_path = "certificate.pem";
        options.client_key_path = "key.pem";
        auto session = Session(1, true, options);
        const auto result = session->Get("/sap/bc/adt/discovery");
        REQUIRE(result.IsErr());
        CHECK(result.Error().message.find("combine") != std::string::npos);
    }
#ifndef _WIN32
    SECTION("unsupported platform") {
        auto session = Session(1, true, options);
        const auto result = session->Get("/sap/bc/adt/discovery");
        REQUIRE(result.IsErr());
        CHECK(result.Error().message.find("Windows") != std::string::npos);
    }
#endif
}

#ifdef _WIN32
namespace {
// The test creates its own non-exportable key and removes both the certificate
// and key container. It never changes a Windows root trust store.
class WindowsTestIdentity {
public:
    WindowsTestIdentity() {
        try {
            Initialize();
        } catch (...) {
            Cleanup();
            throw;
        }
    }
    ~WindowsTestIdentity() { Cleanup(); }
    std::string thumbprint;
    std::string cert_path;
private:
    void Initialize() {
        container_ = L"erpl-adt-mtls-" + std::to_wstring(
            std::chrono::steady_clock::now().time_since_epoch().count());
        REQUIRE(CryptAcquireContextW(&provider_, container_.c_str(), MS_ENH_RSA_AES_PROV_W,
                                      PROV_RSA_AES, CRYPT_NEWKEYSET));
        REQUIRE(CryptGenKey(provider_, AT_KEYEXCHANGE, 2048U << 16, &key_));
        std::array<BYTE, 4096> exported{};
        DWORD export_size = static_cast<DWORD>(exported.size());
        CHECK_FALSE(CryptExportKey(key_, 0, PRIVATEKEYBLOB, 0, exported.data(), &export_size));
        const wchar_t subject[] = L"CN=erpl-adt non-exportable client";
        DWORD subject_size = 0;
        REQUIRE(CertStrToNameW(X509_ASN_ENCODING, subject, CERT_X500_NAME_STR,
                               nullptr, nullptr, &subject_size, nullptr));
        std::vector<BYTE> encoded_subject(subject_size);
        REQUIRE(CertStrToNameW(X509_ASN_ENCODING, subject, CERT_X500_NAME_STR,
                               nullptr, encoded_subject.data(), &subject_size, nullptr));
        CERT_NAME_BLOB subject_blob{};
        subject_blob.cbData = subject_size;
        subject_blob.pbData = encoded_subject.data();
        CRYPT_KEY_PROV_INFO provider_info{};
        provider_info.pwszContainerName = container_.data();
        provider_info.pwszProvName = const_cast<wchar_t*>(MS_ENH_RSA_AES_PROV_W);
        provider_info.dwProvType = PROV_RSA_AES;
        provider_info.dwKeySpec = AT_KEYEXCHANGE;
        // The Windows API defaults to SHA1RSA when this argument is null.
        // Modern TLS peers reject that signature even for a trusted test cert.
        CRYPT_ALGORITHM_IDENTIFIER signature{};
        signature.pszObjId = const_cast<char*>(szOID_RSA_SHA256RSA);
        certificate_ = CertCreateSelfSignCertificate(provider_, &subject_blob, 0,
            &provider_info, &signature, nullptr, nullptr, nullptr);
        REQUIRE(certificate_);
        store_ = CertOpenStore(CERT_STORE_PROV_SYSTEM_W, 0, 0, CERT_SYSTEM_STORE_CURRENT_USER, L"MY");
        REQUIRE(store_);
        REQUIRE(CertAddCertificateContextToStore(store_, certificate_, CERT_STORE_ADD_NEW, &stored_));
        std::array<BYTE, 20> hash{};
        DWORD hash_size = static_cast<DWORD>(hash.size());
        REQUIRE(CertGetCertificateContextProperty(certificate_, CERT_HASH_PROP_ID, hash.data(), &hash_size));
        const char hex[] = "0123456789ABCDEF";
        for (const auto byte : hash) {
            thumbprint += hex[byte >> 4];
            thumbprint += hex[byte & 15];
        }
        cert_path = (std::filesystem::temp_directory_path() /
            ("erpl-adt-public-" + thumbprint + ".pem")).string();
        const unsigned char* encoded = certificate_->pbCertEncoded;
        const std::unique_ptr<X509, decltype(&X509_free)> certificate(
            d2i_X509(nullptr, &encoded, static_cast<long>(certificate_->cbCertEncoded)), X509_free);
        REQUIRE(certificate);
        REQUIRE(X509_get_signature_nid(certificate.get()) == NID_sha256WithRSAEncryption);
        const std::unique_ptr<BIO, decltype(&BIO_free)> output(BIO_new_file(cert_path.c_str(), "w"), BIO_free);
        REQUIRE(output);
        REQUIRE(PEM_write_bio_X509(output.get(), certificate.get()) == 1);
    }
    void Cleanup() {
        if (stored_) CertDeleteCertificateFromStore(stored_);
        if (certificate_) CertFreeCertificateContext(certificate_);
        if (store_) CertCloseStore(store_, 0);
        if (key_) CryptDestroyKey(key_);
        if (provider_) CryptReleaseContext(provider_, 0);
        HCRYPTPROV deleted = 0;
        CryptAcquireContextW(&deleted, container_.c_str(), MS_ENH_RSA_AES_PROV_W,
                              PROV_RSA_AES, CRYPT_DELETEKEYSET);
        std::error_code ignored;
        std::filesystem::remove(cert_path, ignored);
    }
    std::wstring container_;
    HCRYPTPROV provider_ = 0;
    HCRYPTKEY key_ = 0;
    PCCERT_CONTEXT certificate_ = nullptr;
    PCCERT_CONTEXT stored_ = nullptr;
    HCERTSTORE store_ = nullptr;
};
} // namespace

TEST_CASE("Windows store certificate uses a non-exportable key for TLS and session cleanup",
          "[adt][session][mtls][windows-certificate]") {
    TestIdentity server_identity;
    WindowsTestIdentity client;
    httplib::SSLServer server(server_identity.cert.c_str(), server_identity.key.c_str(), client.cert_path.c_str());
    REQUIRE(server.is_valid());
    std::atomic<bool> authorization{false};
    std::atomic<int> logoffs{0};
    server.Get("/sap/bc/adt/discovery", [&](const httplib::Request& request, httplib::Response& response) {
        if (request.has_header("Authorization")) authorization = true;
        if (request.get_header_value("Accept") != "*/*" ||
            request.get_header_value_count("Accept") != 1) {
            response.status = 400;
            response.set_content("Accept header missing or duplicated", "text/plain");
            return;
        }
        response.set_header("x-csrf-token", "native-token");
        response.set_header("Set-Cookie", "SAP_SESSIONID_TEST_001=native-session; Path=/; Secure");
        response.set_header("Set-Cookie", "sap-contextid=native-context; Path=/; Secure");
        response.set_content("<discovery/>", "application/xml");
    });
    server.Post("/sap/bc/adt/test", [&](const httplib::Request& request, httplib::Response& response) {
        if (request.has_header("Authorization")) authorization = true;
        const auto cookie = request.get_header_value("Cookie");
        if (request.get_header_value("Accept") != "*/*" ||
            request.get_header_value("x-csrf-token") != "native-token" ||
            cookie.find("native-session") == std::string::npos ||
            cookie.find("native-context") == std::string::npos) {
            response.status = 400;
            return;
        }
        response.set_content(request.body, "application/octet-stream");
    });
    server.Get("/sap/bc/adt/vendor", [&](const httplib::Request& request, httplib::Response& response) {
        if (request.get_header_value_count("Accept") != 1 ||
            request.get_header_value("Accept") != "application/vnd.sap.adt.test") {
            response.status = 400;
        }
    });
    server.Get("/sap/public/bc/icf/logoff", [&](const httplib::Request& request, httplib::Response&) {
        if (request.has_header("Authorization")) authorization = true;
        ++logoffs;
    });
    RunningServer running(server);
    {
        AdtSessionOptions options;
        options.windows_certificate_thumbprint = client.thumbprint;
        options.disable_tls_verify = true; // Only this ephemeral local server certificate.
        auto session = Session(running.port, true, options);
        const auto discovery = session->Get("/sap/bc/adt/discovery");
        INFO((discovery.IsErr() ? discovery.Error().ToString() : "discovery succeeded"));
        REQUIRE(discovery.IsOk());
        REQUIRE(discovery.Value().status_code == 200);
        const auto vendor = session->Get("/sap/bc/adt/vendor", {{"aCcEpT", "application/vnd.sap.adt.test"}});
        REQUIRE(vendor.IsOk());
        REQUIRE(vendor.Value().status_code == 200);
        session->SetStateful(true);
        const std::string body("a\0b", 3);
        const auto result = session->Post("/sap/bc/adt/test", body, "application/octet-stream");
        INFO((result.IsErr() ? result.Error().ToString() : "request succeeded"));
        REQUIRE(result.IsOk());
        CHECK(result.Value().status_code == 200);
        CHECK(result.Value().body == body);
    }
    CHECK_FALSE(authorization);
    CHECK(logoffs == 1);
}
#endif

TEST_CASE("Certificate session files cannot import another authentication identity", "[adt][session][mtls][session-binding]") {
    TestIdentity identity;
    TestIdentity other;
    const auto path = identity.cert + ".session";
    auto options = CertificateOptions(identity);
    auto session = Session(50001, true, options);
    SECTION("unbound legacy cookies") {
        std::ofstream saved(path);
        saved << "{\"cookies\":{\"SAP_SESSIONID_TEST_001\":\"wrong-user\"}}";
        saved.close();
        const auto loaded = session->LoadSession(path);
        REQUIRE(loaded.IsErr());
    }
    SECTION("Basic session") {
        auto basic = Session(50001, true, AdtSessionOptions{});
        REQUIRE(basic->SaveSession(path).IsOk());
        REQUIRE(session->LoadSession(path).IsErr());
    }
    SECTION("another certificate") {
        auto different = Session(50001, true, CertificateOptions(other));
        REQUIRE(different->SaveSession(path).IsOk());
        REQUIRE(session->LoadSession(path).IsErr());
    }
    SECTION("another origin") {
        auto different = Session(50002, true, options);
        REQUIRE(different->SaveSession(path).IsOk());
        REQUIRE(session->LoadSession(path).IsErr());
    }
    SECTION("same certificate and origin") {
        REQUIRE(session->SaveSession(path).IsOk());
        auto same = Session(50001, true, options);
        REQUIRE(same->LoadSession(path).IsOk());
    }
}

TEST_CASE("HTTP terminal session recovery occurs only between operations after cleanup", "[adt][session][mtls][recovery]") {
    bool with_cookie = false;
    bool fail_first_logoff = false;
    SECTION("no cookie") {}
    SECTION("cookie cleanup") { with_cookie = true; }
    SECTION("failed cleanup preserves latch") { with_cookie = true; fail_first_logoff = true; }
    httplib::Server server;
    std::atomic<int> calls{0};
    std::atomic<int> logoffs{0};
    server.Get("/test", [&](const httplib::Request&, httplib::Response& response) {
        if (++calls == 1) {
            response.status = 429;
            response.set_content("Too Many Logons", "text/plain");
            if (with_cookie) response.set_header("Set-Cookie", "SAP_SESSIONID_TEST_001=held; Path=/");
        } else {
            response.set_content("recovered", "text/plain");
        }
    });
    server.Get("/sap/public/bc/icf/logoff", [&](const httplib::Request&, httplib::Response& response) {
        if (++logoffs == 1 && fail_first_logoff) response.status = 503;
    });
    RunningServer running(server);
    auto session = Session(running.port, false, AdtSessionOptions{});
    const auto first = session->Get("/test");
    REQUIRE(first.IsOk());
    CHECK(first.Value().status_code == 429);
    const auto stopped = session->Get("/test");
    REQUIRE(stopped.IsErr());
    CHECK(stopped.Error().IsSessionFailure());
    CHECK(calls == 1);
    session->RecoverForNextOperation();
    if (fail_first_logoff) {
        CHECK(session->Get("/test").IsErr());
        CHECK(calls == 1);
        session->RecoverForNextOperation();
    }
    const auto recovered = session->Get("/test");
    REQUIRE(recovered.IsOk());
    CHECK(recovered.Value().body == "recovered");
    CHECK(logoffs == (with_cookie ? (fail_first_logoff ? 2 : 1) : 0));
}

TEST_CASE("HTTP exchange confines absolute locations to the configured origin", "[adt][session][mtls][origin]") {
    httplib::Server server;
    std::atomic<int> calls{0};
    server.Get(".*", [&](const httplib::Request& request, httplib::Response& response) {
        ++calls;
        response.set_content(request.path, "text/plain");
    });
    RunningServer running(server);
    auto session = Session(running.port, false, AdtSessionOptions{});
    const auto base = "http://127.0.0.1:" + std::to_string(running.port);
    SECTION("same-origin absolute location") {
        const auto response = session->Get(base + "/poll?state=1");
        REQUIRE(response.IsOk());
        CHECK(response.Value().body == "/poll");
        CHECK(calls == 1);
    }
    SECTION("another origin") {
        CHECK(session->Get("http://elsewhere.invalid/poll").IsErr());
        CHECK(calls == 0);
    }
    SECTION("changed port") {
        CHECK(session->Get("http://127.0.0.1:1/poll").IsErr());
        CHECK(calls == 0);
    }
    SECTION("scheme relative location") {
        CHECK(session->Get("//elsewhere.invalid/poll").IsErr());
        CHECK(calls == 0);
    }
}

TEST_CASE("mTLS absolute locations preserve HTTPS and reject downgrade", "[adt][session][mtls][origin]") {
    TestIdentity identity;
    httplib::SSLServer server(identity.cert.c_str(), identity.key.c_str(), identity.cert.c_str());
    REQUIRE(server.is_valid());
    std::atomic<int> calls{0};
    server.Get("/poll", [&](const httplib::Request&, httplib::Response& response) {
        ++calls;
        response.set_content("complete", "text/plain");
    });
    RunningServer running(server);
    auto session = Session(running.port, true, CertificateOptions(identity));
    const auto address = "127.0.0.1:" + std::to_string(running.port) + "/poll";
    const auto response = session->Get("https://" + address);
    REQUIRE(response.IsOk());
    CHECK(response.Value().body == "complete");
    CHECK(session->Get("http://" + address).IsErr());
    CHECK(calls == 1);
}

TEST_CASE("Expired PEM identity gives renewal guidance and recovers after replacement", "[adt][session][mtls][renewal]") {
    TestIdentity expired(-60);
    TestIdentity renewed;
    httplib::SSLServer server(renewed.cert.c_str(), renewed.key.c_str(), renewed.cert.c_str());
    REQUIRE(server.is_valid());
    server.Get("/test", [](const httplib::Request&, httplib::Response& response) {
        response.set_content("renewed identity", "text/plain");
    });
    RunningServer running(server);
    auto options = CertificateOptions(expired);
    options.ca_certificate_path = renewed.cert;
    auto session = Session(running.port, true, options);
    const auto failure = session->Get("/test");
    REQUIRE(failure.IsErr());
    CHECK(failure.Error().category == ErrorCategory::Authentication);
    CHECK(failure.Error().message.find("expired") != std::string::npos);
    CHECK(failure.Error().message.find("renew") != std::string::npos);
    std::filesystem::copy_file(renewed.cert, expired.cert, std::filesystem::copy_options::overwrite_existing);
    std::filesystem::copy_file(renewed.key, expired.key, std::filesystem::copy_options::overwrite_existing);
    session->RecoverForNextOperation();
    const auto recovered = session->Get("/test");
    REQUIRE(recovered.IsOk());
    CHECK(recovered.Value().body == "renewed identity");
}

TEST_CASE("PEM rotation ends the old context before authenticating with the new identity", "[adt][session][mtls][renewal]") {
    TestIdentity original;
    TestIdentity replacement(3600, "replacement");
    TestIdentity server_identity;
    // Trust both test client identities, which have distinct public keys.
    const auto trust = server_identity.cert + ".clients";
    {
        std::ofstream bundle(trust);
        std::ifstream first(original.cert);
        std::ifstream second(replacement.cert);
        bundle << first.rdbuf() << second.rdbuf();
    }
    httplib::SSLServer server(server_identity.cert.c_str(), server_identity.key.c_str(), trust.c_str());
    REQUIRE(server.is_valid());
    std::atomic<int> logoffs{0};
    std::string original_peer;
    std::string replacement_peer;
    std::mutex peer_mutex;
    std::atomic<bool> clean_rotation{false};
    server.Get("/test", [&](const httplib::Request& request, httplib::Response& response) {
        const std::unique_ptr<X509, decltype(&X509_free)> peer(SSL_get1_peer_certificate(request.ssl), X509_free);
        unsigned char digest[EVP_MAX_MD_SIZE]{};
        unsigned int length = 0;
        if (!peer || X509_digest(peer.get(), EVP_sha256(), digest, &length) != 1) {
            response.status = 500;
            return;
        }
        const std::string fingerprint(reinterpret_cast<const char*>(digest), length);
        const std::lock_guard<std::mutex> lock(peer_mutex);
        if (original_peer.empty()) original_peer = fingerprint;
        else {
            replacement_peer = fingerprint;
            clean_rotation = request.get_header_value("Cookie").find("old-context") == std::string::npos && logoffs == 1;
        }
        response.set_header("Set-Cookie", "SAP_SESSIONID_TEST_001=old-context; Path=/; Secure");
        response.set_content("ok", "text/plain");
    });
    server.Get("/sap/public/bc/icf/logoff", [&](const httplib::Request&, httplib::Response&) { ++logoffs; });
    RunningServer running(server);
    auto options = CertificateOptions(original);
    options.ca_certificate_path = server_identity.cert;
    auto session = Session(running.port, true, options);
    REQUIRE(session->Get("/test").IsOk());
    std::filesystem::copy_file(replacement.cert, original.cert, std::filesystem::copy_options::overwrite_existing);
    std::filesystem::copy_file(replacement.key, original.key, std::filesystem::copy_options::overwrite_existing);
    session->RecoverForNextOperation();
    REQUIRE(session->Get("/test").IsOk());
    const std::lock_guard<std::mutex> lock(peer_mutex);
    CHECK_FALSE(replacement_peer.empty());
    CHECK(replacement_peer != original_peer);
    CHECK(clean_rotation);
}

#ifndef _WIN32
TEST_CASE("Rejected save destination takes back loaded session logoff ownership", "[adt][session][atomic-persistence]") {
    TestIdentity files;
    const auto path = files.cert + ".session";
    httplib::Server server;
    std::atomic<int> logoffs{0};
    server.Get("/test", [](const httplib::Request&, httplib::Response& response) {
        response.set_header("Set-Cookie", "SAP_SESSIONID_TEST_001=owned; Path=/");
    });
    server.Get("/sap/public/bc/icf/logoff", [&](const httplib::Request&, httplib::Response&) { ++logoffs; });
    RunningServer running(server);
    {
        auto session = Session(running.port, false, {});
        REQUIRE(session->Get("/test").IsOk());
        REQUIRE(session->SaveSession(path).IsOk());
    }
    CHECK(logoffs == 0);
    std::string destination;
    SECTION("device destination") {
        if (!std::filesystem::exists("/dev/full")) SKIP("No /dev/full fixture");
        destination = "/dev/full";
    }
    SECTION("symlink destination") {
        destination = path + ".link";
        std::filesystem::create_symlink(path, destination);
    }
    std::ifstream before_file(path);
    const std::string before((std::istreambuf_iterator<char>(before_file)), std::istreambuf_iterator<char>());
    before_file.close();
    {
        auto session = Session(running.port, false, {});
        REQUIRE(session->LoadSession(path).IsOk());
        REQUIRE(session->Get("/test").IsOk());
        CHECK(session->SaveSession(destination).IsErr());
    }
    CHECK(logoffs == 1);
    std::ifstream after_file(path);
    const std::string after((std::istreambuf_iterator<char>(after_file)), std::istreambuf_iterator<char>());
    CHECK(after == before);
    if (destination != "/dev/full") CHECK(std::filesystem::is_symlink(destination));
}

TEST_CASE("Session persistence replaces the file atomically instead of truncating it", "[adt][session][atomic-persistence]") {
    TestIdentity files;
    const auto path = files.cert + ".session";
    auto session = Session(1, false, {});
    REQUIRE(session->SaveSession(path).IsOk());
    std::ifstream previous(path);
    const std::string before((std::istreambuf_iterator<char>(previous)), std::istreambuf_iterator<char>());
    previous.clear();
    previous.seekg(0);
    session->SetStateful(true);
    REQUIRE(session->SaveSession(path).IsOk());
    const std::string old_contents((std::istreambuf_iterator<char>(previous)), std::istreambuf_iterator<char>());
    CHECK(old_contents == before);
    std::ifstream current(path);
    const std::string new_contents((std::istreambuf_iterator<char>(current)), std::istreambuf_iterator<char>());
    CHECK(new_contents != before);
    CHECK(std::filesystem::status(path).permissions() == (std::filesystem::perms::owner_read | std::filesystem::perms::owner_write));
}

TEST_CASE("Partial session writes preserve the old file and remove the temporary file", "[adt][session][atomic-persistence]") {
    TestIdentity files;
    const auto path = files.cert + ".session";
    auto session = Session(1, false, {});
    REQUIRE(session->SaveSession(path).IsOk());
    std::ifstream previous(path);
    const std::string before((std::istreambuf_iterator<char>(previous)), std::istreambuf_iterator<char>());
    previous.close();
    const auto directory = std::filesystem::path(path).parent_path();
    const auto file_count = std::distance(std::filesystem::directory_iterator(directory), std::filesystem::directory_iterator{});
    const auto child = fork();
    REQUIRE(child >= 0);
    if (child == 0) {
        // Limit only this disposable child. No global process state or device
        // is changed in the test runner; the old file is already larger than 32.
        struct rlimit limit {};
        if (getrlimit(RLIMIT_FSIZE, &limit) != 0) _exit(2);
        limit.rlim_cur = 32;
        if (setrlimit(RLIMIT_FSIZE, &limit) != 0) _exit(3);
        if (std::signal(SIGXFSZ, SIG_IGN) == SIG_ERR) _exit(4);
        const auto saved = session->SaveSession(path);
        _exit(saved.IsErr() ? 0 : 5);
    }
    int status = 0;
    pid_t waited;
    do { waited = waitpid(child, &status, 0); } while (waited < 0 && errno == EINTR);
    REQUIRE(waited == child);
    REQUIRE(WIFEXITED(status));
    CHECK(WEXITSTATUS(status) == 0);
    std::ifstream current(path);
    const std::string after((std::istreambuf_iterator<char>(current)), std::istreambuf_iterator<char>());
    CHECK(after == before);
    CHECK(std::distance(std::filesystem::directory_iterator(directory), std::filesystem::directory_iterator{}) == file_count);
}

TEST_CASE("Rejected device destination retains destructor logoff ownership", "[adt][session][persistence-write]") {
    if (!std::filesystem::exists("/dev/full")) {
        SKIP("This POSIX platform has no /dev/full device-rejection fixture");
    }
    const auto original_permissions = std::filesystem::status("/dev/full").permissions();
    httplib::Server server;
    std::atomic<int> logoffs{0};
    server.Get("/test", [](const httplib::Request&, httplib::Response& response) {
        response.set_header("Set-Cookie", "SAP_SESSIONID_TEST_001=owned-context; Path=/");
    });
    server.Get("/sap/public/bc/icf/logoff", [&](const httplib::Request&, httplib::Response&) { ++logoffs; });
    RunningServer running(server);
    {
        auto session = Session(running.port, false, AdtSessionOptions{});
        REQUIRE(session->Get("/test").IsOk());
        const auto saved = session->SaveSession("/dev/full");
        CHECK(saved.IsErr());
    }
    CHECK(logoffs == 1);
    CHECK(std::filesystem::status("/dev/full").permissions() == original_permissions);
}
#endif


TEST_CASE("HTTP transport returns only verified TLS channel bindings and pins before sending", "[adt][session][negotiate][tls-binding]") {
    TestIdentity identity;
    httplib::SSLServer server(identity.cert.c_str(), identity.key.c_str());
    REQUIRE(server.is_valid());
    std::atomic<int> calls{0};
    server.Get("/probe", [&](const httplib::Request&, httplib::Response& response) {
        ++calls;
        response.status = 401;
        response.set_header("WWW-Authenticate", "Negotiate");
    });
    RunningServer running(server);
    AdtSessionOptions options;
    options.ca_certificate_path = identity.cert;
    auto created = detail::CreateHttpTransport("127.0.0.1", static_cast<uint16_t>(running.port), true, "", "", options);
    REQUIRE(created.IsOk());
    auto transport = std::move(created).Value();
    detail::TransportRequest request;
    request.method = "GET";
    request.path = "/probe";
    request.require_tls_channel_binding = true;
    const auto first = transport->Send(request);
    INFO((first.IsErr() ? first.Error().message : "TLS request succeeded"));
    REQUIRE(first.IsOk());
    REQUIRE(first.Value().tls_server_end_point);
    CHECK(first.Value().tls_server_end_point->size() == 32);
    const std::unique_ptr<BIO, decltype(&BIO_free)> pem(BIO_new_file(identity.cert.c_str(), "rb"), BIO_free);
    REQUIRE(pem);
    const std::unique_ptr<X509, decltype(&X509_free)> leaf(PEM_read_bio_X509(pem.get(), nullptr, nullptr, nullptr), X509_free);
    REQUIRE(leaf);
    std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
    unsigned int length = 0;
    REQUIRE(X509_digest(leaf.get(), EVP_sha256(), digest.data(), &length) == 1);
    CHECK(*first.Value().tls_server_end_point == std::string(reinterpret_cast<const char*>(digest.data()), length));
    request.expected_tls_server_end_point = first.Value().tls_server_end_point;
    request.headers.emplace_back("Authorization", "Negotiate test-token");
    CHECK(transport->Send(request).IsOk());
    CHECK(calls == 2);
    request.expected_tls_server_end_point = std::string(32, 'x');
    CHECK(transport->Send(request).IsErr());
    CHECK(calls == 2);
}

TEST_CASE("HTTP transport refuses channel binding without verified TLS before sending", "[adt][session][negotiate][tls-binding]") {
    httplib::Server server;
    std::atomic<int> calls{0};
    server.Get("/probe", [&](const httplib::Request&, httplib::Response& response) { ++calls; response.status = 401; });
    RunningServer running(server);
    auto created = detail::CreateHttpTransport("127.0.0.1", static_cast<uint16_t>(running.port), false, "", "", {});
    REQUIRE(created.IsOk());
    detail::TransportRequest request;
    request.method = "GET";
    request.path = "/probe";
    request.require_tls_channel_binding = true;
    CHECK(created.Value()->Send(request).IsErr());
    CHECK(calls == 0);
}


TEST_CASE("Channel binding pin rejects a different trusted certificate on reconnect", "[adt][session][negotiate][tls-binding]") {
    TestIdentity first_identity;
    TestIdentity second_identity(3600, "replacement-root");
    const auto bundle = (std::filesystem::path(first_identity.cert).parent_path() / "both.pem").string();
    {
        std::ofstream output(bundle);
        std::ifstream first(first_identity.cert);
        std::ifstream second(second_identity.cert);
        output << first.rdbuf() << second.rdbuf();
    }
    AdtSessionOptions options;
    options.ca_certificate_path = bundle;
    std::unique_ptr<detail::IHttpTransport> transport;
    detail::TransportRequest request;
    request.method = "GET";
    request.path = "/probe";
    request.require_tls_channel_binding = true;
    std::optional<int> port;
    {
        httplib::SSLServer server(first_identity.cert.c_str(), first_identity.key.c_str());
        server.Get("/probe", [](const httplib::Request&, httplib::Response& response) { response.status = 401; });
        RunningServer running(server);
        port = running.port;
        auto created = detail::CreateHttpTransport("127.0.0.1", static_cast<uint16_t>(*port), true, "", "", options);
        REQUIRE(created.IsOk());
        transport = std::move(created).Value();
        const auto initial = transport->Send(request);
        INFO((initial.IsErr() ? initial.Error().message : "TLS request succeeded"));
        REQUIRE(initial.IsOk());
        REQUIRE(initial.Value().tls_server_end_point);
        request.expected_tls_server_end_point = initial.Value().tls_server_end_point;
    }
    {
    httplib::SSLServer server(second_identity.cert.c_str(), second_identity.key.c_str());
    std::atomic<int> calls{0};
    server.Get("/probe", [&](const httplib::Request&, httplib::Response& response) { ++calls; response.status = 401; });
    RunningServer replacement(server, port);
    // Positive control: the replacement certificate is trusted independently.
    auto control = detail::CreateHttpTransport("127.0.0.1", static_cast<uint16_t>(*port), true, "", "", options);
    REQUIRE(control.IsOk());
    auto unpinned = request;
    unpinned.expected_tls_server_end_point.reset();
    const auto control_response = control.Value()->Send(unpinned);
    INFO((control_response.IsErr() ? control_response.Error().message : "TLS control succeeded"));
    REQUIRE(control_response.IsOk());
    REQUIRE(calls == 1);
    request.headers.emplace_back("Authorization", "Negotiate must-not-reach-replacement");
    const auto rejected = transport->Send(request);
    REQUIRE(rejected.IsErr());
    CHECK(rejected.Error().category == ErrorCategory::Authentication);
    CHECK(rejected.Error().message.find("certificate changed") != std::string::npos);
    CHECK(calls == 1);
    }
    // A failed handshake must not leave the replacement's unverified binding
    // poisoning a subsequent connection to the original trusted certificate.
    httplib::SSLServer restored(first_identity.cert.c_str(), first_identity.key.c_str());
    restored.Get("/probe", [](const httplib::Request&, httplib::Response& response) { response.status = 401; });
    RunningServer restored_running(restored, port);
    CHECK(transport->Send(request).IsOk());
}

TEST_CASE("Channel binding cannot override TLS verification", "[adt][session][negotiate][tls-binding]") {
    bool mismatch = false;
    bool empty_pin = false;
    bool trust = false;
    AdtSessionOptions options;
    SECTION("untrusted certificate") {}
    SECTION("hostname mismatch") { mismatch = true; trust = true; }
    SECTION("empty pin") { empty_pin = true; trust = true; }
    SECTION("verification explicitly disabled") { options.disable_tls_verify = true; }
    TestIdentity identity(3600, "localhost", mismatch ? "DNS:localhost" : "DNS:localhost,IP:127.0.0.1");
    httplib::SSLServer server(identity.cert.c_str(), identity.key.c_str());
    std::atomic<int> calls{0};
    server.Get("/probe", [&](const httplib::Request&, httplib::Response& response) { ++calls; response.status = 401; });
    RunningServer running(server);
    if (trust) options.ca_certificate_path = identity.cert;
    auto created = detail::CreateHttpTransport("127.0.0.1", static_cast<uint16_t>(running.port), true, "", "", options);
    REQUIRE(created.IsOk());
    detail::TransportRequest request;
    request.method = "GET";
    request.path = "/probe";
    request.require_tls_channel_binding = true;
    if (empty_pin) request.expected_tls_server_end_point = "";
    request.headers.emplace_back("Authorization", "Negotiate must-not-be-sent");
    const auto rejected = created.Value()->Send(request);
    REQUIRE(rejected.IsErr());
    INFO(rejected.Error().message);
    CHECK(rejected.Error().transport_failure_phase == TransportFailurePhase::Tls);
    CHECK(calls == 0);
}


TEST_CASE("A reconnect without a derivable binding cannot reuse the previous certificate digest", "[adt][session][negotiate][tls-binding]") {
    TestIdentity rsa;
    TestIdentity ed25519(3600, "ed25519-root", "DNS:localhost,IP:127.0.0.1", EVP_PKEY_ED25519);
    const auto bundle = (std::filesystem::path(rsa.cert).parent_path() / "both.pem").string();
    {
        std::ofstream output(bundle);
        std::ifstream first(rsa.cert);
        std::ifstream second(ed25519.cert);
        output << first.rdbuf() << second.rdbuf();
    }
    AdtSessionOptions options;
    options.ca_certificate_path = bundle;
    std::unique_ptr<detail::IHttpTransport> transport;
    detail::TransportRequest request;
    request.method = "GET";
    request.path = "/probe";
    request.require_tls_channel_binding = true;
    std::optional<int> port;
    {
        httplib::SSLServer server(rsa.cert.c_str(), rsa.key.c_str());
        server.Get("/probe", [](const httplib::Request&, httplib::Response& response) {
            response.status = 401;
            response.set_header("Connection", "close");
        });
        RunningServer running(server);
        port = running.port;
        auto created = detail::CreateHttpTransport("127.0.0.1", static_cast<uint16_t>(*port), true, "", "", options);
        REQUIRE(created.IsOk());
        transport = std::move(created).Value();
        const auto initial = transport->Send(request);
        INFO((initial.IsErr() ? initial.Error().message : "TLS request succeeded"));
        REQUIRE(initial.IsOk());
        REQUIRE(initial.Value().tls_server_end_point);
        request.expected_tls_server_end_point = initial.Value().tls_server_end_point;
    }
    httplib::SSLServer server(ed25519.cert.c_str(), ed25519.key.c_str());
    std::atomic<int> calls{0};
    server.Get("/probe", [&](const httplib::Request&, httplib::Response& response) { ++calls; response.set_content("ok", "text/plain"); });
    RunningServer replacement(server, port);
    auto unbound = request;
    unbound.require_tls_channel_binding = false;
    unbound.expected_tls_server_end_point.reset();
    REQUIRE(transport->Send(unbound).IsOk());
    REQUIRE(calls == 1);
    request.headers.emplace_back("Authorization", "Negotiate must-not-reuse-old-binding");
    CHECK(transport->Send(request).IsErr());
    CHECK(calls == 1);
    transport.reset();
}
