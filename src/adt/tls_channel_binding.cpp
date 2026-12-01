#include "tls_channel_binding.hpp"

#include <openssl/evp.h>
#include <openssl/err.h>
#include <cstddef>
#include <openssl/x509.h>
#include <array>
#include <memory>

namespace erpl_adt::detail {
namespace {
using BindingResult = Result<std::string, Error>;

// Isolate errors produced here without consuming a caller's existing errors.
class ErrorQueueScope final {
public:
    ErrorQueueScope() : marked_(ERR_set_mark() == 1) {}
    ~ErrorQueueScope() {
        if (marked_) ERR_pop_to_mark();
        else ERR_clear_error();
    }
    ErrorQueueScope(const ErrorQueueScope&) = delete;
    ErrorQueueScope& operator=(const ErrorQueueScope&) = delete;
private:
    bool marked_;
};

BindingResult BindingError(bool unsupported_digest = false) {
    Error error;
    error.category = ErrorCategory::Authentication;
    error.operation = "Negotiate";
    error.message = unsupported_digest
        ? "Server certificate signature digest is unsupported for TLS server-end-point channel binding"
        : "Cannot derive TLS server-end-point channel binding from malformed or oversized certificate data";
    error.hint = unsupported_digest
        ? "Ask the SAP administrator for an HTTPS certificate with a supported single signature digest, such as SHA-256."
        : "Check that the HTTPS transport supplies exactly one complete server certificate in DER format.";
    return BindingResult::Err(std::move(error));
}
} // namespace

BindingResult DeriveTlsServerEndPoint(std::string_view leaf_certificate_der) {
    const ErrorQueueScope error_scope;
    // Bound parsing and the conversion to OpenSSL's signed length on every OS.
    constexpr std::size_t max_certificate_size = 1024 * 1024;
    if (leaf_certificate_der.empty() || leaf_certificate_der.size() > max_certificate_size) {
        return BindingError();
    }
    const auto* begin = reinterpret_cast<const unsigned char*>(leaf_certificate_der.data());
    const auto* cursor = begin;
    std::unique_ptr<X509, decltype(&X509_free)> certificate(
        d2i_X509(nullptr, &cursor, static_cast<long>(leaf_certificate_der.size())), X509_free);
    if (!certificate || cursor != begin + leaf_certificate_der.size()) return BindingError();

    int digest_nid = NID_undef;
    // Unlike a signature-OID lookup, this also resolves RSA-PSS parameters.
    if (X509_get_signature_info(certificate.get(), &digest_nid, nullptr, nullptr, nullptr) != 1 ||
        digest_nid == NID_undef) return BindingError(true);
    // RFC 5929 section 4.1: replace MD5/SHA-1 with SHA-256, otherwise use
    // the signature's single digest. Undefined digests must fail closed.
    if (digest_nid == NID_md5 || digest_nid == NID_sha1) digest_nid = NID_sha256;
    const auto* algorithm = EVP_get_digestbynid(digest_nid);
    if (!algorithm) return BindingError(true);

    std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
    unsigned int length = 0;
    // Hash the original wire encoding, never a reconstructed certificate.
    if (EVP_Digest(leaf_certificate_der.data(), leaf_certificate_der.size(), digest.data(),
                   &length, algorithm, nullptr) != 1 || length == 0) return BindingError(true);
    return BindingResult::Ok(std::string(reinterpret_cast<const char*>(digest.data()), length));
}
} // namespace erpl_adt::detail
