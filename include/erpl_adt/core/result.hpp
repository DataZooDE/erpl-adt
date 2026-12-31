#pragma once

#include <cassert>
#include <optional>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// Result<T, E> — a discriminated union that holds either a value or an error.
// ---------------------------------------------------------------------------
template <typename T, typename E>
class Result {
public:
    // -- Factories ----------------------------------------------------------

    static Result Ok(const T& value) { return Result(OkTag{}, value); }
    static Result Ok(T&& value) { return Result(OkTag{}, std::move(value)); }

    static Result Err(const E& error) { return Result(ErrTag{}, error); }
    static Result Err(E&& error) { return Result(ErrTag{}, std::move(error)); }

    // -- Query --------------------------------------------------------------

    [[nodiscard]] bool IsOk() const noexcept { return storage_.index() == 0; }
    [[nodiscard]] bool IsErr() const noexcept { return storage_.index() == 1; }
    explicit operator bool() const noexcept { return IsOk(); }

    // -- Access (const&) ----------------------------------------------------

    [[nodiscard]] const T& Value() const& {
        assert(IsOk() && "Value() called on an Err Result");
        return std::get<0>(storage_);
    }

    [[nodiscard]] const E& Error() const& {
        assert(IsErr() && "Error() called on an Ok Result");
        return std::get<1>(storage_);
    }

    // -- Access (&&) --------------------------------------------------------

    [[nodiscard]] T Value() && {
        assert(IsOk() && "Value() called on an Err Result");
        return std::get<0>(std::move(storage_));
    }

    [[nodiscard]] E Error() && {
        assert(IsErr() && "Error() called on an Ok Result");
        return std::get<1>(std::move(storage_));
    }

    // -- ValueOr ------------------------------------------------------------

    [[nodiscard]] T ValueOr(T default_value) const& {
        if (IsOk()) {
            return std::get<0>(storage_);
        }
        return default_value;
    }

    [[nodiscard]] T ValueOr(T default_value) && {
        if (IsOk()) {
            return std::get<0>(std::move(storage_));
        }
        return default_value;
    }

    // -- Monadic: AndThen ---------------------------------------------------
    // fn: T -> Result<U, E>

    template <typename Fn>
    auto AndThen(Fn&& fn) const& -> std::invoke_result_t<Fn, const T&> {
        using ReturnType = std::invoke_result_t<Fn, const T&>;
        if (IsOk()) {
            return std::forward<Fn>(fn)(std::get<0>(storage_));
        }
        return ReturnType::Err(std::get<1>(storage_));
    }

    template <typename Fn>
    auto AndThen(Fn&& fn) && -> std::invoke_result_t<Fn, T&&> {
        using ReturnType = std::invoke_result_t<Fn, T&&>;
        if (IsOk()) {
            return std::forward<Fn>(fn)(std::get<0>(std::move(storage_)));
        }
        return ReturnType::Err(std::get<1>(std::move(storage_)));
    }

    // -- Monadic: Map -------------------------------------------------------
    // fn: T -> U

    template <typename Fn>
    auto Map(Fn&& fn) const& -> Result<std::invoke_result_t<Fn, const T&>, E> {
        using U = std::invoke_result_t<Fn, const T&>;
        if (IsOk()) {
            return Result<U, E>::Ok(std::forward<Fn>(fn)(std::get<0>(storage_)));
        }
        return Result<U, E>::Err(std::get<1>(storage_));
    }

    template <typename Fn>
    auto Map(Fn&& fn) && -> Result<std::invoke_result_t<Fn, T&&>, E> {
        using U = std::invoke_result_t<Fn, T&&>;
        if (IsOk()) {
            return Result<U, E>::Ok(std::forward<Fn>(fn)(std::get<0>(std::move(storage_))));
        }
        return Result<U, E>::Err(std::get<1>(std::move(storage_)));
    }

private:
    struct OkTag {};
    struct ErrTag {};

