#include <erpl_adt/storage/duckdb_extensions.hpp>

#include <erpl_adt/core/log.hpp>

#ifndef DUCKDB_STATIC_BUILD
#define DUCKDB_STATIC_BUILD  // as the library is linked; needed by MSVC
#endif
#include <duckdb.hpp>
#include <duckdb/main/config.hpp>
#include <duckdb/main/http/http_util.hpp>

#include <httplib.h>

#include <cstdlib>
#include <map>
#include <memory>
#include <mutex>

namespace erpl_adt {

namespace {

std::string Quoted(const std::string& text) {
    std::string out = "'";
    for (char c : text) {
        if (c == '\'') out += '\'';
        out += c;
    }
    return out + "'";
}

// DuckDB's built-in client waits 30 s and tries four times, and its class is
// not to be had from outside. This one only fetches.
class BoundedHttpClient final : public duckdb::HTTPClient {
public:
    BoundedHttpClient(duckdb::HTTPParams& params, const duckdb::string& base,
                      std::chrono::seconds connect_timeout,
                      std::chrono::seconds total_timeout, std::size_t max_bytes)
        : duckdb::HTTPClient(base), client_(base), connect_timeout_(connect_timeout),
          total_timeout_(total_timeout), max_bytes_(max_bytes) {
        Initialize(params);
    }

    void Initialize(duckdb::HTTPParams& params) override {
        client_.set_follow_location(params.follow_location);
        client_.set_keep_alive(params.keep_alive);
        client_.set_connection_timeout(connect_timeout_);
        client_.set_read_timeout(static_cast<time_t>(params.timeout), 0);
        client_.set_write_timeout(static_cast<time_t>(params.timeout), 0);
        client_.set_decompress(false);
        if (!params.http_proxy.empty()) {
            client_.set_proxy(params.http_proxy, static_cast<int>(params.http_proxy_port));
            if (!params.http_proxy_username.empty()) {
                client_.set_proxy_basic_auth(params.http_proxy_username,
                                             params.http_proxy_password);
            }
        }
    }

    duckdb::unique_ptr<duckdb::HTTPResponse> Get(duckdb::GetRequestInfo& info) override {
        httplib::Headers headers;
        for (const auto& entry : info.headers) headers.insert(entry);
        // The read timeout starts again with every byte, so the whole answer
        // needs its own limits.
        const auto deadline = std::chrono::steady_clock::now() + total_timeout_;
        std::string body;
        std::string refused;
        auto result = client_.Get(
            info.path, headers, [&](const char* data, std::size_t length) {
                if (std::chrono::steady_clock::now() > deadline) {
                    refused = "the download took longer than " +
                              std::to_string(total_timeout_.count()) + " s";
                } else if (length > max_bytes_ - body.size()) {
                    refused = "the download is larger than " + std::to_string(max_bytes_) +
                              " bytes";
                } else {
                    body.append(data, length);
                }
                return refused.empty();
            });
        if (!result) {
            auto failed = duckdb::make_uniq<duckdb::HTTPResponse>(duckdb::HTTPStatusCode::INVALID);
            failed->request_error = refused.empty() ? httplib::to_string(result.error()) : refused;
            return failed;
        }
        auto response = duckdb::make_uniq<duckdb::HTTPResponse>(
            duckdb::HTTPUtil::ToStatusCode(result->status));
        response->body = std::move(body);
        response->reason = result->reason;
        for (const auto& entry : result->headers) {
            response->headers.Append(entry.first, entry.second);
        }
        if (info.response_handler && !info.response_handler(*response)) return response;
        if (info.content_handler) {
            info.content_handler(duckdb::const_data_ptr_cast(response->body.data()),
                                 response->body.size());
        }
        return response;
    }

    duckdb::unique_ptr<duckdb::HTTPResponse> Put(duckdb::PutRequestInfo&) override {
        throw duckdb::NotImplementedException("PUT request not implemented");
    }
    duckdb::unique_ptr<duckdb::HTTPResponse> Head(duckdb::HeadRequestInfo&) override {
        throw duckdb::NotImplementedException("HEAD request not implemented");
    }
    duckdb::unique_ptr<duckdb::HTTPResponse> Delete(duckdb::DeleteRequestInfo&) override {
        throw duckdb::NotImplementedException("DELETE request not implemented");
    }
    duckdb::unique_ptr<duckdb::HTTPResponse> Post(duckdb::PostRequestInfo&) override {
        throw duckdb::NotImplementedException("POST request not implemented");
    }
    duckdb::unique_ptr<duckdb::HTTPResponse> Options(duckdb::OptionsRequestInfo&) override {
        throw duckdb::NotImplementedException("OPTIONS request not implemented");
    }

private:
    httplib::Client client_;
    std::chrono::seconds connect_timeout_;
    std::chrono::seconds total_timeout_;
    std::size_t max_bytes_;
};

class BoundedHttpUtil final : public duckdb::HTTPUtil {
public:
    explicit BoundedHttpUtil(const ExtensionOptions& options)
        : connect_timeout_(options.connect_timeout), read_timeout_(options.read_timeout),
          total_timeout_(options.total_timeout), max_bytes_(options.max_bytes) {}

