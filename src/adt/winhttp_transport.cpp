#include "http_transport.hpp"
#include "adt_utils.hpp"
#include "windows_proxy_policy.hpp"
#include <erpl_adt/core/log.hpp>

#include <algorithm>
#include <array>
#include <climits>
#include <cctype>
#include <limits>
#include <cstdlib>
#include <condition_variable>
#include <mutex>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <wincrypt.h>
#include <winhttp.h>
#endif

namespace erpl_adt::detail {
namespace {
Error TransportError(const std::string& message, ErrorCategory category = ErrorCategory::Authentication) {
    auto error = Error{"Connect", "", std::nullopt, message, std::nullopt, category};
    if (category == ErrorCategory::Authentication) error.transport_failure_phase = TransportFailurePhase::Setup;
    return error;
}

#ifdef _WIN32
// Windows handles are opaque API types; RAII keeps every early failure safe.
class InternetHandle {
public:
    explicit InternetHandle(HINTERNET handle = nullptr) : handle_(handle) {}
    ~InternetHandle() { if (handle_) WinHttpCloseHandle(handle_); }
    InternetHandle(const InternetHandle&) = delete;
    InternetHandle& operator=(const InternetHandle&) = delete;
    HINTERNET Get() const { return handle_; }
private:
    HINTERNET handle_;
};
struct StoreCloser { void operator()(const CERT_CONTEXT* context) const { CertFreeCertificateContext(context); } };
using Certificate = std::unique_ptr<const CERT_CONTEXT, StoreCloser>;

std::wstring Wide(const std::string& text) {
    if (text.empty() || text.size() > static_cast<size_t>(INT_MAX)) return {};
    const auto count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(),
                                          static_cast<int>(text.size()), nullptr, 0);
    if (count <= 0) return {};
    std::wstring output(static_cast<size_t>(count), L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(),
                            static_cast<int>(text.size()), output.data(), count) != count) return {};
    return output;
}
std::string Utf8(const std::wstring& text) {
    if (text.empty() || text.size() > static_cast<size_t>(INT_MAX)) return {};
    const auto count = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(),
                                          static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    if (count <= 0) return {};
    std::string output(static_cast<size_t>(count), '\0');
    if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(),
                            static_cast<int>(text.size()), output.data(), count, nullptr, nullptr) != count) return {};
    return output;
}
Error ProxyError(const std::string& message);
Error LastError(const char* operation, bool proxy_selected = false) {
    const auto code = GetLastError();
    const bool proxy_error = code == ERROR_WINHTTP_BAD_AUTO_PROXY_SCRIPT ||
        code == ERROR_WINHTTP_UNABLE_TO_DOWNLOAD_SCRIPT ||
        code == ERROR_WINHTTP_AUTO_PROXY_SERVICE_ERROR || code == ERROR_WINHTTP_AUTODETECTION_FAILED ||
        (proxy_selected && (code == ERROR_WINHTTP_CANNOT_CONNECT || code == ERROR_WINHTTP_NAME_NOT_RESOLVED ||
                            code == ERROR_WINHTTP_LOGIN_FAILURE));
    if (proxy_error) return ProxyError(std::string(operation) + " failed (Windows error " + std::to_string(code) + ")");
    auto error = TransportError(std::string(operation) + " failed (Windows error " +
                                std::to_string(code) + ")",
                                code == ERROR_WINHTTP_TIMEOUT ? ErrorCategory::Timeout : ErrorCategory::Connection);
    error.operation = operation;
    if (code == ERROR_WINHTTP_CLIENT_AUTH_CERT_NEEDED || code == ERROR_WINHTTP_SECURE_FAILURE) {
        error.category = ErrorCategory::Authentication;
        error.transport_failure_phase = TransportFailurePhase::Tls;
        error.hint = "Check the client certificate's validity and private-key access, and the server certificate trust.";
    }
    return error;
}
int Milliseconds(std::chrono::seconds duration) {
    const auto seconds = duration.count();
    if (seconds <= 0) return 1;
    if (seconds > INT_MAX / 1000) return INT_MAX;
    return static_cast<int>(seconds * 1000);
}