    Result(OkTag, const T& value) : storage_(std::in_place_index<0>, value) {}
    Result(OkTag, T&& value) : storage_(std::in_place_index<0>, std::move(value)) {}
    Result(ErrTag, const E& error) : storage_(std::in_place_index<1>, error) {}
    Result(ErrTag, E&& error) : storage_(std::in_place_index<1>, std::move(error)) {}

    // Copy-constructibility is inherited from std::variant: Result<T,E> is
    // copy-constructible iff both T and E are copy-constructible.
    // For move-only T (e.g. std::unique_ptr), always extract via:
    //   std::move(result).Value()
    std::variant<T, E> storage_;
};

// ---------------------------------------------------------------------------
// Result<void, E> — specialization for operations that succeed with no value.
// ---------------------------------------------------------------------------
template <typename E>
class Result<void, E> {
public:
    static Result Ok() { return Result(OkTag{}); }

    static Result Err(const E& error) { return Result(ErrTag{}, error); }
    static Result Err(E&& error) { return Result(ErrTag{}, std::move(error)); }

    [[nodiscard]] bool IsOk() const noexcept { return !error_.has_value(); }
    [[nodiscard]] bool IsErr() const noexcept { return error_.has_value(); }
    explicit operator bool() const noexcept { return IsOk(); }

    [[nodiscard]] const E& Error() const& {
        assert(IsErr() && "Error() called on an Ok Result");
        return *error_;
    }

    [[nodiscard]] E Error() && {
        assert(IsErr() && "Error() called on an Ok Result");
        return std::move(*error_);
    }

private:
    struct OkTag {};
    struct ErrTag {};

    explicit Result(OkTag) : error_(std::nullopt) {}
    Result(ErrTag, const E& error) : error_(error) {}
    Result(ErrTag, E&& error) : error_(std::move(error)) {}

    std::optional<E> error_;
};

// ---------------------------------------------------------------------------
// ErrorCategory — classifies errors for exit codes and structured output.
// ---------------------------------------------------------------------------
enum class ErrorCategory {
    Connection,
    Authentication,
    // Forbidden for a reason that is not a CSRF token problem — the service is
    // not activated on this release, or the user lacks the authorization. Kept
    // separate from CsrfToken so a 403 is not blamed on a stale token.
    Authorization,
    CsrfToken,
    NotFound,
    PackageError,
    CloneError,
    PullError,
    ActivationError,
    LockConflict,
    TestFailure,
    CheckError,
    TransportError,
    Timeout,
    // The ABAP code that was run ended in a runtime error (short dump, ST22).
    // Not an erpl-adt failure: exit code 99 as before (#89, not breaking),
    // the hint names the dump.
    RuntimeDump,
    // Invalid input - a missing argument, a bad flag value, a malformed
    // number. Exit code 2, like an unknown flag.
    Validation,
    // The run worked, but not everything could be read (yet): `log export`.
    Incomplete,
    Internal,
};

// ---------------------------------------------------------------------------
// FindMissingAdtRoute — the ADT path a 404 body names as not served at all.
// The BW Modeling API answers the same way for a path below /sap/bw/modeling/.
//
// Releases differ in the routes they serve, so a 404 has two meanings: the
// object does not exist, or this system has no such route (GitHub #35, #133).
// Measured: an unknown route answers T100 SADT_RESOURCE/002 with the path in
// T100KEY-V2. SADT_RESOURCE/002 alone proves nothing - a missing class answers
// with it too, but names "CLASS". The check does not depend on the language.
//
// nullopt means "not proven", never "the route exists": the body of an old
// release can look different. Where a fallback route exists, try it on any 404.
// ---------------------------------------------------------------------------
[[nodiscard]] std::optional<std::string> FindMissingAdtRoute(const std::string& response_body);

