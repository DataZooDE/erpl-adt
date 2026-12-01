#include "../../src/adt/tls_channel_binding.hpp"
#include <catch2/catch_test_macros.hpp>
#include <openssl/evp.h>
#include <openssl/err.h>
#include <openssl/ec.h>
#include <openssl/rsa.h>
#include <openssl/x509.h>
#include <array>
#include <memory>
#include <string>

using namespace erpl_adt;
using namespace erpl_adt::detail;

namespace {
std::string Certificate(const EVP_MD* signature_digest, int key_type = EVP_PKEY_RSA,
                        bool pss = false, bool unusual_pss = false) {
    std::unique_ptr<EVP_PKEY_CTX, decltype(&EVP_PKEY_CTX_free)> context(
        EVP_PKEY_CTX_new_id(key_type, nullptr),
        EVP_PKEY_CTX_free);
    REQUIRE(context);
    REQUIRE(EVP_PKEY_keygen_init(context.get()) == 1);
    if (key_type == EVP_PKEY_RSA) REQUIRE(EVP_PKEY_CTX_set_rsa_keygen_bits(context.get(), 2048) == 1);
    if (key_type == EVP_PKEY_EC) REQUIRE(EVP_PKEY_CTX_set_ec_paramgen_curve_nid(context.get(), NID_X9_62_prime256v1) == 1);
    EVP_PKEY* generated = nullptr;
    const auto generated_ok = EVP_PKEY_keygen(context.get(), &generated);
    std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)> key(generated, EVP_PKEY_free);
    REQUIRE(generated_ok == 1);
    std::unique_ptr<X509, decltype(&X509_free)> certificate(X509_new(), X509_free);
    REQUIRE(certificate);
    REQUIRE(X509_set_version(certificate.get(), 2) == 1);
    REQUIRE(ASN1_INTEGER_set(X509_get_serialNumber(certificate.get()), 1) == 1);
    REQUIRE(X509_gmtime_adj(X509_getm_notBefore(certificate.get()), 0));
    REQUIRE(X509_gmtime_adj(X509_getm_notAfter(certificate.get()), 3600));
    REQUIRE(X509_set_pubkey(certificate.get(), key.get()) == 1);
    auto* name = X509_get_subject_name(certificate.get());
    const unsigned char common_name[] = "channel-binding.test";
    REQUIRE(X509_NAME_add_entry_by_txt(name, "CN", MBSTRING_ASC, common_name, -1, -1, 0) == 1);
    REQUIRE(X509_set_issuer_name(certificate.get(), name) == 1);
    if (pss) {
        std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> signing(EVP_MD_CTX_new(), EVP_MD_CTX_free);
        REQUIRE(signing);
        EVP_PKEY_CTX* signing_key = nullptr;
        REQUIRE(EVP_DigestSignInit(signing.get(), &signing_key, signature_digest, nullptr, key.get()) == 1);
        REQUIRE(EVP_PKEY_CTX_set_rsa_padding(signing_key, RSA_PKCS1_PSS_PADDING) == 1);
        if (unusual_pss) {
            REQUIRE(EVP_PKEY_CTX_set_rsa_mgf1_md(signing_key, EVP_sha256()) == 1);
            REQUIRE(EVP_PKEY_CTX_set_rsa_pss_saltlen(signing_key, 8) == 1);
        }
        REQUIRE(X509_sign_ctx(certificate.get(), signing.get()) > 0);
    } else {
        REQUIRE(X509_sign(certificate.get(), key.get(), signature_digest) > 0);
    }
    const auto size = i2d_X509(certificate.get(), nullptr);
    REQUIRE(size > 0);
    std::string der(static_cast<std::size_t>(size), '\0');
    auto* cursor = reinterpret_cast<unsigned char*>(der.data());
    REQUIRE(i2d_X509(certificate.get(), &cursor) == size);
    return der;
}

std::string Digest(const std::string& der, const EVP_MD* algorithm) {
    std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
    unsigned int length = 0;
    REQUIRE(EVP_Digest(der.data(), der.size(), digest.data(), &length, algorithm, nullptr) == 1);
    return std::string(reinterpret_cast<const char*>(digest.data()), length);
}
}

TEST_CASE("TLS endpoint binding follows the certificate signature hash", "[negotiate][channel-binding]") {
    for (const auto* algorithm : {EVP_sha256(), EVP_sha384(), EVP_sha512()}) {
        const auto der = Certificate(algorithm);
        const auto result = DeriveTlsServerEndPoint(der);
        REQUIRE(result.IsOk());
        CHECK(result.Value() == Digest(der, algorithm));
    }
}

TEST_CASE("TLS endpoint binding upgrades legacy certificate signature hashes", "[negotiate][channel-binding]") {
    for (const auto* algorithm : {EVP_md5(), EVP_sha1()}) {
        const auto der = Certificate(algorithm);
        const auto result = DeriveTlsServerEndPoint(der);
        REQUIRE(result.IsOk());
        CHECK(result.Value() == Digest(der, EVP_sha256()));
    }
}