Error ProxyError(const std::string& message) {
    auto error = TransportError(message, ErrorCategory::Connection);
    error.operation = "Proxy";
    error.transport_failure_phase = TransportFailurePhase::Proxy;
    error.hint = "Check proxy_mode/proxy_url and proxy authentication; no direct fallback was attempted. Restart the CLI or MCP server to re-read proxy settings after correcting them.";
    return error;
}

struct ProxyCompletion {
    std::mutex mutex;
    std::condition_variable ready;
    bool finished = false;
    DWORD error = ERROR_SUCCESS;
};
struct ProxyCallbackContext {
    std::shared_ptr<ProxyCompletion> completion;
    std::wstring url;
    std::wstring pac_url;
    WINHTTP_AUTOPROXY_OPTIONS automatic{};
};
// Context lives until WinHTTP's final HANDLE_CLOSING callback, including cancellation.
void CALLBACK ProxyCallback(HINTERNET, DWORD_PTR context, DWORD status, LPVOID information, DWORD) {
    auto* state = reinterpret_cast<ProxyCallbackContext*>(context);
    if (!state) return;
    if (status == WINHTTP_CALLBACK_STATUS_HANDLE_CLOSING) {
        const std::unique_ptr<ProxyCallbackContext> owner(state);
        return;
    }
    if (status != WINHTTP_CALLBACK_STATUS_GETPROXYFORURL_COMPLETE &&
        status != WINHTTP_CALLBACK_STATUS_REQUEST_ERROR) return;
    const auto completion = state->completion;
    std::lock_guard<std::mutex> lock(completion->mutex);
    completion->error = status == WINHTTP_CALLBACK_STATUS_REQUEST_ERROR
        ? static_cast<const WINHTTP_ASYNC_RESULT*>(information)->dwError : ERROR_SUCCESS;
    completion->finished = true;
    completion->ready.notify_all();
}