// ---------------------------------------------------------------------------
// Error — structured error type for ADT operations.
// ---------------------------------------------------------------------------
// What a 404 proves. Unknown is the honest default: the body of an old release
// or of an ICF error page says nothing. Never act on absence (create, delete,
// "not linked") unless it is ObjectMissing.
enum class NotFoundKind { Unknown, ObjectMissing, RouteMissing };

enum class TransportFailurePhase { Setup, Connect, Tls, Exchange, Proxy };

struct Error {
    std::string operation;
    std::string endpoint;
    std::optional<int> http_status;
    std::string message;
    std::optional<std::string> sap_error;
    ErrorCategory category = ErrorCategory::Internal;
    std::optional<std::string> hint = std::nullopt;

    // Set by the shared HTTP classifier, not inferred from translated display text.
    bool session_failure = false;
    std::optional<TransportFailurePhase> transport_failure_phase = std::nullopt;
    NotFoundKind not_found = NotFoundKind::Unknown;  // set for HTTP 404 only
    std::vector<std::string> candidates = {};  // URIs, when a name means several objects
    // The body was an HTML page: sap_error is the text of an ICF error page, not
    // a message of the application. An inactive ICF node answers like this.
    bool html_page = false;

    [[nodiscard]] bool IsSessionFailure() const {
        return session_failure || http_status == 429;
    }

    /// Create an Error from an HTTP status code with human-readable messages.
    /// Extracts SAP error messages from XML response bodies.
    static Error FromHttpStatus(const std::string& operation,
                                const std::string& endpoint,
                                int status_code,
                                const std::string& response_body = "");

    /// The error for a 404 on a named object. `message` says what is missing
    /// ("Table not found") and is used only when the body does not prove that
    /// the ADT route itself is missing on this system (see FindMissingAdtRoute).
    /// Use this instead of building a 404 error by hand.
    static Error NotFound(const std::string& operation,
                          const std::string& endpoint,
                          const std::string& message,
                          const std::string& response_body);

    [[nodiscard]] int ExitCode() const {
        switch (category) {
            case ErrorCategory::Connection:      return 1;
            case ErrorCategory::Authentication:  return 1;
            case ErrorCategory::Authorization:   return 1;
            case ErrorCategory::CsrfToken:       return 1;
            case ErrorCategory::NotFound:        return 2;
            case ErrorCategory::PackageError:    return 2;
            case ErrorCategory::CloneError:      return 3;
            case ErrorCategory::PullError:       return 4;
            case ErrorCategory::ActivationError: return 5;
            case ErrorCategory::LockConflict:    return 6;
            case ErrorCategory::TestFailure:     return 7;
            case ErrorCategory::CheckError:      return 8;
            case ErrorCategory::TransportError:  return 9;
            case ErrorCategory::Timeout:         return 10;
            case ErrorCategory::Incomplete:      return 11;
            case ErrorCategory::RuntimeDump:     return 99;
            case ErrorCategory::Validation:      return 2;
            case ErrorCategory::Internal:        return 99;
        }
        return 99;
    }

    [[nodiscard]] std::string CategoryName() const {
        switch (category) {
            case ErrorCategory::Connection:      return "connection";
            case ErrorCategory::Authentication:  return "authentication";
            case ErrorCategory::Authorization:   return "authorization";
            case ErrorCategory::CsrfToken:       return "csrf_token";
            case ErrorCategory::NotFound:        return "not_found";
            case ErrorCategory::PackageError:    return "package";
            case ErrorCategory::CloneError:      return "clone";
            case ErrorCategory::PullError:       return "pull";
            case ErrorCategory::ActivationError: return "activation";
            case ErrorCategory::LockConflict:    return "lock_conflict";
            case ErrorCategory::TestFailure:     return "test_failure";
            case ErrorCategory::CheckError:      return "check";
            case ErrorCategory::TransportError:  return "transport";
            case ErrorCategory::Timeout:         return "timeout";
            case ErrorCategory::Incomplete:      return "incomplete";
            case ErrorCategory::RuntimeDump:     return "runtime_dump";
            case ErrorCategory::Validation:      return "validation";
            case ErrorCategory::Internal:        return "internal";
        }
        return "internal";
    }

