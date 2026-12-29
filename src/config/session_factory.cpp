#include <erpl_adt/config/proxy_config.hpp>
#include <erpl_adt/config/profile_credential.hpp>
#include <erpl_adt/config/profile_credential_store.hpp>
#include <erpl_adt/config/session_factory.hpp>
#include <erpl_adt/config/config_loader.hpp>
#include <erpl_adt/config/profile_resolver.hpp>
#include <erpl_adt/core/connection_env.hpp>
#include <erpl_adt/adt/rfc_tunnel_session.hpp>

#include <charconv>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <filesystem>
#include <limits>
#include <set>
#include <vector>
#include <nlohmann/json.hpp>
#include <yaml-cpp/yaml.h>

namespace erpl_adt {
namespace {
// Messages of credential failures that can change while a process runs. They
// are matched by ClassifyCredentialGap below, so they are defined once here.
const std::string kCredentialVariableNotSet = "Password environment variable is not set: ";
const std::string kCredentialStoreLocked = "Native credential locked; unlock the OS credential store.";
const std::string kCredentialStoreUnavailable =
    "Native credential storage is unavailable; check the OS credential store or supply explicit credentials.";

Error Invalid(const std::string& message) {
    Error error;
    error.category = ErrorCategory::Validation;
    error.message = message;
    return error;
}
std::optional<std::string> EnvironmentSettingName(const std::string& setting) {
    for (const auto& name : ConnectionEnvNames(setting)) {
        const auto* value = std::getenv(name.c_str());
        if (value && *value) return name;
    }
    return std::nullopt;
}
Result<int, Error> Integer(const std::string& value, int maximum, const std::string& name) {
    int parsed = 0;
    const auto result = std::from_chars(value.data(), value.data() + value.size(), parsed);
    if (result.ec != std::errc{} || result.ptr != value.data() + value.size() || parsed <= 0 || parsed > maximum) {
        return Result<int, Error>::Err(Invalid("Invalid " + name + ": " + value));
    }
    return Result<int, Error>::Ok(parsed);
}
// Resolve the identity from SAP over the authenticated transport. This wrapper
// keeps callers from confusing a configured name with a certificate mapping.
class IdentifiedSession final : public IAdtSession {
public:
    [[nodiscard]] BwDiscoveryCache* DiscoveryCache() override { return &discovery_cache_; }
    IdentifiedSession(std::unique_ptr<IAdtSession> session, std::string client, std::string expected_user, AuthenticationMode mode)
        : session_(std::move(session)), client_(std::move(client)), expected_user_(std::move(expected_user)), mode_(mode) {}
    Result<void, Error> Identify() const {
        RecoverPending();
        if (identity_error_) return Result<void, Error>::Err(*identity_error_);
        if (identified_) return Result<void, Error>::Ok();
        user_.clear();
        auto response = session_->Get("/sap/bc/adt/core/http/systeminformation", {{"Accept", "application/vnd.sap.adt.core.http.systeminformation.v1+json"}});
        if (response.IsErr()) return Fail(response.Error());
        if (response.Value().status_code != 200) {
            return Fail(Error::FromHttpStatus("ResolveSsoIdentity", "/sap/bc/adt/core/http/systeminformation",
                                             response.Value().status_code, response.Value().body));
        }
        try {
            const auto info = nlohmann::json::parse(response.Value().body);
            const auto user = info.at("userName").get<std::string>();
            const auto client = info.at("client").get<std::string>();
            if (user.empty() || client != client_) return RejectIdentity("SSO identity is empty or SAP authenticated a different client");
            auto upper = [](std::string value) {
                for (auto& c : value) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
                return value;
            };
            if (!expected_user_.empty() && upper(user) != upper(expected_user_)) {
                return RejectIdentity("SSO authenticated a different SAP user than the configured expected user");
            }
            if (bound_user_ && upper(user) != upper(*bound_user_)) {
                return RejectIdentity("SSO authenticated identity changed from the first verified user; create a new session");
            }
            if (!bound_user_) bound_user_ = user;
            user_ = user;
            identified_ = true;
        } catch (const nlohmann::json::exception&) {
            return Fail(Invalid("Cannot determine SSO identity: SAP systeminformation must return userName and client"));
        }
        return Result<void, Error>::Ok();
    }
    std::string LogonUserName() const override {
        const auto identified = Identify();
        return identified.IsOk() ? user_ : std::string{};
    }
    Result<HttpResponse, Error> Get(std::string_view path, const HttpHeaders& headers) override {
        const auto identified = Identify();
        if (identified.IsErr()) return Result<HttpResponse, Error>::Err(identified.Error());
        auto response = session_->Get(path, headers);
        if (path.substr(0, path.find('?')) == "/sap/public/bc/icf/logoff") identified_ = false;
        return response;
    }
    Result<HttpResponse, Error> Post(std::string_view path, std::string_view body,
        std::string_view content_type, const HttpHeaders& headers) override {
        const auto identified = Identify();
        if (identified.IsErr()) return Result<HttpResponse, Error>::Err(identified.Error());
        return session_->Post(path, body, content_type, headers);
    }
    Result<HttpResponse, Error> Put(std::string_view path, std::string_view body,
        std::string_view content_type, const HttpHeaders& headers) override {
        const auto identified = Identify();
        if (identified.IsErr()) return Result<HttpResponse, Error>::Err(identified.Error());
        return session_->Put(path, body, content_type, headers);
    }
    Result<HttpResponse, Error> Delete(std::string_view path, const HttpHeaders& headers) override {
        const auto identified = Identify();
        if (identified.IsErr()) return Result<HttpResponse, Error>::Err(identified.Error());
        return session_->Delete(path, headers);
    }
    void SetStateful(bool value) override {
        // Recovery may clear stateful mode; finish it before applying the new
        // workflow's requested state. Identity failures still block its verbs.
        if (value) RecoverPending();
        const bool leaving = !value && session_->IsStateful();
        session_->SetStateful(value);
        // Leaving stateful mode can log off the server-side security session.
        // Its next logon may map the certificate to a different SAP identity.
        if (leaving) identified_ = false;
    }
    bool IsStateful() const override { return session_->IsStateful(); }
    void SetReadTimeout(std::optional<std::chrono::seconds> timeout) override {
        session_->SetReadTimeout(timeout);
    }
    Result<std::string, Error> FetchCsrfToken() override {
        const auto identified = Identify();
        if (identified.IsErr()) return Result<std::string, Error>::Err(identified.Error());
        return session_->FetchCsrfToken();
    }
    Result<PollResult, Error> PollUntilComplete(std::string_view path, std::chrono::seconds timeout) override {
        const auto identified = Identify();
        if (identified.IsErr()) return Result<PollResult, Error>::Err(identified.Error());
        return session_->PollUntilComplete(path, timeout);
    }
    Result<void, Error> SaveSession(const std::string& path) const override { return session_->SaveSession(path); }
    Result<void, Error> LoadSession(const std::string& path) override {
        auto loaded = session_->LoadSession(path);
        if (loaded.IsErr()) return loaded;
        identified_ = false;
        identity_error_.reset();
        return Result<void, Error>::Ok();
    }
    bool RecoverForNextOperation() override {
        // Defer even recovery I/O until a SAP operation actually needs it.
        // Healthy sessions retain their cached identity across tool calls.
        recovery_pending_ = true;
        return false;
    }
private:
    BwDiscoveryCache discovery_cache_;
    void RecoverPending() const {
        if (recovery_pending_) {
            const bool invalidated = session_->RecoverForNextOperation();
            if (invalidated || identity_error_) {
                identified_ = false;
                identity_error_.reset();
            }
            recovery_pending_ = false;
        }
    }
    static Error AuthenticationError(const std::string& message) {
        auto error = Invalid(message);
        error.category = ErrorCategory::Authentication;
        return error;
    }
    Result<void, Error> RejectIdentity(const std::string& message) const {
        auto error = AuthenticationError(message);
        // Identity checks precede application operations. End a rejected logon
        // immediately, but never discard an active stateful context or infer
        // that its locks were released. Failed logoff retains the inner state
        // for its normal conservative recovery path.
        if (!session_->IsStateful()) {
            auto cleanup = session_->Get("/sap/public/bc/icf/logoff", {});
            if (cleanup.IsErr() || cleanup.Value().status_code < 200 || cleanup.Value().status_code >= 300) {
                error.hint = "The rejected SAP logon could not be closed; verify session cleanup before retrying.";
            }
        }
        return Fail(std::move(error));
    }
    Result<void, Error> Fail(Error error) const {
        error.operation = "ResolveSsoIdentity";
        if (error.category == ErrorCategory::Authentication && mode_ == AuthenticationMode::X509) {
            if (error.http_status == 401) {
                error.message = "X.509 authentication failed: SAP rejected the client certificate or its user mapping";
            }
            const auto cleanup_hint = error.hint.value_or("");
            error.hint = (cleanup_hint.empty() ? std::string{} : cleanup_hint + " ") +
                         "Verify the client certificate mapping (CERTRULE/USREXTID), ICM certificate acceptance, "
                         "the SAP client and the configured expected user.";
        }
        identity_error_ = std::move(error);
        return Result<void, Error>::Err(*identity_error_);
    }
    std::unique_ptr<IAdtSession> session_;
    std::string client_;
    std::string expected_user_;
    AuthenticationMode mode_;
    mutable std::string user_;
    mutable std::optional<std::string> bound_user_;
    mutable bool identified_ = false;
    mutable bool recovery_pending_ = false;
    mutable std::optional<Error> identity_error_;
};
}

Result<SessionConfiguration, Error> ResolveSessionConfiguration(
    const std::map<std::string, std::string>& flags, const std::string& credentials_path,
    std::chrono::seconds default_read_timeout, CredentialResolution credentials) {
    const auto password_reference = flags.find("password-env");
    if (password_reference != flags.end() && password_reference->second.empty())
        return Result<SessionConfiguration, Error>::Err(Invalid("--password-env requires a non-empty environment variable name."));
    nlohmann::json saved = nlohmann::json::object();
    const auto config_file = flags.find("config");
    const bool explicit_config = config_file != flags.end();
    const auto profile_flag = flags.find("profile");
    auto profile = ResolveStoredProfile(profile_flag == flags.end() ? std::nullopt :
        std::optional<std::string>(profile_flag->second), explicit_config,
        [](const char* name) -> std::optional<std::string> {
            const auto* value = std::getenv(name);
            return value ? std::optional<std::string>(value) : std::nullopt;
        });
    if (profile.IsErr()) return Result<SessionConfiguration, Error>::Err(Invalid(profile.Error()));
    bool named_profile = profile.Value().has_value();
    if (named_profile) {
        saved = profile.Value()->record["connection"];
        saved["use_https"] = saved["https"];
        saved.erase("https");
    }
    std::ifstream file;
    if (!explicit_config && !named_profile) {
        file.open(credentials_path);
        if (!file.is_open()) {
            std::error_code error;
            const auto state = std::filesystem::symlink_status(credentials_path, error);
            if ((error && error != std::errc::no_such_file_or_directory) ||
                state.type() != std::filesystem::file_type::not_found)
                return Result<SessionConfiguration, Error>::Err(Invalid(
                    "Cannot read saved connection profile; refusing to fall back to defaults: " + credentials_path));
        }
    }
    if (file.is_open()) {
        bool duplicate_key = false;
        std::vector<std::set<std::string>> keys;
        const auto check_keys = [&](int, nlohmann::json::parse_event_t event, nlohmann::json& value) {
            using Event = nlohmann::json::parse_event_t;
            if (event == Event::object_start) keys.emplace_back();
            else if (event == Event::object_end) keys.pop_back();
            else if (event == Event::key && !keys.back().insert(value.get<std::string>()).second)
                duplicate_key = true;
            return true;
        };
        saved = nlohmann::json::parse(file, check_keys, false);
        if (saved.is_discarded() || duplicate_key) {
            return Result<SessionConfiguration, Error>::Err(Invalid("Cannot read saved connection profile: " + credentials_path));
        }
    }
    if (!named_profile && !explicit_config && saved.is_object() &&
        (saved.contains("profile_reference") || saved.contains("schema_version"))) {
        auto referenced = ResolveLegacyProfileReference(saved,
            [](const char* name) -> std::optional<std::string> {
                const auto* value = std::getenv(name);
                return value ? std::optional<std::string>(value) : std::nullopt;
            });
        if (referenced.IsErr()) return Result<SessionConfiguration, Error>::Err(Invalid(referenced.Error()));
        profile = Result<std::optional<SelectedProfile>, std::string>::Ok(std::move(referenced).Value());
        named_profile = true;
        saved = profile.Value()->record["connection"];
        saved["use_https"] = saved["https"];
        saved.erase("https");
    }
    if (!saved.is_object()) return Result<SessionConfiguration, Error>::Err(Invalid("Saved connection profile must be an object"));
    if (explicit_config) {
        try {
            const auto yaml = YAML::LoadFile(config_file->second);
            const auto connection = yaml["connection"];
            if (connection && !connection.IsMap()) {
                return Result<SessionConfiguration, Error>::Err(Invalid("YAML connection must be a mapping"));
            }
            if (connection) {
                for (const auto& item : connection) {
                    auto name = item.first.as<std::string>();
                    if (name == "https") name = "use_https";
                    if (name == "use_https" || name == "insecure") {
                        saved[name] = item.second.as<bool>();
                    } else {
                        saved[name] = item.second.as<std::string>();
                    }
                }
            }
            if (yaml["timeout"]) saved["timeout"] = yaml["timeout"].as<std::string>();
        } catch (const YAML::Exception& error) {
            return Result<SessionConfiguration, Error>::Err(Invalid("Invalid connection configuration: " + std::string(error.what())));
        }
    }
    SessionConfiguration result;
    if (named_profile) result.selected_profile = profile.Value()->selection;
    const auto saved_source = named_profile ? "profile:" + profile.Value()->selection.name.Value()
                                           : std::string(explicit_config ? "config" : "legacy");
    auto resolve = [&](const std::string& flag, const std::string& environment,
                       const std::string& key, const std::string& fallback = "") -> std::string {
        const auto found = flags.find(flag);
        if (found != flags.end()) {
            result.sources[key] = "flag:" + flag;
            return found->second;
        }
        if (!environment.empty()) {
            if (const auto name = EnvironmentSettingName(environment)) {
                result.sources[key] = "environment:" + *name;
                return std::getenv(name->c_str());
            }
        }
        const auto found_saved = saved.find(key);
        result.sources[key] = "default";
        if (found_saved == saved.end() || found_saved->is_null()) return fallback;
        result.sources[key] = saved_source;
        if (found_saved->is_string()) return found_saved->get<std::string>();
        if (found_saved->is_number_integer() || found_saved->is_boolean()) return found_saved->dump();
        result.sources[key] = "default";
        return fallback;
    };
    auto& connection = result.connection;
    // A proxy override is an atomic route: no lower-precedence credentials or
    // bypass rules follow a newly selected destination.
    nlohmann::ordered_json proxy_fields = nlohmann::ordered_json::object();
    const std::vector<std::pair<std::string, std::string>> proxy_keys = {
        {"proxy-mode", "PROXY_MODE"}, {"proxy-url", "PROXY_URL"},
        {"proxy-bypass", "PROXY_BYPASS"}, {"proxy-pac-url", "PROXY_PAC_URL"},
        {"proxy-user", "PROXY_USER"}, {"proxy-password-env", "PROXY_PASSWORD_ENV"}};
    int proxy_priority = 0;
    for (const auto& entry : proxy_keys) {
        if (flags.count(entry.first)) proxy_priority = 3;
        else if (EnvironmentSettingName(entry.second)) proxy_priority = std::max(proxy_priority, 2);
    }
    for (const auto& entry : proxy_keys) {
        auto name = entry.first;
        std::replace(name.begin(), name.end(), '-', '_');
        const auto found = flags.find(entry.first);
        const auto environment = EnvironmentSettingName(entry.second);
        result.sources[name] = "default";
        if (proxy_priority == 3 && found != flags.end()) {
            if (found->second.empty() || found->second == "true")
                return Result<SessionConfiguration, Error>::Err(Invalid("Supply --" + entry.first + " with a value."));
            proxy_fields[name] = found->second;
            result.sources[name] = "flag:" + entry.first;
        } else if (proxy_priority == 2 && environment) {
            proxy_fields[name] = std::getenv(environment->c_str());
            result.sources[name] = "environment:" + *environment;
        } else if (proxy_priority == 0 && saved.contains(name)) {
            proxy_fields[name] = saved[name];
            result.sources[name] = saved_source;
        }
    }
    auto parsed_proxy = ParseProxyConfiguration(proxy_fields);
    if (parsed_proxy.IsErr()) {
        const auto explanation = proxy_priority > 0
            ? " Supply the complete proxy configuration at the same precedence: proxy_mode, "
              "its proxy_url or proxy_pac_url when required, and any bypass or credential references. "
              "Proxy flags and dedicated proxy environment variables replace the whole lower-precedence proxy configuration."
            : "";
        return Result<SessionConfiguration, Error>::Err(Invalid(parsed_proxy.Error() + explanation));
    }
    connection.proxy = std::move(parsed_proxy).Value();
    const auto mode = ParseAuthenticationMode(resolve("auth", "AUTH", "auth", "basic"));
    if (mode.IsErr()) return Result<SessionConfiguration, Error>::Err(mode.Error());
    connection.auth = mode.Value();
    // An explicit auth change keeps the destination, not credentials of the old
    // implicit profile. Flags, environment and explicitly selected YAML remain
    // deliberate inputs and are still validated for conflicting settings.
    if (!explicit_config) {
        const auto previous = saved.find("auth");
        const auto previous_mode = previous != saved.end() && previous->is_string()
            ? previous->get<std::string>() : "basic";
        if (previous_mode != AuthenticationModeName(mode.Value())) {
            for (const auto* key : {"user", "password", "password_env", "client_certificate",
                    "client_key", "client_certificate_thumbprint", "snc_library",
                    "snc_partner", "snc_name", "snc_qop", "sysnr", "kerberos_principal", "negotiate_server_auth"}) saved.erase(key);
            if (mode.Value() == AuthenticationMode::Snc) {
                for (const auto* key : {"use_https", "insecure", "ca_certificate"}) saved.erase(key);
            }
        }
        // A project-local profile is not authorization to execute a native
        // library. Only an explicit flag, environment or selected config is.
        if (!named_profile || profile.Value()->selection.source == ProfileSelectionSource::LegacyReference)
            saved.erase("snc_library");
    }
    if (mode.Value() == AuthenticationMode::Negotiate && flags.count("session-file")) {
        return Result<SessionConfiguration, Error>::Err(Invalid("HTTP Negotiate cannot export a process-bound security context with --session-file; keep operations in one MCP process"));
    }
    if (mode.Value() == AuthenticationMode::Snc && flags.count("session-file")) {
        return Result<SessionConfiguration, Error>::Err(Invalid("RFC/SNC does not support --session-file; keep lock/write/unlock in one MCP process"));
    }
    // An explicit X.509 selector replaces only the implicit profile's other
    // credential family. Explicit flags, environment and selected YAML still
    // participate in validation, so conflicting deliberate inputs fail closed.
    if (!explicit_config && mode.Value() == AuthenticationMode::X509) {
        const auto selected = [&](const std::string& flag, const std::string& environment) {
            const auto found = flags.find(flag);
            return found != flags.end() ? !found->second.empty()
                                        : ConnectionEnvValue(environment).has_value();
        };
        if (selected("client-certificate-thumbprint", "CLIENT_CERTIFICATE_THUMBPRINT")) {
            saved.erase("client_certificate");
            saved.erase("client_key");
        }
        if (selected("client-certificate", "CLIENT_CERTIFICATE") || selected("client-key", "CLIENT_KEY")) {
            saved.erase("client_certificate_thumbprint");
        }
        // Native certificates use OS trust, not a previous profile's PEM CA.
        if (!resolve("client-certificate-thumbprint", "CLIENT_CERTIFICATE_THUMBPRINT",
                     "client_certificate_thumbprint").empty()) {
            saved.erase("ca_certificate");
        }
    }
    const bool basic = mode.Value() == AuthenticationMode::Basic;
    connection.host = resolve("host", "HOST", "host", "localhost");
    const auto port = Integer(resolve("port", "PORT", "port", "50000"), 65535, "--port");
    if (port.IsErr()) return Result<SessionConfiguration, Error>::Err(port.Error());
    connection.port = static_cast<uint16_t>(port.Value());
    auto boolean = [&](const std::string& flag, const std::string& environment,
                       const std::string& key) -> Result<bool, Error> {
        const auto value = resolve(flag, environment, key, "false");
        return ParseConnectionBoolean(key, value);
    };
    const auto https = boolean("https", "HTTPS", "use_https");
    if (https.IsErr()) return Result<SessionConfiguration, Error>::Err(https.Error());
    connection.use_https = https.Value();
    connection.user = resolve("user", "USER", "user", basic ? "DEVELOPER" : "");
    const auto client = SapClient::Create(resolve("client", "CLIENT", "client", "001"));
    if (client.IsErr()) return Result<SessionConfiguration, Error>::Err(Invalid("Invalid --client: " + client.Error()));
    connection.client = client.Value();
    const auto language = resolve("language", "LANGUAGE", "language");
    if (!language.empty()) {
        auto parsed = SapLanguage::Create(language);
        if (parsed.IsErr()) return Result<SessionConfiguration, Error>::Err(Invalid("Invalid --language: " + parsed.Error()));
        connection.language = parsed.Value();
        result.options.language = parsed.Value();
    }
    const auto timeout = Integer(resolve("timeout", "", "timeout", std::to_string(default_read_timeout.count())),
                                 std::numeric_limits<int>::max(), "--timeout");
    if (timeout.IsErr()) return Result<SessionConfiguration, Error>::Err(timeout.Error());
    result.options.read_timeout = std::chrono::seconds(timeout.Value());
    const auto insecure = boolean("insecure", "", "insecure");
    if (insecure.IsErr()) return Result<SessionConfiguration, Error>::Err(insecure.Error());
    result.options.disable_tls_verify = insecure.Value();
    const auto ca = resolve("ca-certificate", "CA_CERTIFICATE", "ca_certificate");
    if (!ca.empty()) connection.ca_certificate = ca;
    const bool native_credential = named_profile && profile.Value()->record.contains("credential");
    if (named_profile && basic) {
        const auto& bound = profile.Value()->record["connection"];
        const bool same_identity = bound["auth"] == "basic" && bound.contains("host") &&
            connection.host == bound["host"].get<std::string>() &&
            connection.port == bound["port"].get<uint16_t>() &&
            connection.use_https == bound["https"].get<bool>() &&
            connection.user == bound.value("user", std::string("DEVELOPER")) &&
            connection.client->Value() == bound.value("client", std::string("001")) &&
            bound["auth"] == "basic" && !result.options.disable_tls_verify &&
            ca == bound.value("ca_certificate", std::string());
        if (!same_identity && (bound.contains("password_env") || native_credential)) {
            const bool explicit_credential = flags.count("password") || flags.count("password-env") ||
                                             EnvironmentSettingName("PASSWORD").has_value();
            result.credential_reuse_allowed = explicit_credential;
            if (!explicit_credential && credentials == CredentialResolution::Resolve)
                return Result<SessionConfiguration, Error>::Err(Invalid(
                "Named profile credentials cannot be reused after changing the destination or identity; supply an explicit matching credential source."));
            saved.erase("password_env");
        }
    }
    if (basic) {
        const auto password_flag = flags.find("password");
        const auto environment_password = EnvironmentSettingName("PASSWORD");
        result.sources["password"] = "unset";
        if (password_flag != flags.end()) {
            result.sources["password"] = "flag:password";
            if (credentials == CredentialResolution::Resolve) connection.password = password_flag->second;
        } else if (environment_password && !flags.count("password-env")) {
            result.sources["password"] = "environment:" + *environment_password;
            if (credentials == CredentialResolution::Resolve) connection.password = std::getenv(environment_password->c_str());
        } else {
            const auto variable = resolve("password-env", "", "password_env");
            if (!variable.empty()) {
                connection.password_env = variable;
                result.sources["password"] = flags.count("password-env") ? "flag:password-env" : saved_source + ":password_env";
                if (credentials == CredentialResolution::Resolve) {
                    const auto* value = std::getenv(variable.c_str());
                    if (!value) return Result<SessionConfiguration, Error>::Err(Invalid(kCredentialVariableNotSet + variable));
                    connection.password = value;
                }
            } else if (native_credential) {
                result.requires_native_credentials = result.credential_reuse_allowed;
                result.sources["password"] = saved_source + ":native";
                if (credentials == CredentialResolution::Resolve) {
                    auto store = CreateNativeProfileCredentialStore();
                    if (store.IsErr()) return Result<SessionConfiguration, Error>::Err(Invalid(
                        kCredentialStoreUnavailable));
                    const auto payload = store.Value()->Read(profile.Value()->id);
                    if (payload.IsErr()) {
                        std::string reason;
                        switch (payload.Error()) {
                        case CredentialStoreError::Missing: reason = "missing; remove this profile and enroll it again; if this profile is the saved default, run profile deselect first"; break;
                        case CredentialStoreError::Locked: reason = "locked; unlock the OS credential store"; break;
                        case CredentialStoreError::Denied: reason = "access denied; check OS credential permissions"; break;
                        case CredentialStoreError::Unavailable: reason = "unavailable; check the OS credential service"; break;
                        case CredentialStoreError::Conflict: reason = "ambiguous; repair duplicate native entries"; break;
                        case CredentialStoreError::Invalid: reason = "invalid; remove this profile and enroll it again; if this profile is the saved default, run profile deselect first"; break;
                        }
                        if (payload.Error() == CredentialStoreError::Locked)
                            return Result<SessionConfiguration, Error>::Err(Invalid(kCredentialStoreLocked));
                        if (payload.Error() == CredentialStoreError::Unavailable)
                            return Result<SessionConfiguration, Error>::Err(Invalid(kCredentialStoreUnavailable));
                        return Result<SessionConfiguration, Error>::Err(Invalid("Native credential " + reason + "."));
                    }
                    const auto secret = DecodeProfileCredential(profile.Value()->id, connection,
                        result.options.disable_tls_verify, payload.Value());
                    if (secret.IsErr()) return Result<SessionConfiguration, Error>::Err(Invalid(secret.Error()));
                    connection.password = secret.Value();
                }
            } else if (saved.contains("password") && saved["password"].is_string() && !saved["password"].get_ref<const std::string&>().empty()) {
                result.sources["password"] = saved_source;
                if (credentials == CredentialResolution::Resolve) connection.password = saved["password"].get<std::string>();
            }
        }
        if (!result.credential_reuse_allowed)
            result.sources["password"] = "blocked:" + saved_source + (native_credential ? ":native" : ":password_env");
    } else result.sources["password"] = "not_applicable";
    auto certificate = resolve("client-certificate", "CLIENT_CERTIFICATE", "client_certificate");
    auto key = resolve("client-key", "CLIENT_KEY", "client_key");
    if (!certificate.empty()) connection.client_certificate = std::move(certificate);
    if (!key.empty()) connection.client_key = std::move(key);
    const auto client_certificate_thumbprint = resolve("client-certificate-thumbprint", "CLIENT_CERTIFICATE_THUMBPRINT", "client_certificate_thumbprint");
    if (!client_certificate_thumbprint.empty()) connection.client_certificate_thumbprint = NormalizeCertificateThumbprint(client_certificate_thumbprint);
    // SNC-only settings. Without SNC, one that is only in the environment is not
    // a request for this command: SAP_SYSNR, for example, is a common name that
    // other SAP tools read for RFC. Flags, files and profiles stay deliberate
    // inputs, and ValidateAuthentication refuses them.
    const auto resolve_snc = [&](const std::string& flag, const std::string& environment, const std::string& key) {
        if (mode.Value() == AuthenticationMode::Snc) return resolve(flag, environment, key);
        auto value = resolve(flag, "", key);
        if (result.sources[key] == "default") {
            if (const auto name = EnvironmentSettingName(environment))
                result.sources[key] = "ignored:environment:" + *name;
        }
        return value;
    };
    const auto snc_library = resolve_snc("snc-library", "SNC_LIBRARY", "snc_library");
    if (!snc_library.empty()) connection.snc_library = snc_library;
    else if (mode.Value() == AuthenticationMode::Snc) {
        return Result<SessionConfiguration, Error>::Err(Invalid(
            "SNC requires an explicitly trusted library: use --snc-library, ERPL_ADT_SNC_LIBRARY, "
            "SAP_SNC_LIBRARY or snc_library in an explicit --config file; .adt.creds cannot authorize native code"));
    }
    if (mode.Value() == AuthenticationMode::Negotiate &&
        !flags.count("negotiate-server-auth") && EnvironmentSettingName("NEGOTIATE_SERVER_AUTH")) {
        return Result<SessionConfiguration, Error>::Err(Invalid(
            "Negotiate server authentication policy requires an explicit flag or selected configuration/profile; environment policy selection is not supported."));
    }
    const auto server_auth = resolve("negotiate-server-auth", "", "negotiate_server_auth");
    if (!server_auth.empty()) {
        auto policy = ParseNegotiateServerAuth(server_auth);
        if (policy.IsErr()) return Result<SessionConfiguration, Error>::Err(policy.Error());
        connection.negotiate_server_auth = policy.Value();
    }
    const auto kerberos_principal = resolve("kerberos-principal", "KERBEROS_PRINCIPAL", "kerberos_principal");
    if (!kerberos_principal.empty()) {
        auto principal = KerberosServicePrincipal::Create(kerberos_principal);
        if (principal.IsErr()) return Result<SessionConfiguration, Error>::Err(Invalid(principal.Error()));
        connection.kerberos_principal = std::move(principal).Value();
    }
    if (mode.Value() == AuthenticationMode::Negotiate && connection.kerberos_principal) {
        const auto precedence = [](const std::string& source) {
            if (source.rfind("flag:", 0) == 0) return 3;
            if (source.rfind("environment:", 0) == 0) return 2;
            return source == "default" ? 0 : 1;
        };
        const auto principal_precedence = precedence(result.sources.at("kerberos_principal"));
        if (connection.negotiate_server_auth == NegotiateServerAuth::Tls) {
            for (const auto* setting : {"negotiate_server_auth", "ca_certificate", "user", "client", "kerberos_principal"}) {
                const auto setting_precedence = precedence(result.sources.at(setting));
                if (setting_precedence == 0 || result.sources.at(setting) == "legacy" ||
                    result.sources.at(setting).rfind("environment:", 0) == 0)
                    return Result<SessionConfiguration, Error>::Err(Invalid(
                        "TLS-authenticated Negotiate requires CA trust, expected SAP user/client and Kerberos principal from explicit flags or selected configuration/profile; environment overrides are not supported."));
                for (const auto* destination : {"host", "port", "use_https"}) {
                    if (precedence(result.sources.at(destination)) > setting_precedence)
                        return Result<SessionConfiguration, Error>::Err(Invalid(
                            "A TLS-authenticated Negotiate destination override requires policy, CA trust, expected user and client at the same or higher precedence."));
                }
            }
        }
        for (const auto* field : {"host", "port", "use_https"}) {
            if (precedence(result.sources.at(field)) > principal_precedence) {
                return Result<SessionConfiguration, Error>::Err(Invalid(
                    "A Negotiate destination override requires an explicit kerberos-principal at the same or higher precedence; "
                    "the previous destination's principal cannot be reused."));
            }
        }
    }
    const auto snc_partner = resolve_snc("snc-partner", "SNC_PARTNER", "snc_partner");
    if (!snc_partner.empty()) connection.snc_partner = snc_partner;
    const auto snc_name = resolve_snc("snc-name", "SNC_NAME", "snc_name");
    if (!snc_name.empty()) connection.snc_name = snc_name;
    const auto sysnr = resolve_snc("sysnr", "SYSNR", "sysnr");
    if (!sysnr.empty()) connection.sysnr = sysnr;
    const auto snc_qop = resolve_snc("snc-qop", "SNC_QOP", "snc_qop");
    if (!snc_qop.empty()) connection.snc_qop = snc_qop;
    for (const auto* name : {"message-server-host", "message-server-service", "message-server-sid", "logon-group"}) {
        const auto value = flags.find(name);
        if (value != flags.end() && (value->second.empty() || value->second == "true"))
            return Result<SessionConfiguration, Error>::Err(Invalid(std::string("Supply --") + name + " with a value."));
    }
    const auto message_host = resolve_snc("message-server-host", "MESSAGE_SERVER_HOST", "message_server_host");
    const auto message_service = resolve_snc("message-server-service", "MESSAGE_SERVER_SERVICE", "message_server_service");
    const auto system_id = resolve_snc("message-server-sid", "MESSAGE_SERVER_SID", "system_id");
    const auto logon_group = resolve_snc("logon-group", "LOGON_GROUP", "logon_group");
    const auto priority = [&](const char* field) {
        const auto& source = result.sources.at(field);
        if (source.rfind("flag:", 0) == 0) return 3;
        if (source.rfind("environment:", 0) == 0) return 2;
        return source == "default" || source.rfind("ignored:", 0) == 0 ? 0 : 1;
    };
    const auto route_priority = std::max({priority("message_server_host"), priority("message_server_service"),
                                        priority("system_id"), priority("logon_group")});
    const bool grouped = route_priority > 0;
    // A system number of the environment names no destination, so it does not
    // compete with a message-server route. It counts once a direct host is used.
    const auto sysnr_priority = priority("sysnr") == 2 ? 0 : priority("sysnr");
    const auto direct_priority = std::max(priority("host"), sysnr_priority);
    if (grouped && direct_priority == route_priority)
        return Result<SessionConfiguration, Error>::Err(Invalid("Choose either a direct host or a message-server route at the same configuration precedence."));
    if (grouped && direct_priority > route_priority && direct_priority != 3)
        return Result<SessionConfiguration, Error>::Err(Invalid("An environment host cannot replace a saved message-server route; use explicit --host to switch destinations."));
    if (grouped && direct_priority > route_priority && priority("host") < direct_priority)
        return Result<SessionConfiguration, Error>::Err(Invalid("Switching to a direct route requires an explicit host."));
    if (grouped && route_priority > direct_priority) {
        for (const auto* route_key : {"message_server_host", "message_server_service", "system_id", "logon_group"}) {
            if (priority(route_key) != route_priority)
                return Result<SessionConfiguration, Error>::Err(Invalid("Supply all four message-server route settings together when overriding a destination."));
        }
        auto route = MessageServerRoute::Create(message_host, message_service, system_id, logon_group);
        if (route.IsErr()) return Result<SessionConfiguration, Error>::Err(Invalid(route.Error()));
        connection.message_server = std::move(route).Value();
        connection.host.clear();
        connection.sysnr.reset();
        result.sources["host"] = "not_applicable";
        result.sources["sysnr"] = "not_applicable";
        const auto valid = ValidateAuthentication(connection, result.options.disable_tls_verify, result.sources);
        if (valid.IsErr()) return Result<SessionConfiguration, Error>::Err(valid.Error());
    }
    if (connection.proxy || connection.auth == AuthenticationMode::Negotiate || connection.kerberos_principal || connection.negotiate_server_auth) {
        const auto valid = ValidateAuthentication(connection, result.options.disable_tls_verify, result.sources);
        if (valid.IsErr()) return Result<SessionConfiguration, Error>::Err(valid.Error());
    }
    return Result<SessionConfiguration, Error>::Ok(std::move(result));
}

Result<std::unique_ptr<IAdtSession>, Error> CreateAdtSession(const SessionConfiguration& configuration,
        const RfcTunnelClientFactory& rfc_factory) {
    const auto& connection = configuration.connection;
    const auto mode = connection.auth.value_or(AuthenticationMode::Basic);

    if ((!connection.message_server && connection.host.empty()) ||
        (mode != AuthenticationMode::Snc && connection.port == 0) || !connection.client) {
        return Result<std::unique_ptr<IAdtSession>, Error>::Err(Invalid("Connection requires host, port and SAP client"));
    }
    const auto validated = ValidateAuthentication(connection, configuration.options.disable_tls_verify, configuration.sources);
    if (validated.IsErr()) return Result<std::unique_ptr<IAdtSession>, Error>::Err(validated.Error());
    if (mode == AuthenticationMode::Snc) {
        const auto number = connection.sysnr.value_or("00");
        const auto qop = connection.snc_qop.value_or("9");
        std::map<std::string, std::string> parameters{
            {"client", connection.client->Value()},
            {"lang", connection.language ? connection.language->Value() : "EN"},
            {"snc_mode", "1"}, {"snc_sso", "1"}, {"snc_qop", qop},
            {"snc_lib", *connection.snc_library}, {"snc_partnername", *connection.snc_partner},
            {"snc_myname", connection.snc_name.value_or("")},
            {"erpl_connect_timeout", std::to_string(configuration.options.connect_timeout.count())},
            {"erpl_io_timeout", std::to_string(configuration.options.read_timeout.count())}};
        if (connection.message_server) {
            const auto& route = *connection.message_server;
            parameters.emplace("mshost", route.Host());
            parameters.emplace("msserv", std::to_string(route.Port()));
            parameters.emplace("sysid", route.SystemId());
            parameters.emplace("group", route.LogonGroup());
        } else {
            parameters.emplace("ashost", connection.host);
            parameters.emplace("sysnr", number);
        }
        auto client = rfc_factory(parameters);
        if (client.IsErr()) return Result<std::unique_ptr<IAdtSession>, Error>::Err(client.Error());
        std::unique_ptr<IAdtSession> session = std::make_unique<RfcTunnelSession>(
            std::move(client).Value(), configuration.options.poll_interval, connection.user);
        return Result<std::unique_ptr<IAdtSession>, Error>::Ok(std::move(session));
    }
    auto options = configuration.options;
    options.proxy = connection.proxy.value_or(HttpProxyOptions{});
    options.language = connection.language;
    options.ca_certificate_path = connection.ca_certificate;
    options.kerberos_principal = mode == AuthenticationMode::Negotiate ? connection.kerberos_principal : std::nullopt;
    options.negotiate_server_auth = connection.negotiate_server_auth.value_or(NegotiateServerAuth::KerberosMutual);
    if (mode == AuthenticationMode::Negotiate && !connection.user.empty()) options.negotiate_expected_user = connection.user;
    if (mode == AuthenticationMode::X509) {
        options.client_certificate_path = connection.client_certificate;
        options.client_key_path = connection.client_key;
        options.windows_certificate_thumbprint = connection.client_certificate_thumbprint;
    }
    std::unique_ptr<IAdtSession> session = std::make_unique<AdtSession>(connection.host, connection.port,
        connection.use_https, mode == AuthenticationMode::Basic ? connection.user : "",
        mode == AuthenticationMode::Basic ? connection.password : "", *connection.client, options);
    if (mode == AuthenticationMode::X509 || mode == AuthenticationMode::Negotiate) {
        auto identified = std::make_unique<IdentifiedSession>(std::move(session), connection.client->Value(), connection.user, mode);
        session = std::move(identified);
    }
    return Result<std::unique_ptr<IAdtSession>, Error>::Ok(std::move(session));
}
CredentialGap ClassifyCredentialGap(const Error& error) {
    if (error.message.rfind(kCredentialVariableNotSet, 0) == 0) return CredentialGap::VariableNotSet;
    if (error.message == kCredentialStoreLocked) return CredentialGap::StoreLocked;
    if (error.message == kCredentialStoreUnavailable) return CredentialGap::StoreUnavailable;
    return CredentialGap::None;
}

} // namespace erpl_adt