Result<std::wstring, Error> ResolvePac(const std::wstring& url, const std::wstring& pac_url,
                                     bool autodetect, std::chrono::seconds timeout) {
    using Outcome = Result<std::wstring, Error>;
    const InternetHandle session(WinHttpOpen(L"erpl-adt PAC", WINHTTP_ACCESS_TYPE_NO_PROXY,
        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, WINHTTP_FLAG_ASYNC));
    if (!session.Get()) return Outcome::Err(LastError("WinHttpOpen PAC"));
    if (WinHttpSetStatusCallback(session.Get(), ProxyCallback,
        WINHTTP_CALLBACK_FLAG_GETPROXYFORURL_COMPLETE | WINHTTP_CALLBACK_FLAG_REQUEST_ERROR |
        WINHTTP_CALLBACK_FLAG_HANDLES, 0) == WINHTTP_INVALID_STATUS_CALLBACK) {
        return Outcome::Err(LastError("WinHttpSetStatusCallback PAC"));
    }
    HINTERNET raw_resolver = nullptr;
    const auto create_error = WinHttpCreateProxyResolver(session.Get(), &raw_resolver);
    if (create_error != ERROR_SUCCESS) return Outcome::Err(ProxyError("Cannot create Windows PAC resolver (Windows error " + std::to_string(create_error) + ")"));
    const InternetHandle resolver(raw_resolver);
    const auto completion = std::make_shared<ProxyCompletion>();
    auto callback_context = std::make_unique<ProxyCallbackContext>();
    callback_context->completion = completion;
    callback_context->url = url;
    callback_context->pac_url = pac_url;
    auto& automatic = callback_context->automatic;
    automatic.dwFlags = pac_url.empty() ? WINHTTP_AUTOPROXY_AUTO_DETECT : WINHTTP_AUTOPROXY_CONFIG_URL;
    automatic.dwAutoDetectFlags = pac_url.empty() && autodetect
        ? WINHTTP_AUTO_DETECT_TYPE_DHCP | WINHTTP_AUTO_DETECT_TYPE_DNS_A : 0;
    automatic.lpszAutoConfigUrl = pac_url.empty() ? nullptr : callback_context->pac_url.c_str();
    automatic.fAutoLogonIfChallenged = FALSE;
    auto context = reinterpret_cast<DWORD_PTR>(callback_context.get());
    if (!WinHttpSetOption(resolver.Get(), WINHTTP_OPTION_CONTEXT_VALUE,
                          &context, sizeof(context))) {
        return Outcome::Err(LastError("WinHttpSetOption PAC context"));
    }
    // WinHTTP may still access all asynchronous inputs after a timed-out caller returns.
    // Its final HANDLE_CLOSING callback owns their lifetime, including cancellation.
    auto* state = callback_context.release();
    const auto start_error = WinHttpGetProxyForUrlEx(resolver.Get(), state->url.c_str(), &state->automatic, context);
    if (start_error != ERROR_IO_PENDING) {
        return Outcome::Err(ProxyError("Windows PAC resolution could not start (Windows error " +
            std::to_string(start_error) + ")"));
    }
    std::unique_lock<std::mutex> lock(completion->mutex);
    if (!completion->ready.wait_for(lock, timeout, [&] { return completion->finished; })) {
        auto error = ProxyError("Windows PAC resolution timed out");
        error.category = ErrorCategory::Timeout;
        return Outcome::Err(std::move(error));
    }
    if (completion->error != ERROR_SUCCESS) {
        return Outcome::Err(ProxyError("Windows PAC resolution failed (Windows error " +
            std::to_string(completion->error) + ")"));
    }
    WINHTTP_PROXY_RESULT result{};
    const auto result_error = WinHttpGetProxyResult(resolver.Get(), &result);
    if (result_error != ERROR_SUCCESS) return Outcome::Err(ProxyError("Cannot read Windows PAC result (Windows error " + std::to_string(result_error) + ")"));
    struct ResultGuard {
        WINHTTP_PROXY_RESULT& result;
        ~ResultGuard() { WinHttpFreeProxyResult(&result); }
    } guard{result};
    if (result.cEntries == 0) return Outcome::Err(ProxyError("Windows PAC returned no route"));
    // Select exactly the first route. Never retry another proxy or DIRECT on failure.
    const auto& entry = result.pEntries[0];
    if (!entry.fProxy) return Outcome::Ok(L"");
    if (entry.ProxyScheme != INTERNET_SCHEME_HTTP || !entry.pwszProxy || entry.ProxyPort == 0) {
        return Outcome::Err(ProxyError("Windows PAC must select an HTTP CONNECT proxy or DIRECT"));
    }
    auto proxy_host = Utf8(entry.pwszProxy);
    if (proxy_host.find(':') != std::string::npos && proxy_host.front() != '[') proxy_host = "[" + proxy_host + "]";
    const auto selected = SelectWindowsHttpsProxy(proxy_host + ":" + std::to_string(entry.ProxyPort));
    if (selected.IsErr()) return Outcome::Err(ProxyError(selected.Error()));
    return Outcome::Ok(Wide(selected.Value()));
}