    [[nodiscard]] std::string ToString() const {
        std::ostringstream oss;
        oss << operation;
        if (!endpoint.empty()) {
            oss << " [" << endpoint << "]";
        }
        if (http_status.has_value()) {
            oss << " (HTTP " << *http_status << ")";
        }
        oss << ": " << message;
        if (sap_error.has_value() && !sap_error->empty()) {
            oss << " — SAP: " << *sap_error;
        }
        if (hint.has_value() && !hint->empty()) {
            oss << " — Hint: " << *hint;
        }
        return oss.str();
    }

    [[nodiscard]] std::string ToJson() const {
        auto escape_json = [](std::string_view s) {
            std::string escaped;
            escaped.reserve(s.size());
            constexpr char kHex[] = "0123456789abcdef";
            for (char ch : s) {
                switch (ch) {
                    case '"':  escaped += "\\\""; break;
                    case '\\': escaped += "\\\\"; break;
                    case '\b': escaped += "\\b"; break;
                    case '\f': escaped += "\\f"; break;
                    case '\n': escaped += "\\n"; break;
                    case '\r': escaped += "\\r"; break;
                    case '\t': escaped += "\\t"; break;
                    default: {
                        const auto c = static_cast<unsigned char>(ch);
                        if (c < 0x20) {
                            escaped += "\\u00";
                            escaped += kHex[(c >> 4) & 0x0f];
                            escaped += kHex[c & 0x0f];
                        } else {
                            escaped += static_cast<char>(c);
                        }
                        break;
                    }
                }
            }
            return escaped;
        };

        std::ostringstream oss;
        oss << R"({"error":{)";
        oss << R"("category":")" << CategoryName() << R"(",)";
        oss << R"("operation":")" << escape_json(operation) << R"(",)";
        if (!endpoint.empty()) {
            oss << R"("endpoint":")" << escape_json(endpoint) << R"(",)";
        }
        if (http_status.has_value()) {
            oss << R"("http_status":)" << *http_status << R"(,)";
        }
        oss << R"("message":")" << escape_json(message) << R"(",)";
        if (sap_error.has_value() && !sap_error->empty()) {
            oss << R"("sap_error":")" << escape_json(*sap_error) << R"(",)";
        }
        if (hint.has_value() && !hint->empty()) {
            oss << R"("hint":")" << escape_json(*hint) << R"(",)";
        }
        if (http_status == 404) {
            oss << R"("not_found":")"
                << (not_found == NotFoundKind::ObjectMissing  ? "object_missing"
                    : not_found == NotFoundKind::RouteMissing ? "route_missing"
                                                              : "unknown")
                << R"(",)";
        }
        if (!candidates.empty()) {
            oss << R"("candidates":[)";
            for (size_t i = 0; i < candidates.size(); ++i) {
                oss << (i > 0 ? "," : "") << '"' << escape_json(candidates[i]) << '"';
            }
            oss << "],";
        }
        oss << R"("exit_code":)" << ExitCode();
        oss << R"(}})";
        return oss.str();
    }

    friend std::ostream& operator<<(std::ostream& os, const Error& e) {
        return os << e.ToString();
    }

    bool operator==(const Error& other) const {
        return operation == other.operation &&
               endpoint == other.endpoint &&
               http_status == other.http_status &&
               message == other.message &&
               sap_error == other.sap_error &&
               category == other.category &&
               hint == other.hint &&
               not_found == other.not_found &&
               candidates == other.candidates &&
               transport_failure_phase == other.transport_failure_phase;
    }

    bool operator!=(const Error& other) const {
        return !(*this == other);
    }
};

} // namespace erpl_adt