    duckdb::string GetName() const override { return "erpl-adt"; }

    using duckdb::HTTPUtil::InitializeParameters;
    duckdb::unique_ptr<duckdb::HTTPParams> InitializeParameters(
        duckdb::optional_ptr<duckdb::FileOpener> opener,
        duckdb::optional_ptr<duckdb::FileOpenerInfo> info) override {
        auto params = duckdb::HTTPUtil::InitializeParameters(opener, info);
        params->timeout = static_cast<std::uint64_t>(read_timeout_.count());
        params->retries = 0;
        return params;
    }

    duckdb::unique_ptr<duckdb::HTTPClient> InitializeClient(
        duckdb::HTTPParams& params, const duckdb::string& base) override {
        return duckdb::make_uniq<BoundedHttpClient>(params, base, connect_timeout_,
                                                    total_timeout_, max_bytes_);
    }

private:
    std::chrono::seconds connect_timeout_;
    std::chrono::seconds read_timeout_;
    std::chrono::seconds total_timeout_;
    std::size_t max_bytes_;
};

struct Failure {
    std::chrono::steady_clock::time_point at;
    std::string reason;
};

// What failed to download, for the whole process: a server opens the catalog
// for every call, and each would wait for the repository again.
struct Failures {
    std::mutex mutex;
    std::map<std::string, Failure> extensions;
};

Failures& FailedDownloads() {
    static Failures failures;
    return failures;
}

}  // namespace

ExtensionOptions ExtensionOptions::FromEnvironment() {
    ExtensionOptions options;
    const char* no_install = std::getenv("ERPL_ADT_NO_EXTENSION_INSTALL");
    options.allow_install = no_install == nullptr || std::string(no_install) != "1";
    const char* directory = std::getenv("ERPL_ADT_DUCKDB_EXTENSION_DIR");
    if (directory != nullptr && directory[0] != '\0') options.directory = directory;
    const char* repository = std::getenv("ERPL_ADT_DUCKDB_EXTENSION_REPOSITORY");
    if (repository != nullptr && repository[0] != '\0') options.repository = repository;
    return options;
}

void ConfigureExtensions(duckdb::DuckDB& db, duckdb::Connection& con,
                         const ExtensionOptions& options) {
    if (options.directory) {
        con.Query("SET extension_directory=" + Quoted(*options.directory));
    }
    // A query that needs an extension must not download it on its own.
    con.Query("SET autoinstall_known_extensions=false");
    duckdb::DBConfig::GetConfig(*db.instance)
        .SetHTTPUtil(duckdb::make_shared_ptr<BoundedHttpUtil>(options));
}

std::optional<std::string> LoadExtension(duckdb::Connection& con,
                                         const ExtensionRequest& request,
                                         const ExtensionOptions& options) {
    const auto run = [&](const std::string& verb,
                         const std::string& sql) -> std::optional<std::string> {
        if (request.on_statement) request.on_statement(verb);
        auto result = con.Query(sql);
        if (result->HasError()) return result->GetError();
        return std::nullopt;
    };
    const auto load = "LOAD " + request.name;
    auto failed = run("LOAD", load);
    if (!failed) return std::nullopt;

    const auto reason = "the " + request.name + " extension is not available: ";
    if (!options.allow_install) return reason + *failed + " (installing it is switched off)";
    if (!request.may_install) return reason + *failed;

    // One repository that does not answer answers for none of its extensions.
    const auto source = options.directory.value_or("") + "\n" +
                        options.repository.value_or(request.community ? "community" : "core");
    const auto key = source + "\n" + request.name;
    auto& failures = FailedDownloads();
    const std::lock_guard<std::mutex> lock(failures.mutex);
    const auto now = std::chrono::steady_clock::now();
    for (const auto& known : {key, source}) {
        const auto found = failures.extensions.find(known);
        if (found != failures.extensions.end() && now - found->second.at < options.retry_after) {
            return found->second.reason;
        }
    }

    auto install = "INSTALL " + request.name;
    if (options.repository) {
        install += " FROM " + Quoted(*options.repository);
    } else if (request.community) {
        install += " FROM community";
    }
    auto error = run("INSTALL", install);
    if (!error) error = run("LOAD", load);
    if (!error) return std::nullopt;

    const Failure failure{std::chrono::steady_clock::now(), reason + *error};
    failures.extensions[key] = failure;
    // "(ERROR ...)": the request got no answer at all.
    if (error->find("(ERROR ") != std::string::npos) failures.extensions[source] = failure;
    LogWarn("catalog", failure.reason);
    return failure.reason;
}

}  // namespace erpl_adt