Result<std::wstring, Error> SelectProxy(const HttpProxyOptions& proxy, const std::string& host,
                                      uint16_t port,
                                      std::chrono::seconds timeout) {
    using Outcome = Result<std::wstring, Error>;
    if (proxy.mode == HttpProxyMode::Direct || ProxyBypasses(proxy, host)) return Outcome::Ok(L"");
    if (proxy.mode == HttpProxyMode::Explicit) {
        if (!proxy.endpoint) return Outcome::Err(ProxyError("Explicit proxy requires an endpoint"));
        return Outcome::Ok(Wide(proxy.endpoint->Url().substr(7)));
    }
    const auto url = Wide(WindowsPacEvaluationUrl(host, port));
    const auto resolve_pac = [&](const std::wstring& pac_url, bool autodetect) -> Outcome {
        // WinHTTP's resolver can silently return DIRECT for loopback before
        // evaluating a PAC script. Only an explicit configured bypass may do so.
        if (WindowsProxyTargetIsLoopback(host)) {
            auto error = ProxyError("Windows native PAC routing cannot enforce a proxy for a loopback or ambiguous target");
            error.hint = "Use an ASCII SAP hostname or canonical non-loopback IP; for intentional direct access configure proxy_bypass or proxy_mode: direct.";
            return Outcome::Err(std::move(error));
        }
        return ResolvePac(url, pac_url, autodetect, timeout);
    };
    if (proxy.mode == HttpProxyMode::Pac) {
        return resolve_pac(Wide(proxy.pac_url.value_or("")), false);
    }
    WINHTTP_CURRENT_USER_IE_PROXY_CONFIG current{};
    if (!WinHttpGetIEProxyConfigForCurrentUser(&current)) {
        return Outcome::Err(ProxyError("Cannot read current-user Windows proxy settings"));
    }
    struct ConfigGuard {
        WINHTTP_CURRENT_USER_IE_PROXY_CONFIG& current;
        ~ConfigGuard() {
            GlobalFree(current.lpszAutoConfigUrl);
            GlobalFree(current.lpszProxy);
            GlobalFree(current.lpszProxyBypass);
        }
    } guard{current};
    const auto source = SelectWindowsProxySource(
        current.lpszAutoConfigUrl && *current.lpszAutoConfigUrl,
        current.lpszProxy && *current.lpszProxy, current.fAutoDetect != FALSE);
    if (source == WindowsProxySource::Pac) return resolve_pac(current.lpszAutoConfigUrl, false);
    if (source == WindowsProxySource::AutoDetect) return resolve_pac(L"", true);
    if (source == WindowsProxySource::Direct) return Outcome::Ok(L"");
    if (current.lpszProxyBypass && WindowsSystemProxyBypasses(host, Utf8(current.lpszProxyBypass))) return Outcome::Ok(L"");
    const auto selected = SelectWindowsHttpsProxy(Utf8(current.lpszProxy));
    if (selected.IsErr()) return Outcome::Err(ProxyError(selected.Error()));
    return Outcome::Ok(Wide(selected.Value()));
}

class WindowsCertificateTransport final : public IHttpTransport {
public:
    WindowsCertificateTransport(const std::wstring& host, uint16_t port,
                                Certificate certificate, const AdtSessionOptions& options)
        : session_(WinHttpOpen(L"erpl-adt", WINHTTP_ACCESS_TYPE_NO_PROXY,
                               WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0)),
          connection_(session_.Get() ? WinHttpConnect(session_.Get(), host.c_str(), port, 0) : nullptr),
          certificate_(std::move(certificate)), options_(options), host_(Utf8(host)), port_(port) {}

    bool IsValid() const { return session_.Get() && connection_.Get(); }

    std::string CertificateIdentity() const override {
        auto identity = options_.windows_certificate_thumbprint.value_or("");
        std::transform(identity.begin(), identity.end(), identity.begin(),
                       [](unsigned char value) { return static_cast<char>(std::toupper(value)); });
        return identity;
    }