TEST_CASE("TLS endpoint binding reads RSA PSS signature parameters", "[negotiate][channel-binding]") {
    const auto der = Certificate(EVP_sha384(), EVP_PKEY_RSA, true);
    const auto result = DeriveTlsServerEndPoint(der);
    REQUIRE(result.IsOk());
    CHECK(result.Value() == Digest(der, EVP_sha384()));
}

TEST_CASE("TLS endpoint binding fails closed for invalid certificate framing", "[negotiate][channel-binding]") {
    const auto der = Certificate(EVP_sha256());
    for (const auto& invalid : {std::string{}, std::string("not a certificate"),
                               der.substr(0, der.size() - 1), der + "trailing", der + der,
                               std::string(1024 * 1024 + 1, 'x')}) {
        const auto result = DeriveTlsServerEndPoint(invalid);
        REQUIRE(result.IsErr());
        CHECK(result.Error().category == ErrorCategory::Authentication);
        CHECK(result.Error().message.find("not a certificate") == std::string::npos);
    }
}

TEST_CASE("TLS binding failures do not contaminate the OpenSSL error queue", "[negotiate][channel-binding]") {
    ERR_clear_error();
    REQUIRE(DeriveTlsServerEndPoint("malformed").IsErr());
    CHECK(ERR_peek_error() == 0);
    ERR_clear_error();
    ERR_raise(ERR_LIB_USER, 123);
    const auto existing = ERR_peek_error();
    REQUIRE(existing != 0);
    REQUIRE(DeriveTlsServerEndPoint("malformed").IsErr());
    CHECK(ERR_get_error() == existing);
    CHECK(ERR_get_error() == 0);
    ERR_clear_error();
}

TEST_CASE("TLS binding rejects undefined signature digests with actionable errors", "[negotiate][channel-binding]") {
    for (const auto key_type : {EVP_PKEY_ED25519, EVP_PKEY_ED448}) {
        const auto result = DeriveTlsServerEndPoint(Certificate(nullptr, key_type));
        REQUIRE(result.IsErr());
        CHECK(result.Error().message.find("signature digest") != std::string::npos);
        CHECK(result.Error().operation == "Negotiate");
    }
}

TEST_CASE("TLS binding supports ECDSA and PSS parameter variants", "[negotiate][channel-binding]") {
    const auto ec = Certificate(EVP_sha256(), EVP_PKEY_EC);
    const auto ec_result = DeriveTlsServerEndPoint(ec);
    REQUIRE(ec_result.IsOk());
    CHECK(ec_result.Value() == Digest(ec, EVP_sha256()));
    const auto default_pss = Certificate(EVP_sha1(), EVP_PKEY_RSA, true);
    const auto default_result = DeriveTlsServerEndPoint(default_pss);
    REQUIRE(default_result.IsOk());
    CHECK(default_result.Value() == Digest(default_pss, EVP_sha256()));
    const auto unusual_pss = Certificate(EVP_sha384(), EVP_PKEY_RSA, true, true);
    const auto unusual_result = DeriveTlsServerEndPoint(unusual_pss);
    REQUIRE(unusual_result.IsOk());
    CHECK(unusual_result.Value() == Digest(unusual_pss, EVP_sha384()));
}

TEST_CASE("TLS binding matches an independently calculated certificate vector", "[negotiate][channel-binding]") {
    // Public test certificate generated with Python cryptography; expected
    // digest calculated separately with hashlib.sha256 over the DER bytes.
    const std::string hex =
        "308201283081cfa003020102020176300a06082a8648ce3d040302301e311c301a06035504030c13"
        "62696e64696e672d766563746f722e74657374301e170d3236303130313030303030305a170d3237"
        "303130313030303030305a301e311c301a06035504030c1362696e64696e672d766563746f722e74"
        "6573743059301306072a8648ce3d020106082a8648ce3d030107034200045db8d1260d9f23a0a64b"
        "dd0a8dd150ba1268fbede3407adfa9eab9377e49926c7b16c7cf22aeff50f730f4a44ff5003a653c"
        "220af8981f3bd0761427f28c04c1300a06082a8648ce3d040302034800304502204c65c9b2d7a0eb"
        "97e2fe8f2e65fc1579e8ff8fab11c05abbaf755ef067428426022100ffac150c29c505344c896d8c"
        "e1776e534254b96802ce981d0a874dd907c5b896"
        ;
    const auto decode = [](const std::string& value) {
        std::string bytes;
        for (std::size_t i = 0; i < value.size(); i += 2) {
            bytes += static_cast<char>(std::stoul(value.substr(i, 2), nullptr, 16));
        }
        return bytes;
    };
    const auto result = DeriveTlsServerEndPoint(decode(hex));
    REQUIRE(result.IsOk());
    CHECK(result.Value() == decode("ba443e1fb7e13580522365960f108050bb1d5c570e74da2557c3b3bbd844b6c6"));
}
