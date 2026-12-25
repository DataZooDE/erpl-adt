#include <erpl_adt/adt/adt_session.hpp>
#include "adt_utils.hpp"
#include "http_transport.hpp"
#include "tls_channel_binding.hpp"
#include "gss_negotiate_context.hpp"
#include <erpl_adt/adt/bw_hints.hpp>
#include <erpl_adt/core/log.hpp>

#include <httplib.h>
#include <nlohmann/json.hpp>
#include <openssl/rand.h>
#include <openssl/err.h>
#include <openssl/x509v3.h>
#include <mutex>

#include <algorithm>
#include <array>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <thread>
#include <vector>

#include <fcntl.h>
#include <sys/stat.h>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <io.h>
#include <share.h>
#else
#include <unistd.h>
#endif

namespace erpl_adt {

namespace {

class TemporarySessionPath {
public:
    explicit TemporarySessionPath(std::filesystem::path path) : path_(std::move(path)) {}
    ~TemporarySessionPath() {
        std::error_code ignored;
        std::filesystem::remove(path_, ignored);
    }
private:
    std::filesystem::path path_;
};

Result<void, std::string> PersistSessionAtomically(const std::string& path, const std::string& contents) {
    using Outcome = Result<void, std::string>;
    const auto target = std::filesystem::u8path(path);
    std::error_code error;
    const auto status = std::filesystem::symlink_status(target, error);
    if (error && error != std::errc::no_such_file_or_directory) {
        return Outcome::Err("Cannot inspect session file: " + error.message());
    }
    if (std::filesystem::exists(status) && !std::filesystem::is_regular_file(status)) {
        return Outcome::Err("Session destination must be a regular file, not a symlink or device");
    }
    std::array<unsigned char, 16> random{};
    if (RAND_bytes(random.data(), static_cast<int>(random.size())) != 1) {
        return Outcome::Err("Cannot create a unique temporary session file");
    }
    std::string name = ".erpl-adt-session-";
    constexpr char hex[] = "0123456789abcdef";
    for (const auto byte : random) {
        name += hex[byte >> 4];
        name += hex[byte & 15];
    }
    const auto temporary = target.parent_path() / name;
    int descriptor = -1;
#ifdef _WIN32
    const auto opened = _wsopen_s(&descriptor, temporary.c_str(),
        _O_WRONLY | _O_CREAT | _O_EXCL | _O_BINARY, _SH_DENYRW, _S_IREAD | _S_IWRITE);
    if (opened != 0) return Outcome::Err("Cannot create private temporary session file");
#else
    do { descriptor = open(temporary.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, S_IRUSR | S_IWUSR); }
    while (descriptor < 0 && errno == EINTR);
    if (descriptor < 0) return Outcome::Err("Cannot create private temporary session file");
#endif
    // Only take cleanup ownership after exclusive creation succeeds.
    TemporarySessionPath cleanup(temporary);
#ifdef _WIN32
    auto* raw = _fdopen(descriptor, "wb");
    if (!raw) { _close(descriptor); return Outcome::Err("Cannot open temporary session stream"); }
#else
    auto* raw = fdopen(descriptor, "wb");
    if (!raw) { close(descriptor); return Outcome::Err("Cannot open temporary session stream"); }
#endif
    const auto close_stream = [](FILE* file) { std::fclose(file); };
    std::unique_ptr<FILE, decltype(close_stream)> stream(raw, close_stream);
    size_t offset = 0;
    while (offset < contents.size()) {
        errno = 0;
        const auto written = std::fwrite(contents.data() + offset, 1, contents.size() - offset, stream.get());
        offset += written;
        if (std::ferror(stream.get())) {
            if (errno == EINTR) { std::clearerr(stream.get()); continue; }
            return Outcome::Err("Failed to write temporary session file");
        }
        if (written == 0) return Outcome::Err("Failed to write temporary session file");
    }
    int flushed;
    do { flushed = std::fflush(stream.get()); if (flushed != 0 && errno == EINTR) std::clearerr(stream.get()); }
    while (flushed != 0 && errno == EINTR);
    if (flushed != 0) return Outcome::Err("Failed to flush temporary session file");
    int synced;
#ifdef _WIN32
    do { synced = _commit(descriptor); } while (synced != 0 && errno == EINTR);
#else
    do { synced = fsync(descriptor); } while (synced != 0 && errno == EINTR);
#endif
    if (synced != 0) return Outcome::Err("Failed to sync temporary session file");
    if (std::fclose(stream.release()) != 0) return Outcome::Err("Failed to close temporary session file");
#ifdef _WIN32
    if (!MoveFileExW(temporary.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        return Outcome::Err("Failed to replace session file (Windows error " + std::to_string(GetLastError()) + ")");
    }
#else
    std::filesystem::rename(temporary, target, error);
    if (error) return Outcome::Err("Failed to replace session file: " + error.message());
#endif
    return Outcome::Ok();
}

struct HttpOrigin {
    std::string scheme;
    std::string host;
    unsigned int port;
    size_t authority_end;
};

std::optional<HttpOrigin> ParseHttpOrigin(std::string_view url) {
    const auto separator = url.find("://");
    if (separator == std::string_view::npos) return std::nullopt;
    std::string scheme(url.substr(0, separator));
    std::transform(scheme.begin(), scheme.end(), scheme.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (scheme != "http" && scheme != "https") return std::nullopt;
    const auto end = url.find_first_of("/?#", separator + 3);
    const auto authority_end = end == std::string_view::npos ? url.size() : end;
    auto authority = url.substr(separator + 3, authority_end - separator - 3);
    if (authority.empty() || authority.find_first_of("@\\ \t\r\n") != std::string_view::npos) return std::nullopt;
    size_t host_end = authority.find(':');
    if (authority.front() == '[') {
        const auto bracket = authority.find(']');
        if (bracket == std::string_view::npos) return std::nullopt;
        host_end = bracket + 1;
    }
    if (host_end == std::string_view::npos) host_end = authority.size();
    if (host_end == 0) return std::nullopt;
    unsigned int port = scheme == "https" ? 443 : 80;
    if (host_end < authority.size()) {
        if (authority[host_end] != ':' || host_end + 1 == authority.size()) return std::nullopt;
        port = 0;
        for (const auto digit : authority.substr(host_end + 1)) {
            if (digit < '0' || digit > '9' || port > 6553) return std::nullopt;
            port = port * 10 + static_cast<unsigned int>(digit - '0');
        }
        if (port == 0 || port > 65535) return std::nullopt;
    }
    std::string host(authority.substr(0, host_end));
    std::transform(host.begin(), host.end(), host.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return HttpOrigin{std::move(scheme), std::move(host), port, authority_end};
}

std::optional<std::string> ClientCertificateTimeError(const httplib::Client& client) {
    auto* context = client.ssl_context();
    const auto* certificate = context ? SSL_CTX_get0_certificate(context) : nullptr;
    if (!certificate) return std::nullopt;
    if (X509_cmp_current_time(X509_get0_notAfter(certificate)) <= 0) {
        return "PEM client certificate has expired; renew the certificate and matching key at the configured paths, then retry the operation";
    }
    if (X509_cmp_current_time(X509_get0_notBefore(certificate)) >= 0) {
        return "PEM client certificate is not yet valid; check the system clock or replace it with a currently valid certificate, then retry the operation";
    }
    return std::nullopt;
}

// Errors built down here escape the per-operation AddBwHint() calls in the BW
// modules, so a failure the session layer raises for a BW path (a rejected CSRF
// fetch against an unactivated service, say) would otherwise arrive with no
// hint at all. AddBwHint self-gates on the endpoint, so calling it on every
// session error is safe.
Error MakeSessionError(const std::string& operation,
                       const std::string& endpoint,
                       std::optional<int> http_status,
                       const std::string& message,
                       ErrorCategory category = ErrorCategory::Connection) {
    Error error{operation, endpoint, http_status, message, std::nullopt, category};
    AddBwHint(error);
    return error;
}

// Same, for errors derived from an HTTP status.
Error MakeSessionHttpError(const std::string& operation,
                           const std::string& endpoint,
                           int status_code,
                           const std::string& body) {
    auto error = Error::FromHttpStatus(operation, endpoint, status_code, body);
    AddBwHint(error);
    return error;
}

// Check if a 403 response body contains a SAP application error (XML).
// BW lock conflicts return 403 with <exc:message> — these should NOT trigger
// CSRF retry because they are real application errors, not token expiry.
// Genuine CSRF expiry returns bare 403 with no XML error detail (often plain
// text).
//
// The body must look like XML (start with '<' after optional whitespace) AND
// contain a <message> or <exc:message> opening tag. The leading-'<' guard
// prevents false positives on plain-text 403 bodies that incidentally mention
// the literal text "<message>".
bool HasSapErrorInBody(const std::string& body) {
    if (body.empty()) return false;
    const auto first = body.find_first_not_of(" \t\r\n");
    if (first == std::string::npos || body[first] != '<') {
        return false;
    }
    return body.find("<exc:message") != std::string::npos ||
           body.find("<message") != std::string::npos;
}

ErrorCategory CategoryFromHttpTransportError(httplib::Error error) {
    switch (error) {
        case httplib::Error::Timeout:
        case httplib::Error::ConnectionTimeout:
        case httplib::Error::Read:
            return ErrorCategory::Timeout;
        default:
            return ErrorCategory::Connection;
    }
}

// Resolve the Accept-Language header value from an optional SAP logon
// language. SAP selects the logon language from this header; the 2-letter
// ISO code is sent lower-cased per HTTP convention (e.g. "de"). Defaults to
// English when unset.
std::string ResolveAcceptLanguage(const std::optional<SapLanguage>& language) {
    if (!language.has_value()) {
        return "en";
    }
    std::string lang = language->Value();
    std::transform(lang.begin(), lang.end(), lang.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return lang;
}

// Convert httplib::Headers to our HttpHeaders map.
HttpHeaders ToHttpHeaders(const httplib::Headers& hdrs) {
    HttpHeaders result;
    for (const auto& [key, value] : hdrs) {
        result[key] = value;
    }
    return result;
}

// Build httplib::Headers from our HttpHeaders map plus SAP-specific headers.
httplib::Headers BuildRequestHeaders(
    const HttpHeaders& extra,
    const std::string& sap_client,
    const std::string& accept_language,
    const std::optional<std::string>& csrf_token,
    const std::map<std::string, std::string>& cookies = {},
    bool stateful_mode = false) {
    httplib::Headers hdrs;
    hdrs.emplace("sap-client", sap_client);
    hdrs.emplace("Accept-Language", accept_language);
    if (csrf_token.has_value()) {
        hdrs.emplace("x-csrf-token", *csrf_token);
    }
    if (!cookies.empty()) {
        std::string cookie_str;

        const auto append_cookie = [&](const std::string& name) {
            auto it = cookies.find(name);
            if (it == cookies.end()) return;
            if (!cookie_str.empty()) cookie_str += "; ";
            cookie_str += it->first + "=" + it->second;
        };

        if (!stateful_mode) {
            // Non-stateful requests: forward all cookies for CSRF/session
            // continuity across standard ADT operations.
            for (const auto& [name, _] : cookies) {
                append_cookie(name);
            }
        } else {
            // Stateful requests: pin context/session cookies only.
            append_cookie("sap-contextid");
            for (const auto& [name, _] : cookies) {
                if (name.rfind("SAP_SESSIONID_", 0) == 0 ||
                    name.rfind("sap-XSRF_", 0) == 0 ||
                    name.rfind("SAP-XSRF_", 0) == 0) {
                    append_cookie(name);
                }
            }
            append_cookie("sap-usercontext");
            for (const auto& [name, _] : cookies) {
                if (name == "sap-contextid" || name == "sap-usercontext" ||
                    name.rfind("SAP_SESSIONID_", 0) == 0 ||
                    name.rfind("sap-XSRF_", 0) == 0 ||
                    name.rfind("SAP-XSRF_", 0) == 0) {
                    continue;
                }
                append_cookie(name);
            }
        }
        hdrs.emplace("Cookie", cookie_str);
    }
    for (const auto& [key, value] : extra) {
        hdrs.emplace(key, value);
    }
    return hdrs;
}

class HttplibTransport final : public detail::IHttpTransport {
public:
    HttplibTransport(const std::string& host, uint16_t port, bool use_https,
                     const std::string& user, const std::string& password,
                     const AdtSessionOptions& opts) : options(opts) {
        base_url_ = (use_https ? "https://" : "http://") + host + ":" +
                    std::to_string(port);
        client = std::make_unique<httplib::Client>(base_url_);
        if (auto* tls = client->ssl_context()) SSL_CTX_set_options(tls, SSL_OP_NO_RENEGOTIATION);

        const bool certificate_auth = opts.client_certificate_path.has_value() ||
                                      opts.client_key_path.has_value();
        const auto reject = [&](const std::string& message) {
            configuration_error_ = MakeSessionError("Connect", base_url_, std::nullopt,
                                                    message, ErrorCategory::Authentication);
            configuration_error_->transport_failure_phase = TransportFailurePhase::Setup;
        };
        if (use_https && !opts.disable_tls_verify) {
            auto* tls = client->ssl_context();
            if (!tls || host.empty() || host.find('\0') != std::string::npos) {
                reject("Cannot configure TLS destination identity verification");
                return;
            }
            // Verify identity as part of OpenSSL's certificate verification.
            // httplib's separate matcher is case-sensitive and falls back to
            // CN even when a DNS SAN exists or the destination is an IP address.
            auto* parameters = SSL_CTX_get0_param(tls);
            X509_VERIFY_PARAM_set_hostflags(parameters, X509_CHECK_FLAG_NO_PARTIAL_WILDCARDS);
            const auto verification_host = client->host(); // IPv6 without URI brackets.
            std::array<unsigned char, 16> address{};
            const auto address_size = inet_pton(AF_INET6, verification_host.c_str(), address.data()) == 1
                ? 16U : (inet_pton(AF_INET, verification_host.c_str(), address.data()) == 1 ? 4U : 0U);
            // Some platform parsers accept leading-zero IPv4 components.
            // Compare their result with canonical decimal spelling explicitly.
            std::string canonical_ipv4;
            if (address_size == 4) {
                for (std::size_t i = 0; i < 4; ++i) {
                    if (i != 0) canonical_ipv4 += '.';
                    canonical_ipv4 += std::to_string(address[i]);
                }
            }
            if ((address_size == 4 && verification_host != canonical_ipv4) ||
                (address_size == 0 && std::all_of(verification_host.begin(), verification_host.end(),
                    [](unsigned char ch) { return (ch >= '0' && ch <= '9') || ch == '.'; }))) {
                reject("Ambiguous numeric TLS destination; use a canonical IP address");
                return;
            }
            const auto configured = address_size != 0
                ? X509_VERIFY_PARAM_set1_ip(parameters, address.data(), address_size)
                : X509_VERIFY_PARAM_set1_host(parameters, verification_host.data(), verification_host.size());
            if (configured != 1) {
                reject("Cannot configure TLS destination identity verification");
                return;
            }
            // Chain and identity checks remain enabled through OpenSSL; remove
            // only the duplicate, incompatible httplib hostname comparison.
            client->enable_server_hostname_verification(false);
        }
        if ((certificate_auth || opts.windows_certificate_thumbprint || opts.ca_certificate_path) && !use_https) {
            reject("Client certificates and custom CA trust require HTTPS");
            return;
        }
        if (opts.kerberos_principal && (!use_https || opts.disable_tls_verify || certificate_auth ||
            opts.windows_certificate_thumbprint)) {
            reject("HTTP Negotiate requires verified HTTPS without client certificate authentication");
            return;
        }
        if (certificate_auth) {
            if (!opts.client_certificate_path || opts.client_certificate_path->empty() ||
                !opts.client_key_path || opts.client_key_path->empty()) {
                reject("Certificate authentication requires both a PEM client certificate and private key");
                return;
            }
            // Never allow OpenSSL's default interactive password prompt in CLI/MCP.
            std::ifstream key_file(*opts.client_key_path);
            if (!key_file) {
                reject("Cannot read the PEM client private key");
                return;
            }
            std::string line;
            while (std::getline(key_file, line)) {
                if (line.find("ENCRYPTED") != std::string::npos) {
                    reject("Encrypted PEM private keys are not supported; use an unencrypted PEM key with restricted file permissions");
                    return;
                }
            }
            auto* tls = client->ssl_context();
            if (!tls ||
                SSL_CTX_use_certificate_chain_file(tls, opts.client_certificate_path->c_str()) != 1 ||
                SSL_CTX_use_PrivateKey_file(tls, opts.client_key_path->c_str(), SSL_FILETYPE_PEM) != 1 ||
                SSL_CTX_check_private_key(tls) != 1) {
                reject("Cannot load PEM client certificate and matching private key");
                return;
            }
            if (const auto time_error = ClientCertificateTimeError(*client)) {
                reject(*time_error);
                return;
            }
            const auto* certificate = SSL_CTX_get0_certificate(tls);
            unsigned char digest[EVP_MAX_MD_SIZE]{};
            unsigned int length = 0;
            if (!certificate || X509_digest(certificate, EVP_sha256(), digest, &length) != 1) {
                reject("Cannot identify the loaded PEM client certificate");
                return;
            }
            constexpr char hex[] = "0123456789abcdef";
            for (unsigned int index = 0; index < length; ++index) {
                certificate_identity_ += hex[digest[index] >> 4];
                certificate_identity_ += hex[digest[index] & 15];
            }
        } else {
            if (!opts.kerberos_principal && (!user.empty() || !password.empty())) {
                origin_authorization_ = httplib::make_basic_authentication_header(user, password).second;
            }
        }
        if (opts.ca_certificate_path) {
            if (!client->ssl_context() || opts.ca_certificate_path->empty() ||
                SSL_CTX_load_verify_locations(client->ssl_context(),
                                              opts.ca_certificate_path->c_str(), nullptr) != 1) {
                reject("Cannot load the CA certificate file");
                return;
            }
            client->set_ca_cert_path(*opts.ca_certificate_path);
        }
        const auto reject_proxy = [&](const std::string& message) {
            reject(message);
            configuration_error_->transport_failure_phase = TransportFailurePhase::Proxy;
            configuration_error_->hint = "Check the explicit proxy settings and dedicated proxy credentials.";
        };
        const auto proxy_valid = ValidateHttpProxyOptions(opts.proxy);
        if (proxy_valid.IsErr()) { reject_proxy(proxy_valid.Error()); return; }
        if (opts.proxy.mode == HttpProxyMode::System || opts.proxy.mode == HttpProxyMode::Pac) {
            reject_proxy("System/PAC proxy routing requires Windows certificate-store authentication");
            return;
        }
        proxy_active_ = opts.proxy.mode == HttpProxyMode::Explicit && !ProxyBypasses(opts.proxy, host);
        std::string proxy_authorization;
        if (proxy_active_) {
            if (!use_https) { reject_proxy("HTTP proxy routing requires HTTPS to protect SAP credentials"); return; }
            if (opts.disable_tls_verify) { reject_proxy("Proxy routing requires verified destination TLS; configure CA trust instead of --insecure"); return; }
            client->set_proxy(opts.proxy.endpoint->Host(), opts.proxy.endpoint->Port());
            if (opts.proxy.username) {
                const auto* secret = std::getenv(opts.proxy.password_env->c_str());
                if (!secret || !*secret) { reject_proxy("Proxy password environment variable is missing or empty"); return; }
                proxy_authorization = httplib::make_basic_authentication_header(*opts.proxy.username, secret, true).second;
            }
        }
        // httplib's global auth setters apply to CONNECT and origin requests.
        // Tag only our origin requests, strip the private marker before writing,
        // and add proxy authorization exclusively to library-generated CONNECT.
        // The marker is always overwritten in Send; caller headers cannot set it.
        client->set_server_certificate_verifier([this](SSL* ssl) {
            // A new connection invalidates the previous connection's digest,
            // even if this certificate has no supported binding algorithm.
            tls_binding_.reset();
            pending_binding_.reset();
            const bool marked = ERR_set_mark() == 1;
            const auto errors = httplib::detail::scope_exit([marked] {
                if (marked) ERR_pop_to_mark();
                else ERR_clear_error();
            });
            const std::unique_ptr<X509, decltype(&X509_free)> certificate(
                SSL_get1_peer_certificate(ssl), X509_free);
            if (certificate) {
                const auto size = i2d_X509(certificate.get(), nullptr);
                if (size > 0 && size <= 1024 * 1024) {
                    std::string der(static_cast<std::size_t>(size), '\0');
                    auto* cursor = reinterpret_cast<unsigned char*>(der.data());
                    if (i2d_X509(certificate.get(), &cursor) == size) {
                        auto binding = detail::DeriveTlsServerEndPoint(der);
                        if (binding.IsOk()) pending_binding_ = std::move(binding).Value();
                        else if (binding_required_) binding_error_ = binding.Error();
                    }
                }
            }
            if (binding_required_ && (!pending_binding_ ||
                (expected_binding_ && pending_binding_ != expected_binding_))) {
                if (!binding_error_) binding_error_ = MakeSessionError("Negotiate", base_url_, std::nullopt,
                    pending_binding_ ? "TLS server certificate changed during channel-bound authentication" :
                                       "Cannot derive TLS server-end-point channel binding from the server certificate",
                    ErrorCategory::Authentication);
                binding_error_->transport_failure_phase = TransportFailurePhase::Tls;
                return httplib::SSLVerifierResponse::CertificateRejected;
            }
            // This callback runs BEFORE httplib's chain/name verification.
            // Never accept here: normal certificate checks must still run.
            return httplib::SSLVerifierResponse::NoDecisionMade;
        });
        client->set_header_writer([this, proxy_authorization](httplib::Stream& stream, httplib::Headers& headers) {
            auto wire_headers = headers; // Retain the marker if httplib retries the request.
            const bool origin = wire_headers.erase("X-Erpl-Private-Origin") != 0;
            if (origin) origin_request_started_ = true;
            wire_headers.erase("Proxy-Authorization");
            if (!origin && !proxy_authorization.empty()) wire_headers.emplace("Proxy-Authorization", proxy_authorization);
            return httplib::detail::write_headers(stream, wire_headers);
        });
        client->set_connection_timeout(opts.connect_timeout);
        client->set_read_timeout(opts.read_timeout);

        if (use_https && opts.disable_tls_verify) {
            client->enable_server_certificate_verification(false);
        }
    }

    const std::optional<Error>& ConfigurationError() const { return configuration_error_; }

    std::string CertificateIdentity() const override {
        return certificate_identity_;
    }

    Result<detail::TransportResponse, Error> Send(const detail::TransportRequest& request) override {
        using Outcome = Result<detail::TransportResponse, Error>;
        const std::lock_guard<std::mutex> lock(send_mutex_);
        bool succeeded = false;
        const auto cleanup = httplib::detail::scope_exit([&] {
            if (!succeeded) {
                tls_binding_.reset();
                pending_binding_.reset();
                client->stop();
            }
        });
        // Set on every request: a limit for one must not stay for the next.
        client->set_read_timeout(request.read_timeout.value_or(options.read_timeout));
        binding_error_.reset();
        binding_required_ = request.require_tls_channel_binding || request.expected_tls_server_end_point.has_value();
        expected_binding_ = request.expected_tls_server_end_point;
        if (binding_required_) client->set_keep_alive(true);
        if (binding_required_ && (base_url_.rfind("https://", 0) != 0 || options.disable_tls_verify ||
            (expected_binding_ && expected_binding_->empty()))) {
            auto error = MakeSessionError(request.method, request.path, std::nullopt,
                "Channel-bound authentication requires verified HTTPS and a non-empty expected binding",
                ErrorCategory::Authentication);
            error.transport_failure_phase = TransportFailurePhase::Tls;
            return Outcome::Err(std::move(error));
        }
        if (expected_binding_ && tls_binding_ && expected_binding_ != tls_binding_) {
            auto error = MakeSessionError(request.method, request.path, std::nullopt,
                "TLS server certificate changed during channel-bound authentication", ErrorCategory::Authentication);
            error.transport_failure_phase = TransportFailurePhase::Tls;
            return Outcome::Err(std::move(error));
        }
        // Force a verified handshake if a previous non-bound request left an
        // open connection without a supported certificate digest.
        if (binding_required_ && !tls_binding_) client->stop();
        httplib::Headers headers(request.headers.begin(), request.headers.end());
        headers.erase("X-Erpl-Private-Origin");
        headers.emplace("X-Erpl-Private-Origin", "1");
        if (!origin_authorization_.empty() && headers.find("Authorization") == headers.end()) {
            headers.emplace("Authorization", origin_authorization_);
        }
        // The shared request already supplies Content-Type. httplib appends
        // the separate content_type argument, so leave it empty here.
        const auto send = [&]() {
            if (request.method == "POST") return client->Post(request.path, headers, request.body, "");
            if (request.method == "PUT") return client->Put(request.path, headers, request.body, "");
            if (request.method == "DELETE") return client->Delete(request.path, headers);
            return client->Get(request.path, headers);
        };
        origin_request_started_ = false;
        const auto started = std::chrono::steady_clock::now();
        auto response = send();
        // This httplib version retains the proxy response even when CONNECT
        // fails. Never expose that response as though it came from SAP.
        if (response.error() == httplib::Error::ProxyConnection) {
            const auto status = response ? std::optional<int>(response->status) : std::nullopt;
            auto error = MakeSessionError("Proxy", request.path, status,
                status == 407 ? "HTTP proxy authentication required (407)" : "HTTP proxy rejected the CONNECT tunnel",
                status == 407 ? ErrorCategory::Authentication : ErrorCategory::Connection);
            error.transport_failure_phase = TransportFailurePhase::Proxy;
            error.hint = "Check proxy routing; no direct fallback was attempted.";
            if (status == 407) {
                bool basic_offered = false;
                bool integrated_offered = false;
                const auto challenges = response->headers.equal_range("Proxy-Authenticate");
                for (auto it = challenges.first; it != challenges.second; ++it) {
                    std::string scheme = it->second.substr(0, it->second.find_first_of(" \t"));
                    std::transform(scheme.begin(), scheme.end(), scheme.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                    basic_offered = basic_offered || scheme == "basic";
                    integrated_offered = integrated_offered || scheme == "negotiate" || scheme == "ntlm";
                }
                if (!basic_offered && integrated_offered) {
                    error.hint = "Proxy Negotiate/NTLM authentication is not supported; ask for an allowed Basic proxy route.";
                } else {
                    error.hint = options.proxy.username ? "The proxy rejected the configured proxy credentials; check the dedicated proxy account." :
                        "Configure proxy_user and a dedicated proxy_password_env for Basic proxy authentication.";
                }
            }
            return Outcome::Err(std::move(error));
        }
        if (!response) {
            if (binding_error_) return Outcome::Err(*binding_error_);
            // httplib uses Read for both EOF/reset and read-timeout expiry.
            const auto read_timeout = request.read_timeout.value_or(options.read_timeout);
            // An early failure cannot be an expired configured read timeout.
            const auto elapsed = std::chrono::steady_clock::now() - started;
            if ((!proxy_active_ || origin_request_started_) && response.error() == httplib::Error::Read &&
                elapsed + std::chrono::milliseconds(50) < read_timeout) {
                auto error = MakeSessionError(request.method, request.path, std::nullopt,
                    "Connection ended before a complete response arrived", ErrorCategory::Connection);
                error.transport_failure_phase = TransportFailurePhase::Exchange;
                return Outcome::Err(std::move(error));
            }
            return Outcome::Err(MakeTransportError(request.method, request.path, response.error(),
                                                   read_timeout));
        }
        detail::TransportResponse converted;
        converted.status = response->status;
        converted.headers.assign(response->headers.begin(), response->headers.end());
        converted.body = std::move(response->body);
        // A response proves httplib completed its default trust and hostname
        // checks. Only now publish the candidate captured by the callback.
        if (pending_binding_) tls_binding_ = std::move(pending_binding_);
        pending_binding_.reset();
        if (binding_required_) converted.tls_server_end_point = tls_binding_;
        succeeded = true;
        return Outcome::Ok(std::move(converted));
    }

private:
    Error MakeTransportError(const std::string& operation,
                             const std::string& path,
                             httplib::Error http_error,
                             std::chrono::seconds read_timeout) const {
        if (options.client_certificate_path) {
            if (const auto time_error = ClientCertificateTimeError(*client)) {
                return MakeSessionError(operation, path, std::nullopt, *time_error, ErrorCategory::Authentication);
            }
        }
        const auto category = CategoryFromHttpTransportError(http_error);
        const bool tls_failure = http_error == httplib::Error::SSLConnection ||
            http_error == httplib::Error::SSLLoadingCerts ||
            http_error == httplib::Error::SSLServerVerification ||
            http_error == httplib::Error::SSLServerHostnameVerification;
        if (proxy_active_ && !origin_request_started_ && !tls_failure) {
            auto error = MakeSessionError("Proxy", path, std::nullopt,
                "HTTP proxy connection or CONNECT exchange failed (" + httplib::to_string(http_error) +
                "; proxy " + options.proxy.endpoint->Url() + ")", category);
            error.transport_failure_phase = TransportFailurePhase::Proxy;
            error.hint = "Check proxy reachability and CONNECT policy; the SAP request was not sent and no direct fallback was attempted.";
            return error;
        }

        // Never reached the server at all: the limit that expired is the
        // connection timeout, and --timeout would not have helped — saying
        // otherwise sends people to raise the wrong number.
        if (http_error == httplib::Error::ConnectionTimeout) {
            auto error = MakeSessionError(
                operation, path, std::nullopt,
                "connection timed out after " +
                    std::to_string(options.connect_timeout.count()) +
                    "s (connecting to " + base_url_ + ")",
                category);
            error.transport_failure_phase = TransportFailurePhase::Connect;
            if (!error.hint.has_value()) {
                error.hint = "The server did not answer. Check the host, port "
                             "and that it is reachable from here.";
            }
            return error;
        }

        // The request was sent and the answer did not arrive in time.
        if (http_error == httplib::Error::Read ||
            http_error == httplib::Error::Timeout) {
            auto error = MakeSessionError(
                operation, path, std::nullopt,
                "request timed out after " +
                    std::to_string(read_timeout.count()) +
                    "s (connecting to " + base_url_ + ")",
                category);
            if (!error.hint.has_value()) {
                error.hint = "Raise it with --timeout <seconds>. Work already "
                             "started on the server may still be running and "
                             "may complete — check before repeating it.";
            }
            return error;
        }

        auto detail = httplib::to_string(http_error);
        if (http_error == httplib::Error::SSLServerVerification) {
            const auto verification = client->get_openssl_verify_result();
            if (verification != X509_V_OK) {
                detail += std::string(" (") + X509_verify_cert_error_string(verification) + ")";
            }
        }
        auto error = MakeSessionError(operation, path, std::nullopt,
                                      (proxy_active_ ? "HTTPS request through configured proxy failed: " : "HTTP request failed: ") + detail +
                                          " (connecting to " + base_url_ + ")", category);
        switch (http_error) {
            case httplib::Error::SSLConnection:
            case httplib::Error::SSLLoadingCerts:
            case httplib::Error::SSLServerVerification:
            case httplib::Error::SSLServerHostnameVerification:
                error.transport_failure_phase = TransportFailurePhase::Tls;
                break;
            case httplib::Error::Connection:
                error.transport_failure_phase = TransportFailurePhase::Connect;
                break;
            default:
                break;
        }
        return error;
    }

    std::unique_ptr<httplib::Client> client;
    AdtSessionOptions options;
    std::string base_url_;
    std::string certificate_identity_;
    std::string origin_authorization_;
    std::mutex send_mutex_;
    bool binding_required_ = false;
    std::optional<std::string> tls_binding_;
    std::optional<std::string> pending_binding_;
    std::optional<Error> binding_error_;
    std::optional<std::string> expected_binding_;
    bool proxy_active_ = false;
    bool origin_request_started_ = false;
    std::optional<Error> configuration_error_;
};

detail::KerberosContextMode ContextModeFor(NegotiateServerAuth policy) {
    return policy == NegotiateServerAuth::Tls ? detail::KerberosContextMode::TlsAuthenticatedKerberos
                                            : detail::KerberosContextMode::MutualSpnego;
}

class GssContextFactory final : public detail::INegotiateContextFactory {
public:
    explicit GssContextFactory(detail::KerberosContextMode mode) : mode_(mode) {}
    Result<void, Error> CheckSupport() const override { return detail::CheckGssNegotiateSupport(); }
    Result<std::unique_ptr<detail::INegotiateSecurityContext>, Error> Create(
            const KerberosServicePrincipal& principal, const std::string& binding) const override {
        return detail::CreateGssNegotiateContext(principal.Value(), binding, mode_);
    }
private:
    detail::KerberosContextMode mode_;
};

class HttpTransportFactory final : public detail::IHttpTransportFactory {
public:
    Result<std::unique_ptr<detail::IHttpTransport>, Error> Create(
            const std::string& host, uint16_t port, bool use_https,
            const std::string& user, const std::string& password,
            const AdtSessionOptions& options) const override {
        using Outcome = Result<std::unique_ptr<detail::IHttpTransport>, Error>;
        if (options.windows_certificate_thumbprint) {
            if (!use_https || options.client_certificate_path || options.client_key_path) {
                return Outcome::Err(MakeSessionError("Connect", host, std::nullopt,
                    "Windows certificate authentication requires HTTPS and cannot be combined with PEM identity files",
                    ErrorCategory::Authentication));
            }
            return detail::CreateWindowsCertificateTransport(host, port, options);
        }
        auto transport = std::make_unique<HttplibTransport>(host, port, use_https, user, password, options);
        if (transport->ConfigurationError()) return Outcome::Err(*transport->ConfigurationError());
        return Outcome::Ok(std::move(transport));
    }
};

} // anonymous namespace

Result<std::unique_ptr<detail::IHttpTransport>, Error> detail::CreateHttpTransport(
        const std::string& host, uint16_t port, bool use_https,
        const std::string& user, const std::string& password, const AdtSessionOptions& options) {
    return HttpTransportFactory().Create(host, port, use_https, user, password, options);
}

// ---------------------------------------------------------------------------
// Impl — shared HTTP policy and a replaceable transport.
// ---------------------------------------------------------------------------
struct AdtSession::Impl {
    std::unique_ptr<detail::IHttpTransport> transport_;
    std::shared_ptr<detail::IHttpTransportFactory> transport_factory_;
    std::shared_ptr<detail::INegotiateContextFactory> negotiate_factory_;
    std::optional<std::string> negotiate_binding_;
    // A rejected 2xx may still create a SAP logon. This binding permits only
    // cleanup at the same verified TLS endpoint, never application traffic.
    std::optional<std::string> negotiate_cleanup_binding_;
    bool tls_policy_reported_ = false;
    std::string sap_client;
    std::string logon_user;
    std::string accept_language;                 // resolved SAP logon language
    std::optional<std::string> csrf_token;       // ADT paths (/sap/bc/adt/)
    std::optional<std::string> bw_csrf_token_;   // BW paths (/sap/bw/modeling/)
    AdtSessionOptions options;
    std::optional<std::chrono::seconds> read_timeout_;
    bool stateful_ = false;
    std::string sap_context_id_;
    std::map<std::string, std::string> cookies_;
    // Set when the session was saved to or loaded from a --session-file:
    // another erpl-adt process continues this logon, so it must not be
    // logged off when this object goes away.
    bool keep_logon_ = false;
    std::optional<Error> terminal_error_;
    // A transient on-disk PEM update blocks dispatch without invalidating a
    // healthy server context still owned by the loaded certificate.
    std::optional<Error> refresh_error_;
    // Invalid credentials/configuration must also block the logoff escape hatch.
    std::optional<Error> configuration_error_;
    // Kept for error messages: a transport failure that does not name the
    // server it tried is the hardest kind to diagnose.
    std::string base_url_;
    std::string host_;
    uint16_t port_;
    bool use_https_;

    void RememberSessionFailure(const char* operation, std::string_view path,
                                int status, const std::string& body) {
        if (terminal_error_ || (status != 400 && status != 429)) return;
        auto error = Error::FromHttpStatus(operation, std::string(path), status, body);
        if (error.IsSessionFailure()) terminal_error_ = std::move(error);
    }

    Impl(const std::string& host,
         uint16_t port,
         bool use_https,
         const std::string& user,
         const std::string& password,
         const std::string& sap_client_value,
         const AdtSessionOptions& opts,
         std::shared_ptr<detail::IHttpTransportFactory> factory,
         std::shared_ptr<detail::INegotiateContextFactory> negotiate_factory = {})
        : transport_factory_(factory ? std::move(factory) : std::make_shared<HttpTransportFactory>()),
          negotiate_factory_(negotiate_factory ? std::move(negotiate_factory) : std::make_shared<GssContextFactory>(ContextModeFor(opts.negotiate_server_auth))),
          sap_client(sap_client_value),
          logon_user(opts.kerberos_principal ? "" : user),
          accept_language(ResolveAcceptLanguage(opts.language)),
          options(opts), host_(host), port_(port), use_https_(use_https) {
        base_url_ = (use_https ? "https://" : "http://") + host + ":" + std::to_string(port);
        if (opts.kerberos_principal && (!use_https || opts.disable_tls_verify || opts.client_certificate_path ||
            opts.client_key_path || opts.windows_certificate_thumbprint)) {
            configuration_error_ = MakeSessionError("Negotiate", base_url_, std::nullopt,
                "HTTP Negotiate requires verified HTTPS without a client certificate", ErrorCategory::Authentication);
            return;
        }
        if ((opts.negotiate_server_auth != NegotiateServerAuth::KerberosMutual && opts.negotiate_server_auth != NegotiateServerAuth::Tls) ||
            (opts.negotiate_server_auth == NegotiateServerAuth::Tls &&
             (!opts.kerberos_principal || !opts.ca_certificate_path || opts.ca_certificate_path->empty() ||
              !opts.negotiate_expected_user || opts.negotiate_expected_user->empty()))) {
            configuration_error_ = MakeSessionError("Negotiate", base_url_, std::nullopt,
                "TLS-authenticated Negotiate requires an explicit policy, CA trust and expected SAP user", ErrorCategory::Authentication);
            return;
        }
        if (opts.kerberos_principal) {
            const auto supported = negotiate_factory_->CheckSupport();
            if (supported.IsErr()) {
                configuration_error_ = supported.Error();
                configuration_error_->transport_failure_phase = TransportFailurePhase::Setup;
                return;
            }
        }
        auto created = transport_factory_->Create(host, port, use_https,
            opts.kerberos_principal ? "" : user, opts.kerberos_principal ? "" : password, opts);
        if (created.IsErr()) configuration_error_ = created.Error();
        else transport_ = std::move(created).Value();
    }

    Result<void, Error> NegotiateFailure(Error error) {
        terminal_error_ = error;
        return Result<void, Error>::Err(std::move(error));
    }

    Result<void, Error> AuthenticateNegotiate() {
        if (!options.kerberos_principal || negotiate_binding_) return Result<void, Error>::Ok();
        if (terminal_error_) return Result<void, Error>::Err(*terminal_error_);
        constexpr const char* probe_path = "/sap/bc/adt/core/http/systeminformation";
        auto fail = [&](const std::string& message) {
            return NegotiateFailure(MakeSessionError("Negotiate", probe_path, std::nullopt,
                message, ErrorCategory::Authentication));
        };
        auto probe_headers = [&] {
            return BuildRequestHeaders({{"Accept", "application/vnd.sap.adt.core.http.systeminformation.v1+json"}},
                sap_client, accept_language, std::nullopt, cookies_, false);
        };
        detail::TransportRequest probe;
        probe.method = "GET";
        probe.path = probe_path;
        probe.require_tls_channel_binding = true;
        auto headers = probe_headers();
        probe.headers.assign(headers.begin(), headers.end());
        const auto send_probe = [&] {
            LogInfo("http", "GET " + probe.path + " (Negotiate authentication probe)");
            LogRequestHeaders(httplib::Headers(probe.headers.begin(), probe.headers.end()));
            auto received = transport_->Send(probe);
            if (received.IsOk()) LogInfo("http", "  < " + std::to_string(received.Value().status));
            return received;
        };
        auto response = send_probe();
        if (response.IsErr()) return NegotiateFailure(response.Error());
        if (response.Value().status != 401) return fail("SAP did not offer an initial HTTP Negotiate authentication challenge");
        if (!response.Value().tls_server_end_point || response.Value().tls_server_end_point->empty())
            return fail("HTTP Negotiate requires a channel binding from verified destination TLS");
        const auto offered = detail::ParseNegotiateChallenge(response.Value().headers);
        if (offered.IsErr()) return NegotiateFailure(offered.Error());
        if (!offered.Value()) return fail("SAP did not offer HTTP Negotiate; Basic and NTLM fallback are disabled");
        const auto binding = *response.Value().tls_server_end_point;
        auto context = negotiate_factory_->Create(*options.kerberos_principal, binding);
        if (context.IsErr()) return NegotiateFailure(context.Error());
        detail::NegotiateExchange exchange(std::move(context).Value(), ContextModeFor(options.negotiate_server_auth));
        for (unsigned int round = 0; round < 5; ++round) {
            if (response.Value().tls_server_end_point != binding)
                return fail("TLS channel binding changed during HTTP Negotiate authentication");
            auto action = exchange.Receive(response.Value().status, response.Value().headers);
            if (action.IsErr()) {
                if (response.Value().status >= 200 && response.Value().status < 300) {
                    CaptureCookies(httplib::Headers(response.Value().headers.begin(), response.Value().headers.end()));
                    negotiate_cleanup_binding_ = binding;
                }
                return NegotiateFailure(action.Error());
            }
            CaptureCookies(httplib::Headers(response.Value().headers.begin(), response.Value().headers.end()));
            if (action.Value().authenticated) {
                const bool require_mutual = options.negotiate_server_auth == NegotiateServerAuth::KerberosMutual;
                if (action.Value().mutual_authenticated != require_mutual) {
                    negotiate_cleanup_binding_ = binding;
                    return fail("Kerberos result does not match the selected server authentication policy");
                }
                if (!require_mutual) {
                    bool identified = false;
                    try {
                        const auto info = nlohmann::json::parse(response.Value().body);
                        identified = info.at("client").get<std::string>() == sap_client &&
                            adt_utils::IEquals(info.at("userName").get<std::string>(), *options.negotiate_expected_user);
                    } catch (const nlohmann::json::exception&) {
                        // A missing/malformed identity cannot authorize application traffic.
                    }
                    if (!identified) {
                        negotiate_cleanup_binding_ = binding;
                        return fail("TLS-authenticated Negotiate did not verify the configured expected SAP user and client");
                    }
                    if (!tls_policy_reported_) {
                        LogWarn("auth", "Negotiate server authentication: verified TLS; mutual Kerberos: no; "
                                        "channel binding sent (SAP enforcement unverified).");
                        tls_policy_reported_ = true;
                    }
                }
                negotiate_binding_ = binding;
                return Result<void, Error>::Ok();
            }
            if (!action.Value().authorization) return fail("HTTP Negotiate exchange produced no next action");
            headers = probe_headers();
            headers.emplace("Authorization", *action.Value().authorization);
            probe.headers.assign(headers.begin(), headers.end());
            probe.expected_tls_server_end_point = binding;
            response = send_probe();
            if (response.IsErr()) return NegotiateFailure(response.Error());
        }
        return fail("HTTP Negotiate authentication exceeded its exchange limit");
    }

    Result<httplib::Response, Error> Exchange(
            const char* operation, const std::string& method, std::string_view path,
            const httplib::Headers& headers, std::string_view body = {},
            std::string_view content_type = {}) {
        using Outcome = Result<httplib::Response, Error>;
        // Async Location can be absolute, but credentials belong to exactly one origin.
        std::string normalized_path;
        if (path.find("://") != std::string_view::npos && path.front() != '/') {
            const auto requested = ParseHttpOrigin(path);
            const auto configured = ParseHttpOrigin(base_url_);
            if (!requested || !configured || requested->scheme != configured->scheme ||
                requested->host != configured->host || requested->port != configured->port) {
                return Outcome::Err(MakeSessionError(operation, std::string(path), std::nullopt,
                    "Refusing an HTTP request outside the configured origin (including HTTPS downgrade)",
                    ErrorCategory::Authentication));
            }
            path.remove_prefix(requested->authority_end);
            if (path.empty() || path.front() != '/') {
                normalized_path = "/" + std::string(path);
                path = normalized_path;
            }
        }
        if (path.empty() || path.front() != '/' || path.substr(0, 2) == "//" ||
            path.find_first_of("\r\n") != std::string_view::npos) {
            return Outcome::Err(MakeSessionError(operation, std::string(path), std::nullopt,
                "HTTP request path must be relative to the configured origin", ErrorCategory::Validation));
        }
        detail::TransportRequest request;
        request.method = method;
        request.path = std::string(path);
        request.headers.assign(headers.begin(), headers.end());
        request.body = std::string(body);
        request.read_timeout = read_timeout_;
        if (!content_type.empty() && headers.find("Content-Type") == headers.end()) {
            request.headers.emplace_back("Content-Type", content_type);
        }
        if (options.kerberos_principal) {
            if (headers.find("Authorization") != headers.end()) {
                return Outcome::Err(MakeSessionError(operation, std::string(path), std::nullopt,
                    "Explicit Authorization headers cannot be combined with HTTP Negotiate", ErrorCategory::Authentication));
            }
            const bool rejected_logon_cleanup = method == "GET" &&
                path == "/sap/public/bc/icf/logoff" && negotiate_cleanup_binding_;
            if (!rejected_logon_cleanup) {
                const auto authenticated = AuthenticateNegotiate();
                if (authenticated.IsErr()) return Outcome::Err(authenticated.Error());
            }
            // Authentication may set routing/security cookies after this request's
            // headers were prepared. Keep one cookie jar for probe and application.
            request.headers.erase(std::remove_if(request.headers.begin(), request.headers.end(),
                [](const auto& entry) { return adt_utils::IEquals(entry.first, "Cookie"); }), request.headers.end());
            const auto current = BuildRequestHeaders({}, sap_client, accept_language, std::nullopt, cookies_, stateful_);
            const auto cookie = current.find("Cookie");
            if (cookie != current.end()) request.headers.emplace_back(cookie->first, cookie->second);
            request.require_tls_channel_binding = true;
            request.expected_tls_server_end_point = rejected_logon_cleanup
                ? negotiate_cleanup_binding_ : negotiate_binding_;
        }
        auto received = transport_->Send(request);
        if (received.IsErr()) {
            auto error = received.Error();
            error.operation = operation;
            error.endpoint = std::string(path);
            AddBwHint(error);
            return Outcome::Err(std::move(error));
        }
        auto response = std::move(received).Value();
        if (options.kerberos_principal && (response.status == 401 || response.tls_server_end_point != request.expected_tls_server_end_point)) {
            auto error = MakeSessionError(operation, std::string(path), response.status,
                response.status == 401 ? "SAP rejected the authenticated session; no application request was replayed" :
                                         "TLS binding changed after HTTP Negotiate authentication",
                ErrorCategory::Authentication);
            terminal_error_ = error;
            return Outcome::Err(std::move(error));
        }
        httplib::Response converted;
        converted.status = response.status;
        converted.headers.insert(response.headers.begin(), response.headers.end());
        converted.body = std::move(response.body);
        return Outcome::Ok(std::move(converted));
    }

    nlohmann::json SessionBinding() const {
        std::string authentication = "basic";
        std::string identity = logon_user;
        if (options.windows_certificate_thumbprint) {
            authentication = "windows-certificate";
            identity = *options.windows_certificate_thumbprint;
            std::transform(identity.begin(), identity.end(), identity.begin(),
                           [](unsigned char value) { return static_cast<char>(std::toupper(value)); });
        } else if (options.client_certificate_path || options.client_key_path) {
            authentication = "x509-pem";
            identity = transport_ ? transport_->CertificateIdentity() : "";
        }
        return {{"version", 1}, {"origin", base_url_}, {"client", sap_client},
                {"authentication", authentication}, {"identity", identity}};
    }

    // Check if a request path targets the BW Modeling API.
    static bool IsBwPath(std::string_view path) {
        // "/sap/bw/modeling/" = 17 chars
        return path.substr(0, 17) == "/sap/bw/modeling/" ||
               path == "/sap/bw/modeling";
    }

    // Return the appropriate CSRF token for the given request path.
    const std::optional<std::string>& CsrfTokenFor(std::string_view path) const {
        return IsBwPath(path) ? bw_csrf_token_ : csrf_token;
    }

    // Capture sap-contextid from response headers for stateful sessions.
    void CaptureContextId(const httplib::Headers& hdrs) {
        if (!stateful_) return;
        for (const auto& [key, value] : hdrs) {
            auto lower_key = key;
            std::transform(lower_key.begin(), lower_key.end(),
                           lower_key.begin(), ::tolower);
            if (lower_key == "sap-contextid") {
                sap_context_id_ = value;
                return;
            }
        }
    }

    // Capture set-cookie headers from response for session persistence.
    void CaptureCookies(const httplib::Headers& hdrs) {
        for (const auto& [key, value] : hdrs) {
            if (!adt_utils::IEquals(key, "set-cookie")) {
                continue;
            }
            auto semi = value.find(';');
            auto nv = value.substr(0, semi);
            auto eq = nv.find('=');
            if (eq != std::string::npos) {
                cookies_[nv.substr(0, eq)] = nv.substr(eq + 1);
            }
        }
    }

    // Inject stateful session headers into the request.
    // The X-sap-adt-sessiontype header is required for lock/write/unlock flows.
    // Context is carried via cookies (set-cookie: sap-contextid), not headers.
    void InjectStatefulHeaders(httplib::Headers& hdrs) const {
        if (!stateful_) return;
        hdrs.emplace("X-sap-adt-sessiontype", "stateful");
    }

    // Inject BW default headers expected by BW modeling services.
    void InjectBwHeaders(std::string_view path, httplib::Headers& hdrs) const {
        if (!IsBwPath(path)) return;
        auto has_bwmt_level = std::any_of(
            hdrs.begin(), hdrs.end(),
            [](const auto& kv) { return adt_utils::IEquals(kv.first, "bwmt-level"); });
        if (!has_bwmt_level) {
            hdrs.emplace("bwmt-level", "50");
        }
    }

    static bool IsSensitiveHeader(std::string_view key) {
        std::string lower_key(key);
        std::transform(lower_key.begin(), lower_key.end(),
                       lower_key.begin(), ::tolower);
        return lower_key == "cookie" ||
               lower_key == "authorization" ||
               lower_key == "sap-contextid" ||
               lower_key == "x-csrf-token";
    }

    // Log request headers at DEBUG level.
    static void LogRequestHeaders(const httplib::Headers& hdrs) {
        for (const auto& [k, v] : hdrs) {
            if (IsSensitiveHeader(k)) {
                LogDebug("http", "  > " + k + ": <redacted>");
            } else {
                LogDebug("http", "  > " + k + ": " + v);
            }
        }
    }

    // Log response status, notable headers, and body for errors.
    static void LogResponse(int status, const httplib::Headers& hdrs,
                            const std::string& body) {
        LogInfo("http", "  < " + std::to_string(status));
        for (const auto& [k, v] : hdrs) {
            if (adt_utils::IEquals(k, "set-cookie") || IsSensitiveHeader(k)) {
                LogDebug("http", "  < " + k + ": <redacted>");
            }
        }
        // Log response body at debug level for error responses.
        if (status >= 400 && !body.empty()) {
            constexpr size_t kMaxBodyLog = 2000;
            if (body.size() <= kMaxBodyLog) {
                LogDebug("http", "  < body: " + body);
            } else {
                LogDebug("http", "  < body: " + body.substr(0, kMaxBodyLog) + "... (truncated)");
            }
        }
    }

    // Execute a GET, returning our HttpResponse.
    Result<HttpResponse, Error> DoGet(std::string_view path,
                                      const HttpHeaders& extra_headers) {
        if (configuration_error_) return Result<HttpResponse, Error>::Err(*configuration_error_);
        if (refresh_error_ && path != "/sap/public/bc/icf/logoff") {
            return Result<HttpResponse, Error>::Err(*refresh_error_);
        }
        if (terminal_error_ && path != "/sap/public/bc/icf/logoff") {
            return Result<HttpResponse, Error>::Err(*terminal_error_);
        }
        auto hdrs = BuildRequestHeaders(extra_headers, sap_client, accept_language,
                                        CsrfTokenFor(path), cookies_,
                                        stateful_);
        InjectStatefulHeaders(hdrs);
        InjectBwHeaders(path, hdrs);
        LogInfo("http", "GET " + std::string(path));
        LogRequestHeaders(hdrs);
        auto res = Exchange("Get", "GET", path, hdrs);
        if (!res) {
            return Result<HttpResponse, Error>::Err(res.Error());
        }
        LogResponse(res.Value().status, res.Value().headers, res.Value().body);
        CaptureContextId(res.Value().headers);
        CaptureCookies(res.Value().headers);
        if (path.substr(0, path.find('?')) == "/sap/public/bc/icf/logoff" &&
            res.Value().status >= 200 && res.Value().status < 300) {
            negotiate_binding_.reset();
            negotiate_cleanup_binding_.reset();
            for (auto it = cookies_.begin(); it != cookies_.end();) {
                const auto& name = it->first;
                if (options.kerberos_principal || name == "sap-contextid" || name == "MYSAPSSO2" ||
                    name.rfind("SAP_SESSIONID_", 0) == 0) {
                    it = cookies_.erase(it);
                } else {
                    ++it;
                }
            }
            csrf_token.reset();
            bw_csrf_token_.reset();
            sap_context_id_.clear();
        }
        RememberSessionFailure("Get", path, res.Value().status, res.Value().body);
        return Result<HttpResponse, Error>::Ok(HttpResponse{
            res.Value().status, ToHttpHeaders(res.Value().headers), res.Value().body});
    }

    // Execute a POST, returning our HttpResponse.
    Result<HttpResponse, Error> DoPost(std::string_view path,
                                       std::string_view body,
                                       std::string_view content_type,
                                       const HttpHeaders& extra_headers) {
        if (configuration_error_) return Result<HttpResponse, Error>::Err(*configuration_error_);
        if (refresh_error_) return Result<HttpResponse, Error>::Err(*refresh_error_);
        if (terminal_error_) return Result<HttpResponse, Error>::Err(*terminal_error_);
        auto hdrs = BuildRequestHeaders(extra_headers, sap_client, accept_language,
                                        CsrfTokenFor(path), cookies_,
                                        stateful_);
        InjectStatefulHeaders(hdrs);
        InjectBwHeaders(path, hdrs);
        LogInfo("http", "POST " + std::string(path));
        LogRequestHeaders(hdrs);
        auto res = Exchange("Post", "POST", path, hdrs, body, content_type);
        if (!res) {
            return Result<HttpResponse, Error>::Err(res.Error());
        }
        LogResponse(res.Value().status, res.Value().headers, res.Value().body);
        CaptureContextId(res.Value().headers);
        CaptureCookies(res.Value().headers);
        RememberSessionFailure("Post", path, res.Value().status, res.Value().body);
        return Result<HttpResponse, Error>::Ok(HttpResponse{
            res.Value().status, ToHttpHeaders(res.Value().headers), res.Value().body});
    }

    // Execute a PUT, returning our HttpResponse.
    Result<HttpResponse, Error> DoPut(std::string_view path,
                                      std::string_view body,
                                      std::string_view content_type,
                                      const HttpHeaders& extra_headers) {
        if (configuration_error_) return Result<HttpResponse, Error>::Err(*configuration_error_);
        if (refresh_error_) return Result<HttpResponse, Error>::Err(*refresh_error_);
        if (terminal_error_) return Result<HttpResponse, Error>::Err(*terminal_error_);
        auto hdrs = BuildRequestHeaders(extra_headers, sap_client, accept_language,
                                        CsrfTokenFor(path), cookies_,
                                        stateful_);
        InjectStatefulHeaders(hdrs);
        InjectBwHeaders(path, hdrs);
        LogInfo("http", "PUT " + std::string(path));
        LogRequestHeaders(hdrs);
        auto res = Exchange("Put", "PUT", path, hdrs, body, content_type);
        if (!res) {
            return Result<HttpResponse, Error>::Err(res.Error());
        }
        LogResponse(res.Value().status, res.Value().headers, res.Value().body);
        CaptureContextId(res.Value().headers);
        CaptureCookies(res.Value().headers);
        RememberSessionFailure("Put", path, res.Value().status, res.Value().body);
        return Result<HttpResponse, Error>::Ok(HttpResponse{
            res.Value().status, ToHttpHeaders(res.Value().headers), res.Value().body});
    }

    // Execute a DELETE, returning our HttpResponse.
    Result<HttpResponse, Error> DoDelete(std::string_view path,
                                         const HttpHeaders& extra_headers) {
        if (configuration_error_) return Result<HttpResponse, Error>::Err(*configuration_error_);
        if (refresh_error_) return Result<HttpResponse, Error>::Err(*refresh_error_);
        if (terminal_error_) return Result<HttpResponse, Error>::Err(*terminal_error_);
        auto hdrs = BuildRequestHeaders(extra_headers, sap_client, accept_language,
                                        CsrfTokenFor(path), cookies_,
                                        stateful_);
        InjectStatefulHeaders(hdrs);
        InjectBwHeaders(path, hdrs);
        LogInfo("http", "DELETE " + std::string(path));
        LogRequestHeaders(hdrs);
        auto res = Exchange("Delete", "DELETE", path, hdrs);
        if (!res) {
            return Result<HttpResponse, Error>::Err(res.Error());
        }
        LogResponse(res.Value().status, res.Value().headers, res.Value().body);
        CaptureContextId(res.Value().headers);
        CaptureCookies(res.Value().headers);
        RememberSessionFailure("Delete", path, res.Value().status, res.Value().body);
        return Result<HttpResponse, Error>::Ok(HttpResponse{
            res.Value().status, ToHttpHeaders(res.Value().headers), res.Value().body});
    }

    // Fetch a new CSRF token. When request_path targets BW, fetch from
    // /sap/bw/modeling/discovery; otherwise /sap/bc/adt/discovery. SAP
    // scopes CSRF tokens per application path — an ADT token is rejected
    // by the BW endpoint and vice versa.
    Result<std::string, Error> DoFetchCsrfToken(
            std::string_view request_path = "") {
        if (configuration_error_) return Result<std::string, Error>::Err(*configuration_error_);
        if (refresh_error_) return Result<std::string, Error>::Err(*refresh_error_);
        if (terminal_error_) return Result<std::string, Error>::Err(*terminal_error_);
        const bool bw = IsBwPath(request_path);
        const auto fetch_from = [&](const std::string& fetch_path) -> Result<std::string, Error> {
            HttpHeaders extra;
            extra["x-csrf-token"] = "fetch";
            auto hdrs = BuildRequestHeaders(extra, sap_client, accept_language, std::nullopt,
                                            cookies_, stateful_);
            InjectStatefulHeaders(hdrs);
            InjectBwHeaders(fetch_path, hdrs);

            LogInfo("http", "GET " + fetch_path + " (CSRF fetch)");
            LogRequestHeaders(hdrs);
            auto res = Exchange("FetchCsrfToken", "GET", fetch_path, hdrs);
            if (!res) {
                return Result<std::string, Error>::Err(res.Error());
            }
            LogResponse(res.Value().status, res.Value().headers, res.Value().body);
            // Even a refused CSRF fetch can establish a security session.
            CaptureCookies(res.Value().headers);
            CaptureContextId(res.Value().headers);
            if (res.Value().status != 200) {
                auto error = MakeSessionHttpError("FetchCsrfToken", fetch_path, res.Value().status, res.Value().body);
                if (error.IsSessionFailure()) terminal_error_ = error;
                return Result<std::string, Error>::Err(error);
            }

            auto token = adt_utils::FindHeaderValueCi(
                ToHttpHeaders(res.Value().headers), "x-csrf-token");
            if (!token.has_value()) {
                return Result<std::string, Error>::Err(
                    MakeSessionError("FetchCsrfToken", fetch_path,
                                     res.Value().status,
                                     "No x-csrf-token header in response",
                                     ErrorCategory::CsrfToken));
            }
            if (bw) {
                bw_csrf_token_ = *token;
            } else {
                csrf_token = *token;
            }
            return Result<std::string, Error>::Ok(*token);
        };

        if (bw) {
            return fetch_from("/sap/bw/modeling/discovery");
        }

        return fetch_from("/sap/bc/adt/discovery");
    }
};

// ---------------------------------------------------------------------------
// AdtSession — constructor / destructor / move
// ---------------------------------------------------------------------------

AdtSession::AdtSession(const std::string& host,
                       uint16_t port,
                       bool use_https,
                       const std::string& user,
                       const std::string& password,
                       const SapClient& sap_client,
                       const AdtSessionOptions& options,
                       std::shared_ptr<detail::IHttpTransportFactory> transport_factory,
                       std::shared_ptr<detail::INegotiateContextFactory> negotiate_factory)
    : impl_(std::make_unique<Impl>(host, port, use_https, user, password,
                                   sap_client.Value(), options, std::move(transport_factory), std::move(negotiate_factory))) {}

namespace {

// SAP's logon (security) session cookie: SAP_SESSIONID_<SID>_<CLIENT>.
bool HoldsLogonSession(const std::map<std::string, std::string>& cookies) {
    for (const auto& [name, _] : cookies) {
        if (name.rfind("SAP_SESSIONID_", 0) == 0) {
            return true;
        }
    }
    return false;
}

}  // namespace

// Ends the logon on the server - and with it any stateful ABAP context -
// through ICF's logoff service, then forgets everything bound to it (logon
// and context cookies, CSRF tokens). The next request logs on afresh.
//
// Measured on A4H (TH_USER_LIST): a stateful session left behind stays a
// user context until rdisp/plugin_auto_logout (30 min); at 400 per user SAP
// refuses new stateful sessions ("400 Service cannot be reached") and then
// every request ("429 Too Many Logons"), for every tool of that user.
// `sap-sessioncmd=close` (parameter or header) and `sap-sessioncmd=logoff`
// on an ADT URL are answered 200 but end nothing; /sap/public/bc/icf/logoff
// does. Best effort: on failure the session times out on the server.
bool AdtSession::EndServerSession() {
    // An explicit end takes ownership back from any exported session file.
    // If logoff fails, destruction must still retry cleanup.
    impl_->keep_logon_ = false;
    // Logoff needs the security cookie, not a new stateful ABAP context.
    const bool stateful = impl_->stateful_;
    impl_->stateful_ = false;
    auto ended = impl_->DoGet("/sap/public/bc/icf/logoff", {});
    impl_->stateful_ = stateful;
    if (ended.IsErr() || ended.Value().status_code < 200 || ended.Value().status_code >= 300) {
        auto error = ended.IsErr() ? ended.Error() : Error::FromHttpStatus(
            "Logoff", "/sap/public/bc/icf/logoff", ended.Value().status_code, ended.Value().body);
        error.session_failure = true;
        if (!impl_->terminal_error_) impl_->terminal_error_ = error;
        LogWarn("http", "Logging off failed; stopping further work and retaining the session "
                        "for final cleanup: " + error.message);
        return false;
    }
    // DoGet cleared the security cookies and tokens after successful logoff.
    return true;
}

// A session nobody will continue (no --session-file) logs off when it goes
// away, so a CI job running hundreds of commands as one user leaves nothing
// open on the server.
AdtSession::~AdtSession() {
    if (!impl_ || (impl_->keep_logon_ && !impl_->terminal_error_) ||
        (!impl_->negotiate_cleanup_binding_ && !HoldsLogonSession(impl_->cookies_) && impl_->cookies_.count("sap-contextid") == 0)) {
        return;
    }
    try {
        EndServerSession();
    } catch (...) {
        // A destructor must not throw; the session times out on the server.
    }
}

// ---------------------------------------------------------------------------
// Get — with 403 CSRF retry
// ---------------------------------------------------------------------------
std::string AdtSession::LogonUserName() const { return impl_->logon_user; }

Result<HttpResponse, Error> AdtSession::Get(std::string_view path,
                                            const HttpHeaders& headers) {
    auto result = impl_->DoGet(path, headers);
    if (result.IsErr()) {
        return result;
    }

    // On 403, try re-fetching CSRF token and retry once — but only if the
    // body doesn't contain a SAP application error (e.g., BW lock conflict).
    if (impl_->options.retry_csrf_on_get && result.Value().status_code == 403 &&
        !HasSapErrorInBody(result.Value().body)) {
        auto token_result = impl_->DoFetchCsrfToken(path);
        if (token_result.IsErr()) {
            return Result<HttpResponse, Error>::Err(std::move(token_result).Error());
        }
        return impl_->DoGet(path, headers);
    }

    return result;
}

// ---------------------------------------------------------------------------
// Post — with 403 CSRF retry
// ---------------------------------------------------------------------------
Result<HttpResponse, Error> AdtSession::Post(std::string_view path,
                                             std::string_view body,
                                             std::string_view content_type,
                                             const HttpHeaders& headers) {
    // Ensure we have a CSRF token for mutating requests.
    if (!impl_->CsrfTokenFor(path).has_value()) {
        auto token_result = impl_->DoFetchCsrfToken(path);
        if (token_result.IsErr()) {
            return Result<HttpResponse, Error>::Err(std::move(token_result).Error());
        }
    }

    auto result = impl_->DoPost(path, body, content_type, headers);
    if (result.IsErr()) {
        return result;
    }

    // On 403, re-fetch CSRF token and retry once — but only if the
    // body doesn't contain a SAP application error (e.g., BW lock conflict).
    if (result.Value().status_code == 403 &&
        !HasSapErrorInBody(result.Value().body)) {
        auto token_result = impl_->DoFetchCsrfToken(path);
        if (token_result.IsErr()) {
            return Result<HttpResponse, Error>::Err(std::move(token_result).Error());
        }
        return impl_->DoPost(path, body, content_type, headers);
    }

    return result;
}

// ---------------------------------------------------------------------------
// Delete — with 403 CSRF retry
// ---------------------------------------------------------------------------
Result<HttpResponse, Error> AdtSession::Delete(std::string_view path,
                                               const HttpHeaders& headers) {
    // Ensure we have a CSRF token for mutating requests.
    if (!impl_->CsrfTokenFor(path).has_value()) {
        auto token_result = impl_->DoFetchCsrfToken(path);
        if (token_result.IsErr()) {
            return Result<HttpResponse, Error>::Err(std::move(token_result).Error());
        }
    }

    auto result = impl_->DoDelete(path, headers);
    if (result.IsErr()) {
        return result;
    }

    // On 403, re-fetch CSRF token and retry once — but only if the
    // body doesn't contain a SAP application error.
    if (result.Value().status_code == 403 &&
        !HasSapErrorInBody(result.Value().body)) {
        auto token_result = impl_->DoFetchCsrfToken(path);
        if (token_result.IsErr()) {
            return Result<HttpResponse, Error>::Err(std::move(token_result).Error());
        }
        return impl_->DoDelete(path, headers);
    }

    return result;
}

// ---------------------------------------------------------------------------
// Put — with 403 CSRF retry
// ---------------------------------------------------------------------------
Result<HttpResponse, Error> AdtSession::Put(std::string_view path,
                                            std::string_view body,
                                            std::string_view content_type,
                                            const HttpHeaders& headers) {
    // Ensure we have a CSRF token for mutating requests.
    if (!impl_->CsrfTokenFor(path).has_value()) {
        auto token_result = impl_->DoFetchCsrfToken(path);
        if (token_result.IsErr()) {
            return Result<HttpResponse, Error>::Err(std::move(token_result).Error());
        }
    }

    auto result = impl_->DoPut(path, body, content_type, headers);
    if (result.IsErr()) {
        return result;
    }

    // On 403, re-fetch CSRF token and retry once — but only if the
    // body doesn't contain a SAP application error.
    if (result.Value().status_code == 403 &&
        !HasSapErrorInBody(result.Value().body)) {
        auto token_result = impl_->DoFetchCsrfToken(path);
        if (token_result.IsErr()) {
            return Result<HttpResponse, Error>::Err(std::move(token_result).Error());
        }
        return impl_->DoPut(path, body, content_type, headers);
    }

    return result;
}

// ---------------------------------------------------------------------------
// SetStateful / IsStateful
// ---------------------------------------------------------------------------
void AdtSession::SetReadTimeout(std::optional<std::chrono::seconds> timeout) {
    impl_->read_timeout_ = timeout;
}

void AdtSession::SetStateful(bool enabled) {
    // A handler unwinding an operation rejected during credential refresh
    // must not discard a previously established lock. Exit and identity
    // rotation still call EndServerSession directly for required cleanup.
    if (!enabled && impl_->refresh_error_) return;
    // Leaving stateful mode ends the server-side ABAP session as well, like
    // Eclipse does when it drops a session (see EndServerSession for why
    // merely forgetting the context id is not enough).
    if (!enabled && impl_->stateful_ && impl_->cookies_.count("sap-contextid") > 0) {
        EndServerSession();
    }
    impl_->stateful_ = enabled;
    if (!enabled) {
        impl_->sap_context_id_.clear();
    }
}

bool AdtSession::RecoverForNextOperation() {
    if (impl_->options.kerberos_principal && impl_->terminal_error_) {
        // Never replace a failed stateful context: a server-side lock may still
        // exist. Independent stateless operations may start a fresh handshake,
        // which also causes IdentifiedSession to recheck the bound SAP identity.
        if (impl_->stateful_) return false;
        const bool context_remains = !impl_->sap_context_id_.empty() || impl_->cookies_.count("sap-contextid");
        // After the workflow leaves stateful mode, retry cleanup, but never
        // infer that an ABAP lock was released merely from an HTTP 401.
        if (context_remains && !EndServerSession()) return false;
        // A 401 invalidates the security session. Other failures can leave a
        // live SAP logon; retain its cookies until cleanup actually succeeds.
        if ((impl_->negotiate_cleanup_binding_ ||
             (impl_->terminal_error_->http_status != 401 && HoldsLogonSession(impl_->cookies_))) &&
            !EndServerSession()) return false;
        impl_->negotiate_binding_.reset();
        impl_->csrf_token.reset();
        impl_->bw_csrf_token_.reset();
        impl_->cookies_.clear();
        impl_->terminal_error_.reset();
        return true;
    }
    bool refresh_recovered = false;
    if (impl_->options.client_certificate_path || impl_->options.client_key_path) {
        // Reuse the complete TLS setup and validation path. Never transfer an
        // old certificate's cookies or CSRF tokens to a replacement identity.
        auto refreshed = std::make_unique<Impl>(impl_->host_, impl_->port_, impl_->use_https_,
            impl_->logon_user, "", impl_->sap_client, impl_->options, impl_->transport_factory_);
        if (refreshed->configuration_error_) {
            // Keep old loaded credentials available for logoff even if files
            // are temporarily missing/mismatched during a rotation.
            impl_->refresh_error_ = refreshed->configuration_error_;
            return true;
        }
        refresh_recovered = impl_->refresh_error_.has_value();
        impl_->refresh_error_.reset();
        const bool identity_changed = refreshed->SessionBinding() != impl_->SessionBinding();
        if (identity_changed || impl_->configuration_error_) {
            // The existing context still uses the loaded old identity. A failed
            // logoff remains terminal; silently dropping it would leak a lock.
            impl_->configuration_error_.reset();
            if ((HoldsLogonSession(impl_->cookies_) || impl_->cookies_.count("sap-contextid") > 0) &&
                !EndServerSession()) return true;
            impl_ = std::move(refreshed);
            return true;
        }
    }
    if (!impl_->terminal_error_) return refresh_recovered;
    if ((HoldsLogonSession(impl_->cookies_) || impl_->cookies_.count("sap-contextid") > 0) &&
        !EndServerSession()) return true;
    impl_->csrf_token.reset();
    impl_->bw_csrf_token_.reset();
    impl_->sap_context_id_.clear();
    impl_->cookies_.clear();
    impl_->stateful_ = false;
    impl_->terminal_error_.reset();
    return true;
}

void AdtSession::ResetStatefulSession() {
    if (impl_->terminal_error_) return;
    if (HoldsLogonSession(impl_->cookies_) || impl_->cookies_.count("sap-contextid") > 0) {
        EndServerSession();
    }
    if (!impl_->terminal_error_) {
        impl_->csrf_token.reset();
        impl_->bw_csrf_token_.reset();
        impl_->sap_context_id_.clear();
        impl_->cookies_.clear();
    }
}

bool AdtSession::IsStateful() const {
    return impl_->stateful_;
}

// ---------------------------------------------------------------------------
// FetchCsrfToken
// ---------------------------------------------------------------------------
Result<std::string, Error> AdtSession::FetchCsrfToken() {
    return impl_->DoFetchCsrfToken();
}

// ---------------------------------------------------------------------------
// PollUntilComplete
// ---------------------------------------------------------------------------
Result<PollResult, Error> AdtSession::PollUntilComplete(
    std::string_view location_url,
    std::chrono::seconds timeout) {
    auto start = std::chrono::steady_clock::now();
    const auto deadline = start + timeout;

    while (true) {
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start);

        auto result = impl_->DoGet(location_url, {});
        if (result.IsErr()) {
            return Result<PollResult, Error>::Err(std::move(result).Error());
        }

        const auto& resp = result.Value();

        // Completed: 200 OK
        if (resp.status_code == 200) {
            elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - start);
            return Result<PollResult, Error>::Ok(
                PollResult{PollStatus::Completed, resp.body, elapsed});
        }

        // Still running: 202 Accepted
        if (resp.status_code == 202) {
            // Check timeout before sleeping.
            if (std::chrono::steady_clock::now() >= deadline) {
                elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - start);
                return Result<PollResult, Error>::Err(Error{
                    "PollUntilComplete",
                    std::string(location_url),
                    resp.status_code,
                    "Timed out waiting for async operation after " +
                        std::to_string(elapsed.count()) + "ms",
                    std::nullopt,
                    ErrorCategory::Timeout});
            }
            std::this_thread::sleep_for(impl_->options.poll_interval);
            continue;
        }

        // Failed: any other status
        elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start);
        return Result<PollResult, Error>::Ok(
            PollResult{PollStatus::Failed, resp.body, elapsed});
    }
}

// ---------------------------------------------------------------------------
// SaveSession / LoadSession
// ---------------------------------------------------------------------------
Result<void, Error> AdtSession::SaveSession(const std::string& path) const {
    if (impl_->options.kerberos_principal) {
        return Result<void, Error>::Err(MakeSessionError("SaveSession", path, std::nullopt,
            "HTTP Negotiate cannot export or import a process-bound security context; use one MCP process",
            ErrorCategory::Validation));
    }
    // A failed resave must not leave a loaded context orphaned on the server.
    impl_->keep_logon_ = false;
    if (impl_->configuration_error_) return Result<void, Error>::Err(*impl_->configuration_error_);
    nlohmann::json j;
    j["binding"] = impl_->SessionBinding();
    if (impl_->csrf_token.has_value()) {
        j["csrf_token"] = *impl_->csrf_token;
    }
    if (impl_->bw_csrf_token_.has_value()) {
        j["bw_csrf_token"] = *impl_->bw_csrf_token_;
    }
    j["stateful"] = impl_->stateful_;
    j["context_id"] = impl_->sap_context_id_;
    j["cookies"] = impl_->cookies_;

    const auto persisted = PersistSessionAtomically(path, j.dump(2));
    if (persisted.IsErr()) {
        return Result<void, Error>::Err(MakeSessionError("SaveSession", path, std::nullopt,
            persisted.Error() + "; server session cleanup remains owned by this process"));
    }
    impl_->keep_logon_ = true;
    return Result<void, Error>::Ok();
}

Result<void, Error> AdtSession::LoadSession(const std::string& path) {
    if (impl_->options.kerberos_principal) {
        return Result<void, Error>::Err(MakeSessionError("LoadSession", path, std::nullopt,
            "HTTP Negotiate cannot export or import a process-bound security context; use one MCP process",
            ErrorCategory::Validation));
    }
    std::ifstream ifs(path);
    if (!ifs) {
        return Result<void, Error>::Err(
            MakeSessionError("LoadSession", path, std::nullopt,
                             "Failed to open session file"));
    }

    nlohmann::json j;
    try {
        ifs >> j;
    } catch (const nlohmann::json::parse_error& e) {
        return Result<void, Error>::Err(
            MakeSessionError("LoadSession", path, std::nullopt,
                             "Malformed JSON: " + std::string(e.what())));
    }

    if (impl_->configuration_error_) return Result<void, Error>::Err(*impl_->configuration_error_);
    const bool certificate_auth = impl_->options.client_certificate_path || impl_->options.client_key_path ||
                                  impl_->options.windows_certificate_thumbprint;
    if ((certificate_auth && !j.contains("binding")) ||
        (j.contains("binding") && j["binding"] != impl_->SessionBinding())) {
        return Result<void, Error>::Err(MakeSessionError("LoadSession", path, std::nullopt,
            "Session file does not match the server, SAP client, or authentication identity; start a new session",
            ErrorCategory::Authentication));
    }

    if (j.contains("csrf_token") && j["csrf_token"].is_string()) {
        impl_->csrf_token = j["csrf_token"].get<std::string>();
    }
    if (j.contains("bw_csrf_token") && j["bw_csrf_token"].is_string()) {
        impl_->bw_csrf_token_ = j["bw_csrf_token"].get<std::string>();
    }
    if (j.contains("stateful") && j["stateful"].is_boolean()) {
        impl_->stateful_ = j["stateful"].get<bool>();
    }
    if (j.contains("context_id") && j["context_id"].is_string()) {
        impl_->sap_context_id_ = j["context_id"].get<std::string>();
    }
    if (j.contains("cookies") && j["cookies"].is_object()) {
        impl_->cookies_ =
            j["cookies"].get<std::map<std::string, std::string>>();
    }
    impl_->keep_logon_ = true;

    return Result<void, Error>::Ok();
}

} // namespace erpl_adt