    Result<TransportResponse, Error> Send(const TransportRequest& request) override {
        using Outcome = Result<TransportResponse, Error>;
        if (request.require_tls_channel_binding || request.expected_tls_server_end_point) {
            return Outcome::Err(TransportError("Native Windows TLS channel binding is not implemented yet; no request was sent"));
        }
        if (request.path.empty() || request.path.front() != '/' || request.path.rfind("//", 0) == 0 ||
            request.path.find_first_of("\r\n") != std::string::npos) {
            return Outcome::Err(TransportError("Windows HTTPS transport requires an origin-relative request path"));
        }
        const auto method = Wide(request.method);
        const auto path = Wide(request.path);
        if (method.empty() || path.empty()) return Outcome::Err(TransportError("Invalid UTF-8 method or request path"));
        const InternetHandle handle(WinHttpOpenRequest(connection_.Get(), method.c_str(), path.c_str(),
            nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE));
        if (!handle.Get()) return Outcome::Err(LastError("WinHttpOpenRequest"));
        // Keep one routing decision for the transport lifetime, including stateful ADT
        // sessions. PAC evaluates the origin only; ADT paths and query data never enter it.
        if (!proxy_route_) {
            proxy_route_ = SelectProxy(options_.proxy, host_, port_, options_.connect_timeout);
        }
        if (proxy_route_->IsErr()) return Outcome::Err(proxy_route_->Error());
        auto proxy_name = proxy_route_->Value();
        LogInfo("proxy", "WinHTTP configured mode=" + std::to_string(static_cast<int>(options_.proxy.mode)) +
            "; selected route=" + (proxy_name.empty() ? std::string("DIRECT") : Utf8(proxy_name)));
        if (!proxy_name.empty() && options_.disable_tls_verify) {
            return Outcome::Err(ProxyError("Active HTTP proxy routing requires TLS verification; configure the Windows trust store instead of --insecure"));
        }
        DWORD disabled = WINHTTP_DISABLE_COOKIES | WINHTTP_DISABLE_REDIRECTS;
        // WinHTTP suppresses even explicitly supplied Basic proxy credentials when
        // authentication is disabled. Enable only for that deliberately configured
        // proxy; HIGH autologon policy still forbids ambient Windows credentials.
        if (options_.proxy.mode != HttpProxyMode::Explicit || proxy_name.empty() || !options_.proxy.username || !options_.proxy.password_env) {
            disabled |= WINHTTP_DISABLE_AUTHENTICATION;
        }
        if (!WinHttpSetOption(handle.Get(), WINHTTP_OPTION_DISABLE_FEATURE, &disabled, sizeof(disabled)) ||
            !WinHttpSetTimeouts(handle.Get(), Milliseconds(options_.connect_timeout),
                Milliseconds(options_.connect_timeout),
                Milliseconds(request.read_timeout.value_or(options_.read_timeout)),
                Milliseconds(request.read_timeout.value_or(options_.read_timeout))) ||
            !WinHttpSetOption(handle.Get(), WINHTTP_OPTION_CLIENT_CERT_CONTEXT,
                const_cast<CERT_CONTEXT*>(certificate_.get()), sizeof(CERT_CONTEXT))) {
            return Outcome::Err(LastError("WinHttpSetOption"));
        }
        WINHTTP_PROXY_INFO proxy_info{};
        proxy_info.dwAccessType = proxy_name.empty() ? WINHTTP_ACCESS_TYPE_NO_PROXY : WINHTTP_ACCESS_TYPE_NAMED_PROXY;
        proxy_info.lpszProxy = proxy_name.empty() ? WINHTTP_NO_PROXY_NAME : proxy_name.data();
        // Native WinHTTP can silently bypass loopback despite a named proxy.
        // Refuse that route before sending; explicit bypass and DIRECT remain valid.
        if (!proxy_name.empty() && WindowsProxyTargetIsLoopback(host_)) {
            auto error = ProxyError("Windows native proxy routing cannot enforce a proxy for a loopback or ambiguous target");
            error.hint = "Use an ASCII SAP hostname or canonical non-loopback IP; for intentional direct access configure proxy_bypass or proxy_mode: direct.";
            return Outcome::Err(std::move(error));
        }
        proxy_info.lpszProxyBypass = WINHTTP_NO_PROXY_BYPASS;
        if (!WinHttpSetOption(handle.Get(), WINHTTP_OPTION_PROXY, &proxy_info, sizeof(proxy_info))) {
            return Outcome::Err(LastError("WinHttpSetOption proxy"));
        }
        WINHTTP_PROXY_INFO observed_proxy{};
        DWORD observed_size = sizeof(observed_proxy);
        if (WinHttpQueryOption(handle.Get(), WINHTTP_OPTION_PROXY, &observed_proxy, &observed_size)) {
            LogInfo("proxy", "WinHTTP request access=" + std::to_string(observed_proxy.dwAccessType) +
                "; proxy=" + (observed_proxy.lpszProxy ? Utf8(observed_proxy.lpszProxy) : "none") +
                "; bypass=" + (observed_proxy.lpszProxyBypass ? Utf8(observed_proxy.lpszProxyBypass) : "none"));
            GlobalFree(observed_proxy.lpszProxy);
            GlobalFree(observed_proxy.lpszProxyBypass);
        } else {
            LogInfo("proxy", "WinHTTP proxy readback failed (Windows error " + std::to_string(GetLastError()) + ")");
        }
        DWORD autologon = WINHTTP_AUTOLOGON_SECURITY_LEVEL_HIGH;
        if (!WinHttpSetOption(handle.Get(), WINHTTP_OPTION_AUTOLOGON_POLICY, &autologon, sizeof(autologon))) {
            return Outcome::Err(LastError("WinHttpSetOption autologon"));
        }
        if (options_.proxy.mode == HttpProxyMode::Explicit && !proxy_name.empty() && options_.proxy.username && options_.proxy.password_env) {
            const auto* secret = std::getenv(options_.proxy.password_env->c_str());
            if (!secret || !*secret) return Outcome::Err(ProxyError("Proxy password environment variable is missing or empty"));
            const auto username = Wide(*options_.proxy.username);
            const auto password = Wide(secret);
            if (username.empty() || password.empty()) return Outcome::Err(ProxyError("Proxy credentials must contain valid UTF-8"));
            if (!WinHttpSetCredentials(handle.Get(), WINHTTP_AUTH_TARGET_PROXY, WINHTTP_AUTH_SCHEME_BASIC,
                                       username.c_str(), password.c_str(), nullptr)) {
                return Outcome::Err(LastError("WinHttpSetCredentials proxy"));
            }
        }
        if (options_.disable_tls_verify) {
            DWORD insecure = SECURITY_FLAG_IGNORE_UNKNOWN_CA | SECURITY_FLAG_IGNORE_CERT_DATE_INVALID |
                             SECURITY_FLAG_IGNORE_CERT_CN_INVALID | SECURITY_FLAG_IGNORE_CERT_WRONG_USAGE;
            if (!WinHttpSetOption(handle.Get(), WINHTTP_OPTION_SECURITY_FLAGS, &insecure, sizeof(insecure))) {
                return Outcome::Err(LastError("WinHttpSetOption"));
            }
        }
        std::string headers;
        const auto has_accept = std::any_of(request.headers.begin(), request.headers.end(),
            [](const auto& header) { return adt_utils::IEquals(header.first, "Accept"); });
        // Match cpp-httplib's default. SAP ADT discovery rejects requests
        // without Accept, while explicit vendor media types must be preserved.
        if (!has_accept) headers = "Accept: */*\r\n";
        for (const auto& [name, value] : request.headers) {
            if (name.find_first_of("\r\n:") != std::string::npos || value.find_first_of("\r\n") != std::string::npos) {
                return Outcome::Err(TransportError("Invalid HTTP header"));
            }
            headers += name + ": " + value + "\r\n";
        }
        const auto wide_headers = Wide(headers);
        if ((!headers.empty() && wide_headers.empty()) ||
            wide_headers.size() > std::numeric_limits<DWORD>::max() ||
            request.body.size() > std::numeric_limits<DWORD>::max()) {
            return Outcome::Err(TransportError("HTTP request is too large or contains invalid UTF-8 headers"));
        }
        // A writable copy satisfies WinHTTP's legacy input signature without exposing key material.
        auto body = request.body;
        const auto body_size = static_cast<DWORD>(body.size());
        if (!WinHttpSendRequest(handle.Get(), wide_headers.c_str(), static_cast<DWORD>(wide_headers.size()),
                                body.empty() ? WINHTTP_NO_REQUEST_DATA : body.data(), body_size, body_size, 0) ||
            !WinHttpReceiveResponse(handle.Get(), nullptr)) return Outcome::Err(LastError("WinHttpSendRequest", !proxy_name.empty()));
        TransportResponse response;
        DWORD status = 0;
        DWORD length = sizeof(status);
        if (!WinHttpQueryHeaders(handle.Get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                WINHTTP_HEADER_NAME_BY_INDEX, &status, &length, WINHTTP_NO_HEADER_INDEX)) {
            return Outcome::Err(LastError("WinHttpQueryHeaders"));
        }
        BOOL proxy_connect_response = FALSE;
        DWORD proxy_response_size = sizeof(proxy_connect_response);
        if (!proxy_name.empty() && !WinHttpQueryOption(handle.Get(), WINHTTP_OPTION_IS_PROXY_CONNECT_RESPONSE,
                &proxy_connect_response, &proxy_response_size)) {
            return Outcome::Err(ProxyError("Cannot distinguish the HTTP proxy CONNECT response from the SAP response (Windows error " +
                std::to_string(GetLastError()) + ")"));
        }
        if (proxy_connect_response && status == 407) {
            auto error = ProxyError("HTTP proxy authentication required (407); SAP authentication was not reached");
            error.http_status = 407;
            error.hint = "Configure proxy username and password_env for Basic authentication; integrated proxy authentication is unsupported.";
            return Outcome::Err(std::move(error));
        }
        if (proxy_connect_response) {
            auto error = ProxyError("HTTP proxy rejected CONNECT (HTTP " + std::to_string(status) + "); SAP was not reached");
            error.http_status = static_cast<int>(status);
            return Outcome::Err(std::move(error));
        }
        response.status = static_cast<int>(status);
        length = 0;
        if (!WinHttpQueryHeaders(handle.Get(), WINHTTP_QUERY_RAW_HEADERS_CRLF, WINHTTP_HEADER_NAME_BY_INDEX,
                                 nullptr, &length, WINHTTP_NO_HEADER_INDEX) && GetLastError() != ERROR_INSUFFICIENT_BUFFER) {
            return Outcome::Err(LastError("WinHttpQueryHeaders"));
        }
        std::wstring raw_headers(length / sizeof(wchar_t), L'\0');
        if (!WinHttpQueryHeaders(handle.Get(), WINHTTP_QUERY_RAW_HEADERS_CRLF, WINHTTP_HEADER_NAME_BY_INDEX,
                                raw_headers.data(), &length, WINHTTP_NO_HEADER_INDEX)) {
            return Outcome::Err(LastError("WinHttpQueryHeaders"));
        }
        raw_headers.resize(length / sizeof(wchar_t));
        const auto decoded = Utf8(raw_headers);
        auto offset = decoded.find("\r\n"); // Skip the status line.
        while (offset != std::string::npos) {
            offset += 2;
            const auto end = decoded.find("\r\n", offset);
            if (end == std::string::npos || end == offset) break;
            const auto colon = decoded.find(':', offset);
            if (colon != std::string::npos && colon < end) {
                auto value_start = colon + 1;
                while (value_start < end && (decoded[value_start] == ' ' || decoded[value_start] == '\t')) ++value_start;
                response.headers.emplace_back(decoded.substr(offset, colon - offset), decoded.substr(value_start, end - value_start));
            }
            offset = end;
        }
        std::array<char, 16384> buffer{};
        for (;;) {
            DWORD count = 0;
            if (!WinHttpReadData(handle.Get(), buffer.data(), static_cast<DWORD>(buffer.size()), &count)) {
                return Outcome::Err(LastError("WinHttpReadData"));
            }
            if (count == 0) break;
            response.body.append(buffer.data(), count);
        }
        return Outcome::Ok(std::move(response));
    }
private:
    InternetHandle session_;
    InternetHandle connection_;
    Certificate certificate_;
    AdtSessionOptions options_;
    std::string host_;
    uint16_t port_;
    std::optional<Result<std::wstring, Error>> proxy_route_;
};
#endif
} // namespace

Result<std::unique_ptr<IHttpTransport>, Error> CreateWindowsCertificateTransport(
    const std::string& host, uint16_t port, const AdtSessionOptions& options) {
    using Outcome = Result<std::unique_ptr<IHttpTransport>, Error>;
#ifdef _WIN32
    const auto proxy_valid = ValidateHttpProxyOptions(options.proxy);
    if (proxy_valid.IsErr()) return Outcome::Err(ProxyError(proxy_valid.Error()));
    std::array<unsigned char, 20> hash{};
    const auto& thumbprint = options.windows_certificate_thumbprint;
    if (!thumbprint || thumbprint->size() != hash.size() * 2) {
        return Outcome::Err(TransportError("Windows certificate thumbprint must contain exactly 40 hexadecimal characters"));
    }
    const auto nibble = [](char value) -> int {
        if (value >= '0' && value <= '9') return value - '0';
        if (value >= 'a' && value <= 'f') return value - 'a' + 10;
        if (value >= 'A' && value <= 'F') return value - 'A' + 10;
        return -1;
    };
    for (size_t index = 0; index < hash.size(); ++index) {
        const auto upper = nibble((*thumbprint)[index * 2]);
        const auto lower = nibble((*thumbprint)[index * 2 + 1]);
        if (upper < 0 || lower < 0) return Outcome::Err(TransportError("Windows certificate thumbprint must be hexadecimal"));
        hash[index] = static_cast<unsigned char>((upper << 4) | lower);
    }
    const auto store = CertOpenStore(CERT_STORE_PROV_SYSTEM_W, 0, 0,
        CERT_SYSTEM_STORE_CURRENT_USER | CERT_STORE_OPEN_EXISTING_FLAG | CERT_STORE_READONLY_FLAG, L"MY");
    if (!store) return Outcome::Err(LastError("CertOpenStore"));
    CRYPT_HASH_BLOB hash_blob{};
    hash_blob.cbData = static_cast<DWORD>(hash.size());
    hash_blob.pbData = hash.data();
    Certificate certificate(CertFindCertificateInStore(store, X509_ASN_ENCODING | PKCS_7_ASN_ENCODING,
        0, CERT_FIND_HASH, &hash_blob, nullptr));
    CertCloseStore(store, 0);
    if (!certificate) return Outcome::Err(TransportError("Client certificate was not found in Windows CurrentUser\\MY"));
    if (CertVerifyTimeValidity(nullptr, certificate->pCertInfo) != 0) {
        return Outcome::Err(TransportError("Windows client certificate is expired or not yet valid"));
    }
    if (options.ca_certificate_path) {
        return Outcome::Err(TransportError("Windows certificate authentication uses Windows trust stores; PEM CA overrides are not supported"));
    }
    const auto wide_host = Wide(host);
    if (wide_host.empty()) return Outcome::Err(TransportError("Invalid UTF-8 hostname"));
    auto transport = std::make_unique<WindowsCertificateTransport>(wide_host, port, std::move(certificate), options);
    if (!transport->IsValid()) return Outcome::Err(LastError("WinHttpConnect"));
    return Outcome::Ok(std::move(transport));
#else
    static_cast<void>(host);
    static_cast<void>(port);
    static_cast<void>(options);
    return Outcome::Err(TransportError("Windows certificate-store authentication is only available on Windows"));
#endif
}
} // namespace erpl_adt::detail
