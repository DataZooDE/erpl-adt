#include <erpl_adt/mcp/mcp_tool_handlers.hpp>
#include <erpl_adt/mcp/data_preview_tool.hpp>
#include <erpl_adt/mcp/log_tools.hpp>
#include <erpl_adt/mcp/tool_metadata.hpp>

#include <erpl_adt/adt/bw_hcpr.hpp>
#include <erpl_adt/adt/bw_iobj.hpp>
#include <erpl_adt/adt/bw_json.hpp>
#include <erpl_adt/adt/bw_activation.hpp>
#include <erpl_adt/adt/bw_discovery.hpp>
#include <erpl_adt/adt/bw_jobs.hpp>
#include <erpl_adt/adt/bw_object.hpp>
#include <erpl_adt/adt/bw_object_path.hpp>
#include <erpl_adt/adt/bw_locks.hpp>
#include <erpl_adt/adt/bw_repo_utils.hpp>
#include <erpl_adt/adt/bw_reporting.hpp>
#include <erpl_adt/adt/bw_rsds.hpp>
#include <erpl_adt/adt/bw_query.hpp>
#include <erpl_adt/adt/bw_dataflow.hpp>
#include <erpl_adt/adt/bw_search.hpp>
#include <erpl_adt/adt/bw_system.hpp>
#include <erpl_adt/adt/bw_nodes.hpp>
#include <erpl_adt/adt/bw_transport.hpp>
#include <erpl_adt/adt/bw_transport_collect.hpp>
#include <erpl_adt/adt/bw_validation.hpp>
#include <erpl_adt/adt/bw_valuehelp.hpp>
#include <erpl_adt/adt/bw_lineage.hpp>
#include <erpl_adt/adt/bw_lineage_graph.hpp>
#include <erpl_adt/adt/bw_xref.hpp>
#include <erpl_adt/adt/activation.hpp>
#include <erpl_adt/adt/catalog_build.hpp>
#include <erpl_adt/adt/catalog_export.hpp>
#include <erpl_adt/adt/classrun.hpp>
#include <erpl_adt/adt/checks.hpp>
#include <erpl_adt/adt/ddic.hpp>
#include <erpl_adt/adt/discovery.hpp>
#include <erpl_adt/adt/locking.hpp>
#include <erpl_adt/adt/object.hpp>
#include <erpl_adt/adt/packages.hpp>
#include <erpl_adt/adt/search.hpp>
#include <erpl_adt/adt/service_binding.hpp>
#include <erpl_adt/adt/source.hpp>
#include <erpl_adt/adt/testing.hpp>
#include <erpl_adt/adt/transport.hpp>
#include <erpl_adt/adt/dumps.hpp>
#include <erpl_adt/adt/xml_codec.hpp>
#include <erpl_adt/cli/command_executor.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <sstream>
#include <string>
#include <utility>

namespace erpl_adt {

namespace {

// ---------------------------------------------------------------------------
// Result helpers
// ---------------------------------------------------------------------------

// The payload goes out twice: as data in structuredContent, and serialized
// into a text block. The text block is what clients older than the structured
// form read, and the spec asks for both; the data is what stops the model —
// and our own web client — from re-parsing a string.
ToolResult MakeOkResult(const nlohmann::json& data) {
    ToolResult result;
    result.is_error = false;
    result.content = nlohmann::json::array({{{"type", "text"}, {"text", data.dump()}}});
    result.structured = data;
    return result;
}

// For tools whose answer is an array: the text content keeps the array and gets
// the warnings as blocks of their own; structuredContent, which the server wraps
// as {"result": [...]} anyway, gets a "warnings" key.
void AppendWarnings(ToolResult& result, const std::vector<std::string>& warnings) {
    if (!warnings.empty() && result.structured.is_array()) {
        result.structured = {{"result", std::move(result.structured)}, {"warnings", warnings}};
    }
    for (const auto& warning : warnings) {
        result.content.push_back({{"type", "text"}, {"text", "Warning: " + warning}});
    }
}

ToolResult WithWarning(ToolResult result, const std::string& warning) {
    AppendWarnings(result, {warning});
    return result;
}

ToolResult MakeErrorResult(const Error& error) {
    ToolResult result;
    result.is_error = true;
    result.content = nlohmann::json::array({{{"type", "text"}, {"text", error.ToJson()}}});
    return result;
}

ToolResult MakeParamError(const std::string& msg) {
    ToolResult result;
    result.is_error = true;
    result.content = nlohmann::json::array({{{"type", "text"}, {"text", msg}}});
    return result;
}

// Get a required string param. Returns nullopt and sets out_error on failure.
std::optional<std::string> RequireString(const nlohmann::json& params,
                                         const std::string& key,
                                         ToolResult& out_error) {
    if (!params.contains(key) || !params[key].is_string() ||
        params[key].get<std::string>().empty()) {
        out_error = MakeParamError("Missing required parameter: " + key);
        return std::nullopt;
    }
    return params[key].get<std::string>();
}

// Get an optional string param with a default value.
std::string OptString(const nlohmann::json& params, const std::string& key,
                      const std::string& default_val = "") {
    if (params.contains(key) && params[key].is_string()) {
        return params[key].get<std::string>();
    }
    return default_val;
}

// Get an optional int param with a default value.
int OptInt(const nlohmann::json& params, const std::string& key,
           int default_val) {
    if (params.contains(key) && params[key].is_number_integer()) {
        return params[key].get<int>();
    }
    return default_val;
}

// `fallback` when the option is absent or no boolean.
bool OptBool(const nlohmann::json& params, const std::string& key, bool fallback = false) {
    return params.contains(key) && params[key].is_boolean() ? params[key].get<bool>() : fallback;
}

// ---------------------------------------------------------------------------
// Object arguments: a name or an ADT URI, as the CLI takes them
// ---------------------------------------------------------------------------

constexpr const char* kAdtPrefix = "/sap/bc/adt/";

ToolResult MakeValidationResult(const std::string& operation, const std::string& message,
                                const std::string& hint) {
    Error error{operation, "", std::nullopt, message, std::nullopt,
                ErrorCategory::Validation};
    error.hint = hint;
    return MakeErrorResult(error);
}

bool IsAdtUri(const std::string& value) { return value.rfind(kAdtPrefix, 0) == 0; }

// A URL or a URI of something else: no object name looks like this (a
// namespaced name such as /DMO/CL_X does start with a slash).
std::optional<ToolResult> RefuseMalformedUri(const std::string& operation,
                                             const std::string& value) {
    const bool malformed = value.find("://") != std::string::npos ||
                           value.rfind("sap/", 0) == 0 ||
                           (value.rfind("/sap/", 0) == 0 && !IsAdtUri(value));
    if (!malformed) return std::nullopt;
    return MakeValidationResult(operation, "Not an ADT object URI: " + value,
                                "Pass an object name, or a URI starting with /sap/bc/adt/ "
                                "(adt_search returns it).");
}

// A resolver error worded for a tool caller instead of a command line.
ToolResult MakeResolveError(Error error) {
    if (error.category == ErrorCategory::NotFound) {
        error.hint = "Use adt_search to find the object, then pass its name or URI as 'uri'.";
    } else if (error.category == ErrorCategory::Validation) {
        error.hint = "Nothing was done. Pass the URI of the object you mean as 'uri'.";
    }
    return MakeErrorResult(error);
}

// The object URI for a name or URI; nullopt with out_error set otherwise.
std::optional<std::string> ObjectUriArg(IAdtSession& session, const std::string& operation,
                                        const std::string& value, ToolResult& out_error) {
    if (auto refused = RefuseMalformedUri(operation, value)) {
        out_error = std::move(*refused);
        return std::nullopt;
    }
    auto resolved = ResolveObjectUri(session, value);
    if (resolved.IsErr()) {
        out_error = MakeResolveError(std::move(resolved).Error());
        return std::nullopt;
    }
    return std::move(resolved).Value();
}

std::optional<SourceTarget> SourceArg(IAdtSession& session, const std::string& operation,
                                      const std::string& value, ToolResult& out_error) {
    if (auto refused = RefuseMalformedUri(operation, value)) {
        out_error = std::move(*refused);
        return std::nullopt;
    }
    auto resolved = ResolveSourceTarget(session, value, std::nullopt);
    if (resolved.IsErr()) {
        out_error = MakeResolveError(std::move(resolved).Error());
        return std::nullopt;
    }
    return std::move(resolved).Value();
}

// lock, unlock and delete take a URI only, as `erpl-adt object ...` does.
std::optional<ObjectUri> UriOnlyArg(const std::string& operation, const std::string& value,
                                    ToolResult& out_error) {
    auto uri = ObjectUri::Create(value);
    if (uri.IsErr()) {
        out_error = MakeValidationResult(operation, "Invalid URI: " + uri.Error(),
                                         "Pass the object URI (starting with /sap/bc/adt/) "
                                         "that adt_search returns; this tool takes no name.");
        return std::nullopt;
    }
    return std::move(uri).Value();
}

// ---------------------------------------------------------------------------
// JSON Schema helpers
// ---------------------------------------------------------------------------

nlohmann::json StringProp(const std::string& desc) {
    return {{"type", "string"}, {"description", desc}};
}

nlohmann::json IntProp(const std::string& desc) {
    return {{"type", "integer"}, {"description", desc}};
}

nlohmann::json IntProp(const std::string& desc, int minimum) {
    return {{"type", "integer"}, {"description", desc}, {"minimum", minimum}};
}

nlohmann::json VersionProp() {
    return {{"type", "string"},
            {"enum", {"active", "inactive"}},
            {"description", "Version: 'active' (default) or 'inactive'"}};
}

nlohmann::json BoolProp(const std::string& desc) {
    return {{"type", "boolean"}, {"description", desc}};
}

nlohmann::json MakeSchema(nlohmann::json properties,
                          nlohmann::json required) {
    if (properties.is_null()) {
        properties = nlohmann::json::object();
    }
    if (required.is_null()) {
        required = nlohmann::json::array();
    }
    return {{"type", "object"},
            {"properties", std::move(properties)},
            {"required", std::move(required)}};
}

// ---------------------------------------------------------------------------
// Tool handlers
// ---------------------------------------------------------------------------

// adt_search
ToolResult HandleSearch(IAdtSession& session, const nlohmann::json& params) {
    ToolResult err;
    auto query = RequireString(params, "query", err);
    if (!query) return err;

    SearchOptions opts;
    opts.query = *query;
    opts.max_results = OptInt(params, "max_results", 100);
    auto obj_type = OptString(params, "object_type");
    if (!obj_type.empty()) {
        opts.object_type = obj_type;
    }

    auto result = SearchObjects(session, opts);
    if (result.IsErr()) return MakeErrorResult(result.Error());

    nlohmann::json j = nlohmann::json::array();
    for (const auto& r : result.Value()) {
        j.push_back({{"name", r.name},
                      {"type", r.type},
                      {"uri", r.uri},
                      {"description", r.description},
                      {"package", r.package_name}});
    }
    return MakeOkResult(j);
}

// adt_read_object
ToolResult HandleReadObject(IAdtSession& session,
                            const nlohmann::json& params) {
    ToolResult err;
    auto arg = RequireString(params, "uri", err);
    if (!arg) return err;
    auto uri_str = ObjectUriArg(session, "adt_read_object", *arg, err);
    if (!uri_str) return err;

    auto uri_result = ObjectUri::Create(*uri_str);
    if (uri_result.IsErr()) return MakeParamError("Invalid URI: " + uri_result.Error());

    auto result = GetObjectStructure(session, uri_result.Value());
    if (result.IsErr()) return MakeErrorResult(result.Error());

    const auto& obj = result.Value();
    nlohmann::json j;
    j["name"] = obj.info.name;
    j["type"] = obj.info.type;
    j["uri"] = obj.info.uri;
    j["description"] = obj.info.description;
    j["source_uri"] = obj.info.source_uri;
    j["version"] = obj.info.version;
    j["responsible"] = obj.info.responsible;
    j["changed_by"] = obj.info.changed_by;
    nlohmann::json includes = nlohmann::json::array();
    for (const auto& inc : obj.includes) {
        includes.push_back({{"name", inc.name},
                            {"type", inc.type},
                            {"include_type", inc.include_type},
                            {"source_uri", inc.source_uri}});
    }
    j["includes"] = includes;
    return MakeOkResult(j);
}

// adt_read_source
ToolResult HandleReadSource(IAdtSession& session,
                            const nlohmann::json& params) {
    ToolResult err;
    auto uri = RequireString(params, "uri", err);
    if (!uri) return err;

    auto target = SourceArg(session, "adt_read_source", *uri, err);
    if (!target) return err;

    auto version = OptString(params, "version", "active");
    auto result = ReadSource(session, target->source_uri, version);
    if (result.IsErr()) return MakeErrorResult(result.Error());

    nlohmann::json j;
    j["source"] = result.Value();
    return MakeOkResult(j);
}

// adt_check_syntax
ToolResult HandleCheckSyntax(IAdtSession& session,
                             const nlohmann::json& params) {
    ToolResult err;
    auto uri = RequireString(params, "uri", err);
    if (!uri) return err;

    // As `source check`: a URI is checked as given, a name means its main source.
    if (!IsAdtUri(*uri)) {
        auto target = SourceArg(session, "adt_check_syntax", *uri, err);
        if (!target) return err;
        uri = target->source_uri;
    }

    auto result = CheckSyntax(session, *uri,
                              OptString(params, "version", "active"));
    if (result.IsErr()) return MakeErrorResult(result.Error());

    nlohmann::json j = nlohmann::json::array();
    for (const auto& m : result.Value()) {
        j.push_back({{"type", m.type},
                      {"text", m.text},
                      {"uri", m.uri},
                      {"line", m.line},
                      {"offset", m.offset}});
    }
    // The text block stays the bare list (existing clients); the structured
    // content carries it with the verdict (#84).
    return ToolResult(false,
                      nlohmann::json::array({{{"type", "text"}, {"text", j.dump()}}}),
                      nlohmann::json{{"result", j},
                                     {"passed", !SyntaxHasError(result.Value())}});
}

// adt_run_tests
ToolResult HandleRunTests(IAdtSession& session,
                          const nlohmann::json& params) {
    ToolResult err;
    auto arg = RequireString(params, "uri", err);
    if (!arg) return err;
    auto uri = ObjectUriArg(session, "adt_run_tests", *arg, err);
    if (!uri) return err;

    auto result = RunTests(session, *uri);
    if (result.IsErr()) return MakeErrorResult(result.Error());

    const auto& tr = result.Value();
    nlohmann::json j;
    j["total_methods"] = tr.TotalMethods();
    j["total_failed"] = tr.TotalFailed();
    j["total_skipped"] = tr.TotalSkipped();
    j["tests_run"] = tr.TotalMethods();
    j["all_passed"] = tr.AllPassed() && tr.TotalMethods() > 0;
    j["passed"] = tr.AllPassed();  // the rule the CLI's exit 7 uses (#84)
    if (tr.TotalMethods() == 0) {
        j["note"] = "No test method was run: this says nothing about the code.";
    }
    if (!tr.alerts.empty()) {
        j["alerts"] = nlohmann::json::array();
        for (const auto& a : tr.alerts) {
            j["alerts"].push_back({{"kind", a.kind},
                                   {"severity", a.severity},
                                   {"title", a.title},
                                   {"detail", a.detail}});
        }
    }
    nlohmann::json classes = nlohmann::json::array();
    for (const auto& c : tr.classes) {
        nlohmann::json class_alerts = nlohmann::json::array();
        for (const auto& a : c.alerts) {
            class_alerts.push_back({{"kind", a.kind},
                                    {"severity", a.severity},
                                    {"title", a.title},
                                    {"detail", a.detail}});
        }
        nlohmann::json methods = nlohmann::json::array();
        for (const auto& m : c.methods) {
            nlohmann::json alerts = nlohmann::json::array();
            for (const auto& a : m.alerts) {
                alerts.push_back({{"kind", a.kind},
                                  {"severity", a.severity},
                                  {"title", a.title},
                                  {"detail", a.detail}});
            }
            methods.push_back({{"name", m.name},
                               {"execution_time_ms", m.execution_time_ms},
                               {"passed", m.Passed()},
                               {"alerts", alerts}});
        }
        nlohmann::json cj = {{"name", c.name},
                             {"uri", c.uri},
                             {"skipped", c.Skipped()},
                             {"methods", methods}};
        if (!class_alerts.empty()) {
            cj["alerts"] = class_alerts;
        }
        classes.push_back(cj);
    }
    j["classes"] = classes;
    return MakeOkResult(j);
}

// adt_run_class
ToolResult HandleRunClass(IAdtSession& session,
                          const nlohmann::json& params) {
    ToolResult err;
    auto class_name = RequireString(params, "class_name", err);
    if (!class_name) return err;

    const auto started = DumpTime(std::chrono::system_clock::now() - std::chrono::seconds(10));
    auto result = RunClass(session, *class_name);
    if (result.IsErr()) {
        auto error = result.Error();
        // A short dump answers HTTP 500; name it (see adt_show_dump, #89).
        if (error.http_status == 500) AttachRunDump(session, started, *class_name, error);
        return MakeErrorResult(error);
    }

    const auto& cr = result.Value();
    return MakeOkResult(nlohmann::json{{"class", cr.class_name}, {"output", cr.output}});
}

// adt_list_dumps / adt_show_dump (#89)
ToolResult HandleListDumps(IAdtSession& session, const nlohmann::json& params) {
    DumpListOptions options;
    options.max = OptInt(params, "max", 20);
    if (options.max < 1 || options.max > 1000) {
        return MakeParamError("max must be between 1 and 1000");
    }
    const auto owner = OptString(params, "owner");
    if (!owner.empty()) options.owner = owner;
    const auto since = OptString(params, "since");
    if (!since.empty()) options.since = since;
    auto result = ListDumps(session, options);
    if (result.IsErr()) return MakeErrorResult(result.Error());
    nlohmann::json j = nlohmann::json::array();
    for (const auto& d : result.Value()) j.push_back(DumpEntryToJson(d));
    return MakeOkResult(j);
}

ToolResult HandleShowDump(IAdtSession& session, const nlohmann::json& params) {
    ToolResult err;
    auto id = RequireString(params, "id", err);
    if (!id) return err;
    const bool full = params.contains("full") && params["full"].is_boolean() &&
                      params["full"].get<bool>();
    auto result = GetDump(session, *id, full);
    if (result.IsErr()) return MakeErrorResult(result.Error());
    return MakeOkResult(DumpDetailToJson(result.Value()));
}

// adt_run_atc
constexpr int kAtcTimeoutSeconds = 120;

// adt_publish_service / adt_unpublish_service (#104)
ToolResult HandleServicePublishJob(IAdtSession& session, const nlohmann::json& params,
                                   ServicePublishAction action) {
    ToolResult err;
    auto binding = RequireString(params, "binding", err);
    if (!binding) return err;
    auto odata = ParseODataVersion(OptString(params, "odata", "v2"));
    if (odata.IsErr()) return MakeParamError("odata: " + odata.Error().message);
    const auto service_version = OptString(params, "service_version", "0001");
    if (service_version.empty()) return MakeParamError("service_version must not be empty");
    auto result = action == ServicePublishAction::Publish
        ? PublishServiceBinding(session, *binding, service_version, odata.Value())
        : UnpublishServiceBinding(session, *binding, service_version, odata.Value());
    if (result.IsErr()) return MakeErrorResult(result.Error());
    // A refused job is still data the agent needs (severity, texts): ok=false
    // carries the verdict, as passed does for the test and check tools.
    return MakeOkResult(ServicePublishResultToJson(result.Value()));
}

ToolResult HandleRunAtc(IAdtSession& session,
                        const nlohmann::json& params) {
    ToolResult err;
    auto arg = RequireString(params, "uri", err);
    if (!arg) return err;
    auto uri = ObjectUriArg(session, "adt_run_atc", *arg, err);
    if (!uri) return err;

    auto variant = OptString(params, "check_variant", "");
    // ATC answers when it is done, and can take minutes; an agent's call must
    // not sit there for the session's 10 minutes without a word.
    const int seconds = OptInt(params, "timeout_seconds", kAtcTimeoutSeconds);
    session.SetReadTimeout(std::chrono::seconds(seconds));
    auto result = RunAtcCheck(session, *uri, variant);
    session.SetReadTimeout(std::nullopt);
    if (result.IsErr()) {
        auto error = result.Error();
        if (error.category == ErrorCategory::Timeout) {
            error.hint = "ATC did not answer within " + std::to_string(seconds) +
                         " s. Pass a larger timeout_seconds. The run may still be going on in "
                         "SAP.";
        }
        return MakeErrorResult(error);
    }

    const auto& atc = result.Value();
    nlohmann::json j;
    j["worklist_id"] = atc.worklist_id;
    j["variant"] = atc.variant;
    j["error_count"] = atc.ErrorCount();
    j["warning_count"] = atc.WarningCount();
    j["passed"] = !atc.HasErrors();  // the rule the CLI's exit 8 uses (#84)
    nlohmann::json findings = nlohmann::json::array();
    for (const auto& f : atc.findings) {
        findings.push_back({{"uri", f.uri},
                            {"message", f.message},
                            {"priority", f.priority},
                            {"check_title", f.check_title},
                            {"message_title", f.message_title}});
    }
    j["findings"] = findings;
    j["checked_objects"] = atc.checked_objects;
    j["warnings"] = atc.warnings;
    return MakeOkResult(j);
}

// adt_list_transports
ToolResult HandleListTransports(IAdtSession& session,
                                const nlohmann::json& params) {
    auto user = OptString(params, "user");
    if (user.empty()) user = session.LogonUserName();
    auto result = ListTransports(session, user);
    if (result.IsErr()) return MakeErrorResult(result.Error());

    nlohmann::json j = nlohmann::json::array();
    for (const auto& t : result.Value()) {
        j.push_back({{"number", t.number},
                      {"description", t.description},
                      {"owner", t.owner},
                      {"status", t.status},
                      {"target", t.target}});
    }
    return MakeOkResult(j);
}

// adt_show_transport

ToolResult HandleShowTransport(IAdtSession& session,
                               const nlohmann::json& params) {
    ToolResult err;
    auto number = RequireString(params, "transport_number", err);
    if (!number) return err;

    auto result = GetTransport(session, *number);
    if (result.IsErr()) return MakeErrorResult(result.Error());

    return MakeOkResult(TransportDetailToJson(result.Value()));
}

// adt_read_table
ToolResult HandleReadTable(IAdtSession& session,
                           const nlohmann::json& params) {
    ToolResult err;
    auto name = RequireString(params, "table_name", err);
    if (!name) return err;

    auto result = GetTableDefinition(session, *name);
    if (result.IsErr()) return MakeErrorResult(result.Error());

    return MakeOkResult(TableInfoToJson(result.Value()));
}

// adt_read_cds
ToolResult HandleReadCds(IAdtSession& session,
                         const nlohmann::json& params) {
    ToolResult err;
    auto name = RequireString(params, "cds_name", err);
    if (!name) return err;

    auto result = GetCdsSource(session, *name);
    if (result.IsErr()) return MakeErrorResult(result.Error());

    nlohmann::json j;
    j["source"] = result.Value();
    return MakeOkResult(j);
}

std::vector<std::string> SplitCommaListForMcp(const std::string& csv) {
    std::vector<std::string> parts;
    std::stringstream ss(csv);
    std::string item;
    while (std::getline(ss, item, ',')) {
        auto first = item.find_first_not_of(" \t");
        if (first == std::string::npos) continue;
        auto last = item.find_last_not_of(" \t");
        parts.push_back(item.substr(first, last - first + 1));
    }
    return parts;
}

std::optional<CatalogBuildOptions> ParseCatalogBuildOptionsForMcp(const nlohmann::json& params,
                                                                   ToolResult& out_error) {
    ToolResult err;
    auto sid = RequireString(params, "sid", err);
    if (!sid) {
        out_error = err;
        return std::nullopt;
    }
    auto packages = SplitCommaListForMcp(OptString(params, "package"));
    auto infoareas = SplitCommaListForMcp(OptString(params, "infoarea"));
    if (packages.empty() && infoareas.empty()) {
        out_error = MakeParamError("At least one of 'package' or 'infoarea' is required");
        return std::nullopt;
    }
    CatalogBuildOptions options;
    options.system_sid = *sid;
    options.packages = packages;
    options.infoareas = infoareas;
    options.max_depth = OptInt(params, "max_depth", 50);
    options.include_raw_source = OptBool(params, "include_raw_source");
    options.iobj_details = OptBool(params, "iobj_details", true);
    options.with_routine_source = OptBool(params, "with_routine_source");
    return options;
}

// catalog_build
ToolResult HandleCatalogBuildTool(IAdtSession& session, const nlohmann::json& params) {
    ToolResult err;
    auto options = ParseCatalogBuildOptionsForMcp(params, err);
    if (!options) return err;

    auto result = CatalogBuild(session, *options);
    if (result.IsErr()) return MakeErrorResult(result.Error());

    return MakeOkResult(nlohmann::json::parse(RenderCatalogFeedJson(result.Value())));
}

// catalog_export
ToolResult HandleCatalogExportTool(IAdtSession& session, const nlohmann::json& params) {
    ToolResult err;
    auto options = ParseCatalogBuildOptionsForMcp(params, err);
    if (!options) return err;

    auto format = OptString(params, "format", "json");
    if (format != "json" && format != "openmetadata" && format != "mermaid") {
        return MakeParamError("Invalid format: " + format + " (expected json|openmetadata|mermaid)");
    }

    auto result = CatalogBuild(session, *options);
    if (result.IsErr()) return MakeErrorResult(result.Error());
    const auto& feed = result.Value();

    if (format == "openmetadata") {
        auto service_name = OptString(params, "service_name", "erpl_adt");
        auto system_id = OptString(params, "system_id", feed.system_sid);
        return MakeOkResult(
            nlohmann::json::parse(RenderCatalogFeedOpenMetadataJson(feed, service_name, system_id)));
    }
    if (format == "mermaid") {
        nlohmann::json j;
        j["mermaid"] = RenderCatalogFeedMermaid(feed);
        j["warnings"] = feed.warnings;
        return MakeOkResult(j);
    }
    return MakeOkResult(nlohmann::json::parse(RenderCatalogFeedJson(feed)));
}

// adt_list_package
ToolResult HandleListPackage(IAdtSession& session,
                             const nlohmann::json& params) {
    ToolResult err;
    auto name = RequireString(params, "package_name", err);
    if (!name) return err;

    std::vector<PackageTreeGap> gaps;
    auto result = ListPackageContents(session, *name, /*verify_existence=*/true, &gaps);
    if (result.IsErr()) return MakeErrorResult(result.Error());

    nlohmann::json j = nlohmann::json::array();
    for (const auto& e : result.Value()) {
        j.push_back({{"object_type", e.object_type},
                      {"object_name", e.object_name},
                      {"object_uri", e.object_uri},
                      {"description", e.description}});
    }
    auto ok = MakeOkResult(j);
    AppendWarnings(ok, DescribePackageGaps(gaps));
    return ok;
}

// adt_package_tree
ToolResult HandlePackageTree(IAdtSession& session,
                             const nlohmann::json& params) {
    ToolResult err;
    auto root = RequireString(params, "root_package", err);
    if (!root) return err;

    PackageTreeOptions opts;
    opts.root_package = *root;
    auto type_filter = OptString(params, "type_filter");
    if (!type_filter.empty()) {
        opts.type_filter = type_filter;
    }
    opts.max_depth = OptInt(params, "max_depth", 50);

    opts.fail_on_subpackage_error = true;
    std::vector<PackageTreeGap> gaps;
    auto result = ListPackageTree(session, opts, &gaps);
    if (result.IsErr()) return MakeErrorResult(result.Error());

    nlohmann::json j = nlohmann::json::array();
    for (const auto& e : result.Value()) {
        j.push_back({{"object_type", e.object_type},
                      {"object_name", e.object_name},
                      {"object_uri", e.object_uri},
                      {"description", e.description},
                      {"package", e.package_name}});
    }
    auto ok = MakeOkResult(j);
    AppendWarnings(ok, DescribePackageGaps(gaps));
    return ok;
}

// adt_package_exists
ToolResult HandlePackageExists(IAdtSession& session,
                               const nlohmann::json& params) {
    ToolResult err;
    auto name = RequireString(params, "package_name", err);
    if (!name) return err;

    auto pkg_result = PackageName::Create(*name);
    if (pkg_result.IsErr()) {
        return MakeParamError("Invalid package name: " + pkg_result.Error());
    }

    auto result = ResolvePackageExistence(session, pkg_result.Value());
    if (result.IsErr()) return MakeErrorResult(result.Error());

    nlohmann::json j;
    j["exists"] = result.Value().exists;
    j["package"] = *name;
    // How the answer was established, so a caller can tell a real "absent"
    // from an answer that leaned on an endpoint this release may not have.
    j["resolved_via"] = ToString(result.Value().resolved_via);
    return MakeOkResult(j);
}

// adt_discover
ToolResult HandleDiscover(IAdtSession& session,
                          const nlohmann::json& params) {
    XmlCodec codec;
    auto result = Discover(session, codec);
    if (result.IsErr()) return MakeErrorResult(result.Error());

    const auto& disc = result.Value();
    auto workspace_filter = OptString(params, "workspace");

    nlohmann::json j;
    nlohmann::json workspaces = nlohmann::json::array();
    for (const auto& ws : disc.workspaces) {
        if (!workspace_filter.empty() && ws.title != workspace_filter) {
            continue;
        }
        nlohmann::json ws_json;
        ws_json["title"] = ws.title;
        nlohmann::json services = nlohmann::json::array();
        for (const auto& s : ws.services) {
            nlohmann::json svc = {{"title", s.title},
                                  {"href", s.href},
                                  {"type", s.type}};
            if (!s.media_types.empty()) {
                svc["media_types"] = s.media_types;
            }
            if (!s.category_term.empty()) {
                svc["category_term"] = s.category_term;
                svc["category_scheme"] = s.category_scheme;
            }
            services.push_back(std::move(svc));
        }
        ws_json["services"] = services;
        workspaces.push_back(std::move(ws_json));
    }
    j["workspaces"] = workspaces;
    j["has_abapgit"] = disc.has_abapgit_support;
    j["has_packages"] = disc.has_packages_support;
    j["has_activation"] = disc.has_activation_support;
    return MakeOkResult(j);
}

// adt_lock
ToolResult HandleLock(IAdtSession& session,
                      const nlohmann::json& params) {
    ToolResult err;
    auto uri_str = RequireString(params, "uri", err);
    if (!uri_str) return err;

    auto uri_result = UriOnlyArg("adt_lock", *uri_str, err);
    if (!uri_result) return err;

    session.SetStateful(true);
    auto result = LockObject(session, *uri_result);
    if (result.IsErr()) {
        session.SetStateful(false);
        return MakeErrorResult(result.Error());
    }

    const auto& lock = result.Value();
    nlohmann::json j;
    j["handle"] = lock.handle.Value();
    j["transport_number"] = lock.transport_number;
    j["transport_owner"] = lock.transport_owner;
    j["transport_text"] = lock.transport_text;
    return MakeOkResult(j);
}

// adt_unlock
ToolResult HandleUnlock(IAdtSession& session,
                        const nlohmann::json& params) {
    ToolResult err;
    auto uri_str = RequireString(params, "uri", err);
    if (!uri_str) return err;
    auto handle_str = RequireString(params, "lock_handle", err);
    if (!handle_str) return err;

    auto uri_result = UriOnlyArg("adt_unlock", *uri_str, err);
    if (!uri_result) return err;
    auto handle_result = LockHandle::Create(*handle_str);
    if (handle_result.IsErr()) return MakeParamError("Invalid handle: " + handle_result.Error());

    auto result = UnlockObject(session, *uri_result, handle_result.Value());
    session.SetStateful(false);
    if (result.IsErr()) return MakeErrorResult(result.Error());

    return MakeOkResult({{"unlocked", true}});
}

// What an unlock that failed after the change means for the caller. The change
// itself stays a success: an error would make an agent repeat it.
std::string LockLeftBehind(const ObjectUri& uri, const Error& error) {
    return "The lock on " + uri.Value() + " could not be released (" +
           (error.http_status ? "HTTP " + std::to_string(*error.http_status) + ", " : "") +
           error.message + "). If the object stays locked, SAP releases the lock when "
           "the session ends or times out (SM12).";
}

// The error of a failed change, naming the lock it left behind.
ToolResult MakeErrorResult(Error error, const std::string& lock_left_behind) {
    if (!lock_left_behind.empty()) error.message += ". " + lock_left_behind;
    return MakeErrorResult(error);
}

// adt_write_source
ToolResult HandleWriteSource(IAdtSession& session,
                             const nlohmann::json& params) {
    ToolResult err;
    auto uri = RequireString(params, "uri", err);
    if (!uri) return err;
    auto source = RequireString(params, "source", err);
    if (!source) return err;
    auto target = SourceArg(session, "adt_write_source", *uri, err);
    if (!target) return err;
    uri = target->source_uri;

    std::optional<std::string> transport;
    auto transport_str = OptString(params, "transport");
    if (!transport_str.empty()) {
        transport = transport_str;
    }

    auto handle_str = OptString(params, "lock_handle");
    std::string lock_left_behind;

    if (!handle_str.empty()) {
        // Explicit handle: use it directly.
        auto handle_result = LockHandle::Create(handle_str);
        if (handle_result.IsErr()) {
            return MakeParamError("Invalid lock_handle: " + handle_result.Error());
        }
        auto result = WriteSource(session, *uri, *source,
                                  handle_result.Value(), transport);
        if (result.IsErr()) return MakeErrorResult(result.Error());
    } else {
        // Auto-lock mode: lock -> write -> unlock.
        auto obj_uri = ObjectUri::Create(target->object_uri);
        if (obj_uri.IsErr()) {
            return MakeParamError("Invalid object URI: " + obj_uri.Error());
        }

        session.SetStateful(true);
        auto lock_result = LockObject(session, obj_uri.Value());
        if (lock_result.IsErr()) {
            session.SetStateful(false);
            return MakeErrorResult(lock_result.Error());
        }
        auto write_result = WriteSource(session, *uri, *source,
                                        lock_result.Value().handle, transport);
        auto unlocked = UnlockObject(session, obj_uri.Value(),
                                     lock_result.Value().handle);
        session.SetStateful(false);
        if (unlocked.IsErr()) {
            lock_left_behind = LockLeftBehind(obj_uri.Value(), unlocked.Error());
        }
        if (write_result.IsErr()) {
            return MakeErrorResult(write_result.Error(), lock_left_behind);
        }
    }

    nlohmann::json j;
    j["written"] = true;
    j["uri"] = *uri;
    if (!lock_left_behind.empty()) j["warnings"] = {"The change is saved, do not repeat it. " + lock_left_behind};
    return MakeOkResult(j);
}

// adt_create_object
ToolResult HandleCreateObject(IAdtSession& session,
                              const nlohmann::json& params) {
    ToolResult err;
    auto obj_type = RequireString(params, "object_type", err);
    if (!obj_type) return err;
    auto name = RequireString(params, "name", err);
    if (!name) return err;
    auto pkg = RequireString(params, "package_name", err);
    if (!pkg) return err;

    CreateObjectParams cp;
    cp.object_type = *obj_type;
    cp.name = *name;
    cp.package_name = *pkg;
    cp.description = OptString(params, "description");
    if (params.contains("binding_type")) cp.binding_type = OptString(params, "binding_type");
    if (params.contains("binding_version")) cp.binding_version = OptString(params, "binding_version");
    if (params.contains("binding_category")) cp.binding_category = OptString(params, "binding_category");
    if (params.contains("service_definition")) cp.service_definition = OptString(params, "service_definition");
    auto transport_str = OptString(params, "transport");
    if (!transport_str.empty()) {
        cp.transport_number = transport_str;
    }

    auto result = CreateObject(session, cp);
    if (result.IsErr()) return MakeErrorResult(result.Error());

    nlohmann::json j;
    j["uri"] = result.Value().Value();
    return MakeOkResult(j);
}

// adt_delete_object
ToolResult HandleDeleteObject(IAdtSession& session,
                              const nlohmann::json& params) {
    ToolResult err;
    auto uri_str = RequireString(params, "uri", err);
    if (!uri_str) return err;

    auto uri_result = UriOnlyArg("adt_delete_object", *uri_str, err);
    if (!uri_result) return err;

    std::optional<std::string> transport;
    auto transport_str = OptString(params, "transport");
    if (!transport_str.empty()) {
        transport = transport_str;
    }

    auto handle_str = OptString(params, "lock_handle");
    std::string lock_left_behind;

    if (!handle_str.empty()) {
        auto handle_result = LockHandle::Create(handle_str);
        if (handle_result.IsErr()) {
            return MakeParamError("Invalid lock_handle: " + handle_result.Error());
        }
        auto result = DeleteObject(session, *uri_result,
                                   handle_result.Value(), transport);
        if (result.IsErr()) return MakeErrorResult(result.Error());
    } else {
        // Auto-lock mode.
        session.SetStateful(true);
        auto lock_result = LockObject(session, *uri_result);
        if (lock_result.IsErr()) {
            session.SetStateful(false);
            return MakeErrorResult(lock_result.Error());
        }
        auto del_result = DeleteObject(session, *uri_result,
                                       lock_result.Value().handle, transport);
        auto unlocked = UnlockObject(session, *uri_result,
                                     lock_result.Value().handle);
        session.SetStateful(false);
        if (unlocked.IsErr()) {
            lock_left_behind = LockLeftBehind(*uri_result, unlocked.Error());
        }
        if (del_result.IsErr()) {
            return MakeErrorResult(del_result.Error(), lock_left_behind);
        }
    }

    nlohmann::json j;
    j["deleted"] = true;
    j["uri"] = *uri_str;
    if (!lock_left_behind.empty()) j["warnings"] = {"The change is saved, do not repeat it. " + lock_left_behind};
    return MakeOkResult(j);
}

// adt_create_transport
ToolResult HandleCreateTransport(IAdtSession& session,
                                 const nlohmann::json& params) {
    ToolResult err;
    auto desc = RequireString(params, "description", err);
    if (!desc) return err;
    auto pkg = RequireString(params, "target_package", err);
    if (!pkg) return err;

    auto result = CreateTransport(session, *desc, *pkg);
    if (result.IsErr()) return MakeErrorResult(result.Error());

    nlohmann::json j;
    j["transport_number"] = result.Value();
    return MakeOkResult(j);
}

// adt_release_transport
ToolResult HandleReleaseTransport(IAdtSession& session,
                                  const nlohmann::json& params) {
    ToolResult err;
    auto number = RequireString(params, "transport_number", err);
    if (!number) return err;

    auto result = ReleaseTransport(session, *number);
    if (result.IsErr()) return MakeErrorResult(result.Error());

    nlohmann::json j;
    j["released"] = true;
    j["transport_number"] = *number;
    // The logon user's open tasks, released first (SAP releases a request
    // only after its tasks).
    j["released_tasks"] = result.Value().released_tasks;
    return MakeOkResult(j);
}

// adt_activate
ToolResult HandleActivateObject(IAdtSession& session,
                                const nlohmann::json& params) {
    // `uris`: several objects in one activation request - SAP activates some
    // only together (a function group's main program with its group, #82).
    // Type and name are derived from each URI, as `erpl-adt activate` does.
    std::vector<std::string> wanted;
    if (params.contains("uris") && params["uris"].is_array() && !params["uris"].empty()) {
        for (const auto& u : params["uris"]) {
            if (!u.is_string() || u.get<std::string>().empty()) {
                return MakeErrorResult(Error{"adt_activate", "", std::nullopt,
                                             "uris must be a list of object names or URIs",
                                             std::nullopt, ErrorCategory::Validation});
            }
            wanted.push_back(u.get<std::string>());
        }
    } else {
        ToolResult err;
        auto uri = RequireString(params, "uri", err);
        if (!uri) return err;
        wanted.push_back(*uri);
    }
    for (const auto& value : wanted) {
        if (auto refused = RefuseMalformedUri("adt_activate", value)) return *refused;
    }

    // The CLI's `activate`: names are searched, a URI carries type and name.
    auto resolved = ResolveActivationObjects(session, wanted);
    if (resolved.IsErr()) return MakeResolveError(std::move(resolved).Error());
    auto objects = std::move(resolved).Value();
    if (!params.contains("uris")) {
        const auto type_str = OptString(params, "type");
        if (!type_str.empty()) objects.front().type = type_str;
        const auto name_str = OptString(params, "name");
        if (!name_str.empty()) objects.front().name = name_str;
    }

    auto result = ActivateObjects(session, objects);
    if (result.IsErr()) return MakeErrorResult(result.Error());

    const auto& act = result.Value();
    nlohmann::json j = ActivationResultToJson(act);
    j["passed"] = !act.Failed();  // the rule the CLI's exit 5 uses (#84)
    return MakeOkResult(j);
}

} // anonymous namespace

// ---------------------------------------------------------------------------
// RegisterAdtTools
// ---------------------------------------------------------------------------
void RegisterAdtTools(ToolRegistry& registry, IAdtSession& session) {
    // === Read-only tools ===

    RegisterDataPreviewTool(registry, session);
    RegisterLogTools(registry, session);

    registry.Register(
        "adt_search",
        "Search the ABAP repository for objects by name pattern. "
        "Use wildcards (*). Returns object URIs needed for all other operations.",
        MakeSchema(
            {{"query", StringProp("Search pattern with wildcards (e.g., ZCL_*)")},
             {"max_results", IntProp("Maximum number of results (default: 100)", 1)},
             {"object_type", StringProp("Filter by type: CLAS, PROG, TABL, INTF, FUGR")}},
            {"query"}),
        [&session](const nlohmann::json& params) {
            return HandleSearch(session, params);
        });

    registry.Register(
        "adt_read_object",
        "Read metadata and structure of an ABAP object. "
        "Returns name, type, source URIs, includes, and version info.",
        MakeSchema(
            {{"uri", StringProp("Object name (e.g. ZCL_EXAMPLE) or object URI (e.g. /sap/bc/adt/oo/classes/zcl_example)")}},
            {"uri"}),
        [&session](const nlohmann::json& params) {
            return HandleReadObject(session, params);
        });

    registry.Register(
        "adt_read_source",
        "Read the source code of an ABAP object. Returns plain text source.",
        MakeSchema(
            {{"uri", StringProp("Object name, object URI or source URI (e.g. ZCL_TEST or /sap/bc/adt/oo/classes/zcl_test/source/main)")},
             {"version", VersionProp()}},
            {"uri"}),
        [&session](const nlohmann::json& params) {
            return HandleReadSource(session, params);
        });

    registry.Register(
        "adt_check_syntax",
        "Run a syntax check on an ABAP source object. "
        "Returns errors and warnings with line numbers. "
        "Source written but not activated yet exists only in the inactive "
        "version: pass version 'inactive' to check it before activating.",
        MakeSchema(
            {{"uri", StringProp("Object name, object URI or source URI to check")},
             {"version", VersionProp()}},
            {"uri"}),
        [&session](const nlohmann::json& params) {
            return HandleCheckSyntax(session, params);
        });

    registry.Register(
        "adt_run_tests",
        "Run ABAP Unit tests for an object or package. "
        "Returns structured pass/fail results with assertion messages. "
        "The primary feedback loop for code changes.",
        MakeSchema(
            {{"uri", StringProp("Object or package name or URI")}},
            {"uri"}),
        [&session](const nlohmann::json& params) {
            return HandleRunTests(session, params);
        });

    registry.Register(
        "adt_run_class",
        "Execute an ABAP class that implements IF_OO_ADT_CLASSRUN. "
        "Returns the console output as plain text. Useful for running data generators "
        "and console utilities without Eclipse. Example: /DMO/CL_FLIGHT_DATA_GENERATOR.",
        MakeSchema(
            {{"class_name", StringProp("ABAP class name (e.g. /DMO/CL_FLIGHT_DATA_GENERATOR) or full ADT URI")}},
            {"class_name"}),
        [&session](const nlohmann::json& params) {
            return HandleRunClass(session, params);
        });

    registry.Register(
        "adt_run_atc",
        "Run ABAP Test Cockpit quality checks. "
        "Returns findings with severity and line numbers.",
        MakeSchema(
            {{"uri", StringProp("Object or package name or URI")},
             {"check_variant", StringProp("ATC check variant (default: the system check "
                                          "variant from the ATC customizing; an unknown name is an error)")},
             {"timeout_seconds", IntProp("How long to wait for each answer of SAP (default: 120)", 1)}},
            {"uri"}),
        [&session](const nlohmann::json& params) {
            return HandleRunAtc(session, params);
        });

    registry.Register(
        "adt_list_transports",
        "List transport requests for a user. "
        "Returns transport numbers, descriptions, and status.",
        MakeSchema(
            {{"user", StringProp("SAP username (default: the logon user)")}},
            nlohmann::json::array()),
        [&session](const nlohmann::json& params) {
            return HandleListTransports(session, params);
        });

    registry.Register(
        "adt_show_transport",
        "Show a transport request (or task) with its tasks and the object "
        "entries recorded on them (pgmid/type/name, lock status) - what a "
        "release would ship. Review it before adt_release_transport, which "
        "cannot be undone.",
        MakeSchema(
            {{"transport_number", StringProp("Transport request or task number (e.g., A4HK900001)")}},
            {"transport_number"}),
        [&session](const nlohmann::json& params) {
            return HandleShowTransport(session, params);
        });

    registry.Register(
        "adt_list_dumps",
        "List runtime errors (short dumps, ST22), newest first: id, runtime error, "
        "short text, terminated program, user, UTC time. Use it after adt_run_class "
        "or a test fails with a server error; adt_show_dump says where it happened.",
        MakeSchema(
            {{"owner", StringProp("Only dumps of this user (default: every user)")},
             {"since", StringProp("Only dumps at or after this UTC time, e.g. 2026-11-21T16:12:00Z")},
             {"max", IntProp("Maximum number of dumps (default: 20)")}},
            {}),
        [&session](const nlohmann::json& params) {
            return HandleListDumps(session, params);
        });

    registry.Register(
        "adt_show_dump",
        "Show one runtime error: error, exception, short text, where it terminated "
        "(program, include, include_line, event) and the source place as ADT resolves "
        "it (uri + line, readable with adt_read_source). full=true adds the whole "
        "formatted dump as text.",
        MakeSchema(
            {{"id", StringProp("Dump id from adt_list_dumps")},
             {"full", {{"type", "boolean"}, {"description", "Add the formatted dump (large)"}}}},
            {"id"}),
        [&session](const nlohmann::json& params) {
            return HandleShowDump(session, params);
        });

    registry.Register(
        "adt_read_table",
        "Get the definition of a database table or DDIC structure: every field (includes "
        "and append structures expanded) with type, key flag, length and check table. "
        "unresolved_includes, unchecked_appends or unparsed_statements in the answer mean the "
        "field list may be incomplete.",
        MakeSchema(
            {{"table_name", StringProp("Table or structure name (e.g., SFLIGHT, BAPIRET2)")}},
            {"table_name"}),
        [&session](const nlohmann::json& params) {
            return HandleReadTable(session, params);
        });

    registry.Register(
        "adt_read_cds",
        "Read the source code of a CDS view definition.",
        MakeSchema(
            {{"cds_name", StringProp("CDS view name")}},
            {"cds_name"}),
        [&session](const nlohmann::json& params) {
            return HandleReadCds(session, params);
        });

    registry.Register(
        "adt_list_package",
        "List objects inside a package (non-recursive, one level).",
        MakeSchema(
            {{"package_name", StringProp("Package name (e.g., ZTEST)")}},
            {"package_name"}),
        [&session](const nlohmann::json& params) {
            return HandleListPackage(session, params);
        });

    registry.Register(
        "adt_package_tree",
        "Recursively list all objects in a package hierarchy. "
        "Use this for exhaustive enumeration when search maxResults is not sufficient.",
        MakeSchema(
            {{"root_package", StringProp("Root package name")},
             {"type_filter", StringProp("Filter by object type: CLAS, PROG, TABL")},
             {"max_depth", IntProp("Maximum recursion depth (default: 50)", 0)}},
            {"root_package"}),
        [&session](const nlohmann::json& params) {
            return HandlePackageTree(session, params);
        });

    registry.Register(
        "adt_package_exists",
        "Check if a package exists in the ABAP system. Returns exists (bool) and "
        "resolved_via (\"package_resource\" or \"search\"), which reports how the "
        "answer was established — releases without a package object resource "
        "(e.g. SAP_BASIS 7.40) are resolved through the repository information "
        "system instead.",
        MakeSchema(
            {{"package_name", StringProp("Package name (e.g., ZTEST)")}},
            {"package_name"}),
        [&session](const nlohmann::json& params) {
            return HandlePackageExists(session, params);
        });

    registry.Register(
        "adt_discover",
        "Discover available ADT services and capabilities grouped by workspace. "
        "Returns workspace-grouped service list and feature flags (abapGit, packages, activation).",
        MakeSchema(
            {{"workspace", StringProp("Filter by workspace name (e.g., \"Sources\")")}},
            nlohmann::json::array()),
        [&session](const nlohmann::json& params) {
            return HandleDiscover(session, params);
        });

    // === Mutating tools ===

    registry.Register(
        "adt_lock",
        "Lock an ABAP object for editing and return a lock handle. Pass that "
        "handle to adt_write_source and then to adt_unlock. The handle lives "
        "only as long as this server process and the SAP session behind it: it "
        "does not survive a restart, and SAP may drop it after a period of "
        "inactivity. A handle that is no longer valid comes back as a tool "
        "error saying so — recover by locking again, not by retrying the write. "
        "Lock late and unlock promptly; while the lock is held nobody else can "
        "edit the object.",
        MakeSchema(
            {{"uri", StringProp("Object URI to lock")}},
            {"uri"}),
        [&session](const nlohmann::json& params) {
            return HandleLock(session, params);
        });

    registry.Register(
        "adt_unlock",
        "Unlock a previously locked ABAP object.",
        MakeSchema(
            {{"uri", StringProp("Object URI to unlock")},
             {"lock_handle", StringProp("Lock handle from adt_lock")}},
            {"uri", "lock_handle"}),
        [&session](const nlohmann::json& params) {
            return HandleUnlock(session, params);
        });

    registry.Register(
        "adt_write_source",
        "Write source code to an ABAP object. "
        "Automatically handles lock/unlock cycle unless lock_handle is provided. "
        "Provide complete source, not a diff.",
        MakeSchema(
            {{"uri", StringProp("Object name, object URI or source URI (e.g. ZCL_TEST or /sap/bc/adt/oo/classes/zcl_test/source/main)")},
             {"source", StringProp("Complete ABAP source code to write")},
             {"lock_handle", StringProp("Lock handle (skips auto-lock if provided)")},
             {"transport", StringProp("Transport request number")}},
            {"uri", "source"}),
        [&session](const nlohmann::json& params) {
            return HandleWriteSource(session, params);
        });

    registry.Register(
        "adt_create_object",
        "Create an ABAP object, including RAP BDEF/BDO, SRVD/SRV and SRVB/SVB.",
        MakeSchema(
            {{"object_type", StringProp("Object type (e.g., CLAS/OC, PROG/P)")},
             {"name", StringProp("Object name (e.g., ZCL_MY_CLASS)")},
             {"package_name", StringProp("Target package")},
             {"binding_type", StringProp("SRVB/SVB: required binding type, e.g. ODATA")},
             {"binding_version", StringProp("SRVB/SVB: required binding version, e.g. V2 or V4")},
             {"binding_category", StringProp("SRVB/SVB: required SAP binding category (0 or 1)")},
             {"service_definition", StringProp("SRVB/SVB: required service definition name")},
             {"description", StringProp("Object description")},
             {"transport", StringProp("Transport request number")}},
            {"object_type", "name", "package_name"}),
        [&session](const nlohmann::json& params) {
            return HandleCreateObject(session, params);
        });

    registry.Register(
        "adt_delete_object",
        "Delete an ABAP object. "
        "Automatically handles lock/unlock unless lock_handle is provided.",
        MakeSchema(
            {{"uri", StringProp("Object URI to delete")},
             {"lock_handle", StringProp("Lock handle (skips auto-lock if provided)")},
             {"transport", StringProp("Transport request number")}},
            {"uri"}),
        [&session](const nlohmann::json& params) {
            return HandleDeleteObject(session, params);
        });

    registry.Register(
        "adt_create_transport",
        "Create a new transport request.",
        MakeSchema(
            {{"description", StringProp("Transport description")},
             {"target_package", StringProp("Target package")}},
            {"description", "target_package"}),
        [&session](const nlohmann::json& params) {
            return HandleCreateTransport(session, params);
        });

    registry.Register(
        "adt_release_transport",
        "Release a transport request for import - cannot be undone; review it "
        "with adt_show_transport first. The logon user's open tasks are released "
        "first (released_tasks); another user's open task stops it before "
        "anything is released.",
        MakeSchema(
            {{"transport_number", StringProp("Transport number (e.g., NPLK900001)")}},
            {"transport_number"}),
        [&session](const nlohmann::json& params) {
            return HandleReleaseTransport(session, params);
        });

    registry.Register(
        "adt_activate",
        "Activate an inactive ABAP object after writing source code. "
        "Optionally provide type and name for more reliable activation. "
        "Pass uris instead of uri to activate several objects in one request - "
        "SAP activates some only together and then names them (failed > 0).",
        MakeSchema(
            {{"uri", StringProp("Object name or URI (e.g. ZCL_MY_CLASS)")},
             {"uris", {{"type", "array"},
                       {"items", {{"type", "string"}}},
                       {"description", "Several object names or URIs, activated in one request "
                                       "(instead of uri)"}}},
             {"type", StringProp("Object type (e.g., CLAS/OC)")},
             {"name", StringProp("Object name (e.g., ZCL_MY_CLASS)")}},
            nlohmann::json::array()),
        [&session](const nlohmann::json& params) {
            return HandleActivateObject(session, params);
        });

    registry.Register(
        "adt_publish_service",
        "Publish the OData service of an activated service binding (SRVB), as ADT's "
        "Publish button does; a V2 service then answers at /sap/opu/odata/sap/<binding>. "
        "Returns SAP's severity, short_text and long_text; ok is false when the "
        "severity is not OK.",
        MakeSchema(
            {{"binding", StringProp("Service binding name, e.g. ZUI_TRAVEL_O2")},
             {"service_version", StringProp("Service version (default: 0001)")},
             {"odata", StringProp("OData version of the binding: v2 (default) or v4")}},
            {"binding"}),
        [&session](const nlohmann::json& params) {
            return HandleServicePublishJob(session, params, ServicePublishAction::Publish);
        });

    registry.Register(
        "adt_unpublish_service",
        "Unpublish the OData service of a service binding (SRVB); the binding stays. "
        "Returns SAP's severity, short_text and long_text; ok is false when the "
        "severity is not OK.",
        MakeSchema(
            {{"binding", StringProp("Service binding name, e.g. ZUI_TRAVEL_O2")},
             {"service_version", StringProp("Service version (default: 0001)")},
             {"odata", StringProp("OData version of the binding: v2 (default) or v4")}},
            {"binding"}),
        [&session](const nlohmann::json& params) {
            return HandleServicePublishJob(session, params, ServicePublishAction::Unpublish);
        });

    // Every adt_* tool refuses arguments it does not know or cannot read,
    // rather than running without them.
    for (const auto& schema : std::vector<ToolSchema>(registry.Tools())) {
        if (ToolRegistry::FamilyOf(schema.name) != "adt") continue;
        registry.Wrap(schema.name, [&schema](ToolHandler handler) -> ToolHandler {
            return [name = schema.name, input = schema.input_schema,
                    handler = std::move(handler)](const nlohmann::json& params) {
                const auto problem = CheckArguments(input, params);
                if (!problem.empty()) {
                    return MakeValidationResult(name, problem, "Nothing was done.");
                }
                nlohmann::json given = params;
                for (const auto& [key, value] : params.items()) {
                    if (value.is_null()) given.erase(key);
                }
                return handler(given);
            };
        });
    }

    // === BW Modeling tools ===

    registry.Register(
        "bw_discover",
        "List available BW Modeling services. Returns scheme/term pairs and URIs "
        "for all BW endpoints the system supports.",
        MakeSchema({}, {}),
        [&session](const nlohmann::json&) -> ToolResult {
            auto result = BwDiscover(session);
            if (result.IsErr()) return MakeErrorResult(result.Error());
            nlohmann::json j = nlohmann::json::array();
            for (const auto& s : result.Value().services) {
                j.push_back({{"scheme", s.scheme},
                             {"term", s.term},
                             {"href", s.href},
                             {"content_type", s.content_type}});
            }
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_search",
        "Search the BW repository for modeling objects (ADSO, IOBJ, HCPR, TRFN, etc.). "
        "Use wildcards (*). Returns object names, types, statuses, and URIs.",
        MakeSchema(
            {{"query", StringProp("Search pattern with wildcards (e.g., Z*, *SALES*)")},
             {"object_type", StringProp("Filter by type: ADSO, HCPR, IOBJ, TRFN, DTPA, RSDS")},
             {"object_sub_type", StringProp("Filter by subtype (e.g., REP, SOB, RKF)")},
             {"max_results", IntProp("Maximum results (default: 100)")},
             {"status", StringProp("Filter by status: active, inactive, off, productive")},
             {"changed_by", StringProp("Filter by last changed user")},
             {"changed_on_from", StringProp("Changed on or after date (YYYY-MM-DD)")},
             {"changed_on_to", StringProp("Changed on or before date (YYYY-MM-DD)")},
             {"created_by", StringProp("Filter by creator")},
             {"created_on_from", StringProp("Created on or after date (YYYY-MM-DD)")},
             {"created_on_to", StringProp("Created on or before date (YYYY-MM-DD)")},
             {"depends_on_name", StringProp("Objects that use this HANA object; for BW objects use bw_xref")},
             {"depends_on_type", StringProp("HAOB (HANA object), the only type the BW search supports")},
             {"search_in_description", {{"type", "boolean"},
                                         {"description", "Also search in descriptions"}}}},
            {"query"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto query = RequireString(params, "query", err);
            if (!query) return err;

            BwSearchOptions opts;
            opts.query = *query;
            opts.max_results = OptInt(params, "max_results", 100);
            auto obj_type = OptString(params, "object_type");
            if (!obj_type.empty()) opts.object_type = obj_type;
            auto sub_type = OptString(params, "object_sub_type");
            if (!sub_type.empty()) opts.object_sub_type = sub_type;
            auto status = OptString(params, "status");
            if (!status.empty()) opts.object_status = status;
            auto changed_by = OptString(params, "changed_by");
            if (!changed_by.empty()) opts.changed_by = changed_by;
            auto changed_from = OptString(params, "changed_on_from");
            if (!changed_from.empty()) opts.changed_on_from = changed_from;
            auto changed_to = OptString(params, "changed_on_to");
            if (!changed_to.empty()) opts.changed_on_to = changed_to;
            auto created_by = OptString(params, "created_by");
            if (!created_by.empty()) opts.created_by = created_by;
            auto created_from = OptString(params, "created_on_from");
            if (!created_from.empty()) opts.created_on_from = created_from;
            auto created_to = OptString(params, "created_on_to");
            if (!created_to.empty()) opts.created_on_to = created_to;
            auto dep_name = OptString(params, "depends_on_name");
            if (!dep_name.empty()) opts.depends_on_name = dep_name;
            auto dep_type = OptString(params, "depends_on_type");
            if (!dep_type.empty()) opts.depends_on_type = dep_type;
            if (params.contains("search_in_description") &&
                params["search_in_description"].is_boolean() &&
                params["search_in_description"].get<bool>()) {
                opts.search_in_description = true;
            }

            const auto filters = BwPrepareSearchFilters(opts);
            if (filters.IsErr()) return MakeErrorResult(filters.Error());

            auto result = BwSearchObjectsDetailed(session, opts);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            nlohmann::json j = nlohmann::json::array();
            for (const auto& r : result.Value().results) {
                nlohmann::json obj = {{"name", r.name},
                                      {"type", r.type},
                                      {"description", r.description},
                                      {"version", r.version},
                                      {"status", r.status},
                                      {"uri", r.uri}};
                if (!r.technical_name.empty()) obj["technical_name"] = r.technical_name;
                if (!r.last_changed.empty()) obj["last_changed"] = r.last_changed;
                j.push_back(std::move(obj));
            }
            if (result.Value().feed_incomplete) {
                return WithWarning(MakeOkResult(j),
                                   "there are more objects than the " +
                                       std::to_string(j.size()) +
                                       " returned; raise max_results or narrow the search");
            }
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_read_object",
        "Read a BW object definition. Returns metadata including name, type, "
        "description, status, package. Use version='m' for inactive version. "
        "Pass uri (from bw_search results) to read objects whose type doesn't "
        "map directly to a REST path segment.",
        MakeSchema(
            {{"object_type", StringProp("Object type code (ADSO, IOBJ, TRFN, etc.). Used for content negotiation.")},
             {"object_name", StringProp("Object name")},
             {"version", StringProp("Version: a (active, default), m (modified), d (delivery)")},
             {"source_system", StringProp("Source system; required for a DataSource (RSDS)")},
             {"with_routine_source", BoolProp("TRFN: also fetch the ABAP source of the routines")},
             {"uri", StringProp("Direct URI from search results (overrides type/name path construction)")}},
            {}),
        [&session](const nlohmann::json& params) -> ToolResult {
            auto uri_val = OptString(params, "uri");
            bool has_uri = !uri_val.empty();

            BwReadOptions opts;
            opts.object_type = OptString(params, "object_type");
            opts.object_name = OptString(params, "object_name");

            if (!has_uri && (opts.object_type.empty() || opts.object_name.empty())) {
                return MakeParamError("Either 'uri' or both 'object_type' and 'object_name' are required");
            }

            opts.version = OptString(params, "version", "a");
            const auto source_system = OptString(params, "source_system");
            if (!source_system.empty()) opts.source_system = source_system;
            if (has_uri) {
                opts.uri = uri_val;
            }

            // Resolve content type from discovery (best-effort)
            if (!opts.object_type.empty()) {
                auto disc = BwDiscover(session);
                if (disc.IsOk()) {
                    auto ct = BwResolveContentType(disc.Value(), opts.object_type);
                    if (!ct.empty()) {
                        opts.content_type = ct;
                    }
                }
            }

            auto result = BwReadObject(session, opts);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            const auto& meta = result.Value();
            nlohmann::json j;
            j["name"] = meta.name;
            j["type"] = meta.type;
            j["description"] = meta.description;
            j["version"] = meta.version;
            j["status"] = meta.status;
            j["package"] = meta.package_name;
            j["last_changed_by"] = meta.last_changed_by;
            j["last_changed_at"] = meta.last_changed_at;
            if (!meta.sub_type.empty()) j["sub_type"] = meta.sub_type;
            if (!meta.long_description.empty()) j["long_description"] = meta.long_description;
            if (!meta.short_description.empty()) j["short_description"] = meta.short_description;
            if (!meta.content_state.empty()) j["content_state"] = meta.content_state;
            if (!meta.info_area.empty()) j["info_area"] = meta.info_area;
            if (!meta.responsible.empty()) j["responsible"] = meta.responsible;
            if (!meta.created_at.empty()) j["created_at"] = meta.created_at;
            if (!meta.language.empty()) j["language"] = meta.language;
            if (!meta.media_type.empty()) j["media_type"] = meta.media_type;
            BwStructuredOptions structured_options;
            structured_options.object_type = opts.object_type;
            structured_options.source_system = source_system;
            structured_options.routine_source = OptBool(params, "with_routine_source");
            const auto structured =
                BwReadStructuredDefinition(session, meta, structured_options);
            if (!structured.key.empty()) j[structured.key] = structured.json;
            if (!structured.warnings.empty()) j["warnings"] = structured.warnings;
            if (!meta.properties.empty()) {
                nlohmann::json props = nlohmann::json::object();
                for (const auto& kv : meta.properties) {
                    props[kv.first] = kv.second;
                }
                j["properties"] = props;
            }
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_create_object",
        "Create a BW object. Depending on object type you may provide copy-from parameters or XML content.",
        MakeSchema(
            {{"object_type", StringProp("Object type (ADSO, IOBJ, etc.)")},
             {"object_name", StringProp("Object name")},
             {"package_name", StringProp("Package name")},
             {"copy_from_name", StringProp("Copy source object name")},
             {"copy_from_type", StringProp("Copy source object type")},
             {"content", StringProp("Optional XML payload")}},
            {"object_type", "object_name"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto obj_type = RequireString(params, "object_type", err);
            if (!obj_type) return err;
            auto obj_name = RequireString(params, "object_name", err);
            if (!obj_name) return err;

            BwCreateOptions opts;
            opts.object_type = *obj_type;
            opts.object_name = *obj_name;
            auto package_name = OptString(params, "package_name");
            if (!package_name.empty()) opts.package_name = package_name;
            auto copy_from_name = OptString(params, "copy_from_name");
            if (!copy_from_name.empty()) opts.copy_from_name = copy_from_name;
            auto copy_from_type = OptString(params, "copy_from_type");
            if (!copy_from_type.empty()) opts.copy_from_type = copy_from_type;
            auto content = OptString(params, "content");
            if (!content.empty()) opts.content = content;

            // Resolve the media type from discovery (best-effort) so a system
            // advertising a different version wins over the built-in default.
            auto disc = BwDiscover(session);
            if (disc.IsOk()) {
                auto ct = BwResolveContentType(disc.Value(), opts.object_type);
                if (!ct.empty()) opts.content_type = ct;
            }

            auto result = BwCreateObject(session, opts);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            nlohmann::json j;
            j["uri"] = result.Value().uri;
            j["http_status"] = result.Value().http_status;
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_lock_object",
        "Lock a BW object for editing and return a lock handle plus transport "
        "info. Pass the handle to bw_save_object or bw_delete_object, then "
        "release it with bw_unlock_object. The handle lives only as long as "
        "this server process and its SAP session; it does not survive a "
        "restart. A stale handle comes back as a tool error — lock again "
        "rather than retrying the write. Note the lock belongs to the SAP "
        "user, so an abandoned one blocks the next attempt until it is "
        "released.",
        MakeSchema(
            {{"object_type", StringProp("Object type (ADSO, IOBJ, etc.)")},
             {"object_name", StringProp("Object name")},
             {"activity", StringProp("Activity: CHAN (default), DELE, MAIN")}},
            {"object_type", "object_name"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto obj_type = RequireString(params, "object_type", err);
            if (!obj_type) return err;
            auto obj_name = RequireString(params, "object_name", err);
            if (!obj_name) return err;
            auto activity = OptString(params, "activity", "CHAN");

            session.SetStateful(true);
            BwLockOptions opts;
            opts.object_type = *obj_type;
            opts.object_name = *obj_name;
            opts.activity = activity;
            opts.content_type = BwObjectMediaType(session, *obj_type);
            auto result = BwLockObject(session, opts);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            const auto& lock = result.Value();
            nlohmann::json j;
            j["lock_handle"] = lock.lock_handle;
            j["transport"] = lock.transport_number;
            j["timestamp"] = lock.timestamp;
            j["package"] = lock.package_name;
            j["is_local"] = lock.is_local;
            if (!lock.transport_text.empty()) j["transport_text"] = lock.transport_text;
            if (!lock.transport_owner.empty()) j["transport_owner"] = lock.transport_owner;
            if (!lock.foreign_object_locks.empty()) {
                j["foreign_object_locks"] = lock.foreign_object_locks;
            }
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_unlock_object",
        "Release a lock on a BW object.",
        MakeSchema(
            {{"object_type", StringProp("Object type")},
             {"object_name", StringProp("Object name")}},
            {"object_type", "object_name"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto obj_type = RequireString(params, "object_type", err);
            if (!obj_type) return err;
            auto obj_name = RequireString(params, "object_name", err);
            if (!obj_name) return err;

            auto result = BwUnlockObject(session, *obj_type, *obj_name,
                                         BwObjectMediaType(session, *obj_type));
            if (result.IsErr()) return MakeErrorResult(result.Error());

            return MakeOkResult({{"status", "unlocked"}});
        });

    registry.Register(
        "bw_save_object",
        "Save a modified BW object. Requires prior lock.",
        MakeSchema(
            {{"object_type", StringProp("Object type")},
             {"object_name", StringProp("Object name")},
             {"content", StringProp("Modified XML content")},
             {"lock_handle", StringProp("Lock handle from bw_lock_object")},
             {"transport", StringProp("Transport request number")}},
            {"object_type", "object_name", "content", "lock_handle"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto obj_type = RequireString(params, "object_type", err);
            if (!obj_type) return err;
            auto obj_name = RequireString(params, "object_name", err);
            if (!obj_name) return err;
            auto content = RequireString(params, "content", err);
            if (!content) return err;
            auto handle = RequireString(params, "lock_handle", err);
            if (!handle) return err;

            BwSaveOptions opts;
            opts.object_type = *obj_type;
            opts.object_name = *obj_name;
            opts.content = *content;
            opts.lock_handle = *handle;
            opts.transport = OptString(params, "transport");
            opts.content_type = BwObjectMediaType(session, *obj_type);

            auto result = BwSaveObject(session, opts);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            return MakeOkResult({{"status", "saved"}});
        });

    registry.Register(
        "bw_delete_object",
        "Delete a BW object. Requires lock handle.",
        MakeSchema(
            {{"object_type", StringProp("Object type")},
             {"object_name", StringProp("Object name")},
             {"lock_handle", StringProp("Lock handle")},
             {"transport", StringProp("Transport request number")}},
            {"object_type", "object_name", "lock_handle"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto obj_type = RequireString(params, "object_type", err);
            if (!obj_type) return err;
            auto obj_name = RequireString(params, "object_name", err);
            if (!obj_name) return err;
            auto handle = RequireString(params, "lock_handle", err);
            if (!handle) return err;

            BwDeleteOptions opts;
            opts.object_type = *obj_type;
            opts.object_name = *obj_name;
            opts.lock_handle = *handle;
            opts.transport = OptString(params, "transport");
            opts.content_type = BwObjectMediaType(session, *obj_type);
            auto result = BwDeleteObject(session, opts);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            return MakeOkResult({{"status", "deleted"}});
        });

    registry.Register(
        "bw_activate",
        "Activate BW objects. Supports validate (pre-check), simulate (dry run), "
        "and background modes. Can activate multiple objects at once.",
        MakeSchema(
            {{"objects", {{"type", "array"},
                          {"items", {{"type", "object"},
                                     {"properties", {{"name", StringProp("Object name")},
                                                     {"type", StringProp("Object type")}}},
                                     {"required", nlohmann::json::array({"name", "type"})}}},
                          {"description", "List of objects to activate"}}},
             {"mode", StringProp("Mode: activate (default), validate, simulate, background")},
             {"force", {{"type", "boolean"}, {"description", "Force activation with warnings"}}},
             {"transport", StringProp("Transport request number")}},
            {"objects"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            if (!params.contains("objects") || !params["objects"].is_array()) {
                return MakeParamError("Missing required parameter: objects");
            }

            BwActivateOptions opts;
            for (const auto& obj : params["objects"]) {
                BwActivationObject ao;
                ao.name = obj.value("name", "");
                ao.type = obj.value("type", "");
                if (ao.name.empty() || ao.type.empty()) continue;
                ao.uri = BwObjectPath(ao.type, ao.name, "m");
                opts.objects.push_back(std::move(ao));
            }

            auto mode = OptString(params, "mode", "activate");
            if (mode == "validate") opts.mode = BwActivationMode::Validate;
            else if (mode == "simulate") opts.mode = BwActivationMode::Simulate;
            else if (mode == "background") opts.mode = BwActivationMode::Background;
            else if (mode != "activate") {
                return MakeParamError(
                    "Unknown mode '" + mode +
                    "': use activate, validate, simulate or background");
            }

            if (params.contains("force") && params["force"].is_boolean()) {
                opts.force = params["force"].get<bool>();
            }
            auto transport = OptString(params, "transport");
            if (!transport.empty()) opts.transport = transport;

            auto result = BwActivateObjects(session, opts);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            const auto& act = result.Value();
            nlohmann::json j;
            j["success"] = act.success;
            j["mode"] = mode;
            if (!act.job_guid.empty()) j["job_guid"] = act.job_guid;
            nlohmann::json msgs = nlohmann::json::array();
            for (const auto& m : act.messages) {
                msgs.push_back({{"severity", m.severity},
                                {"text", m.text},
                                {"object_name", m.object_name},
                                {"object_type", m.object_type}});
            }
            j["messages"] = msgs;
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_transport_check",
        "Check BW transport state. Shows changeability, transport requests, "
        "and object lock states.",
        MakeSchema(
            {{"own_only", {{"type", "boolean"},
                           {"description", "Show only own transport requests"}}}},
            {}),
        [&session](const nlohmann::json& params) -> ToolResult {
            bool own_only = params.contains("own_only") &&
                            params["own_only"].is_boolean() &&
                            params["own_only"].get<bool>();

            auto result = BwTransportCheck(session, own_only);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            const auto& tr = result.Value();
            nlohmann::json j;
            j["writing_enabled"] = tr.writing_enabled;
            j["writing_enabled_known"] = tr.writing_enabled_known;

            nlohmann::json reqs = nlohmann::json::array();
            for (const auto& r : tr.requests) {
                nlohmann::json rj;
                rj["number"] = r.number;
                rj["function_type"] = r.function_type;
                rj["status"] = r.status;
                rj["description"] = r.description;
                nlohmann::json tasks = nlohmann::json::array();
                for (const auto& t : r.tasks) {
                    tasks.push_back({{"number", t.number},
                                     {"function_type", t.function_type},
                                     {"status", t.status},
                                     {"owner", t.owner}});
                }
                rj["tasks"] = tasks;
                reqs.push_back(std::move(rj));
            }
            j["requests"] = reqs;

            nlohmann::json objs = nlohmann::json::array();
            for (const auto& o : tr.objects) {
                nlohmann::json oj = {{"name", o.name},
                                     {"type", o.type},
                                     {"operation", o.operation},
                                     {"lock_request", o.lock_request}};
                if (!o.uri.empty()) oj["uri"] = o.uri;
                if (!o.tadir_status.empty()) oj["tadir_status"] = o.tadir_status;
                objs.push_back(std::move(oj));
            }
            if (!objs.empty()) j["objects"] = objs;

            nlohmann::json chgs = nlohmann::json::array();
            for (const auto& c : tr.changeability) {
                chgs.push_back({{"tlogo", c.tlogo},
                                {"transportable", c.transportable},
                                {"changeable", c.changeable}});
            }
            if (!chgs.empty()) j["changeability"] = chgs;

            if (!tr.messages.empty()) {
                j["messages"] = tr.messages;
            }
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_transport_write",
        "Write a BW object to a transport request.",
        MakeSchema(
            {{"object_type", StringProp("Object type")},
             {"object_name", StringProp("Object name")},
             {"transport", StringProp("Transport request number")},
             {"package", StringProp("Package name")}},
            {"object_type", "object_name", "transport"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto obj_type = RequireString(params, "object_type", err);
            if (!obj_type) return err;
            auto obj_name = RequireString(params, "object_name", err);
            if (!obj_name) return err;
            auto transport = RequireString(params, "transport", err);
            if (!transport) return err;

            BwTransportWriteOptions opts;
            opts.object_type = *obj_type;
            opts.object_name = *obj_name;
            opts.transport = *transport;
            opts.package_name = OptString(params, "package");

            auto result = BwTransportWrite(session, opts);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            const auto& wr = result.Value();
            nlohmann::json j;
            j["success"] = wr.success;
            j["messages"] = wr.messages;
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_job_status",
        "Get status of a BW background job. Status values: N (new), R (running), "
        "E (error), W (warning), S (success). The job GUID comes from the "
        "operation that started the job and stays valid until the job is "
        "cleaned up with bw_job_cleanup or the system discards it; an unknown "
        "GUID comes back as a tool error rather than a status. Poll every few "
        "seconds — activations and long checks take minutes, not "
        "milliseconds.",
        MakeSchema(
            {{"job_guid", StringProp("25-character job GUID")}},
            {"job_guid"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto guid = RequireString(params, "job_guid", err);
            if (!guid) return err;

            auto result = BwGetJobStatus(session, *guid);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            const auto& st = result.Value();
            nlohmann::json j;
            j["guid"] = st.guid;
            j["status"] = st.status;
            j["job_type"] = st.job_type;
            j["description"] = st.description;
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_job_restart",
        "Restart a failed BW background job. Job must be in error state (status E).",
        MakeSchema(
            {{"job_guid", StringProp("25-character job GUID")}},
            {"job_guid"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto guid = RequireString(params, "job_guid", err);
            if (!guid) return err;

            auto result = BwRestartJob(session, *guid);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            nlohmann::json j;
            j["status"] = "restarted";
            j["guid"] = *guid;
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_job_cleanup",
        "Cleanup resources of a completed or failed BW background job. "
        "Removes temporary data, logs, and artifacts.",
        MakeSchema(
            {{"job_guid", StringProp("25-character job GUID")}},
            {"job_guid"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto guid = RequireString(params, "job_guid", err);
            if (!guid) return err;

            auto result = BwCleanupJob(session, *guid);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            nlohmann::json j;
            j["status"] = "cleaned_up";
            j["guid"] = *guid;
            return MakeOkResult(j);
        });

    // === Lock monitoring tools ===

    registry.Register(
        "bw_list_locks",
        "List active BW object locks. Shows who has locked which objects. "
        "Useful for diagnosing lock conflicts.",
        MakeSchema(
            {{"user", StringProp("Filter by lock owner user")},
             {"search", StringProp("Search pattern for object names")},
             {"max_results", IntProp("Maximum results (default: 100)")}},
            {}),
        [&session](const nlohmann::json& params) -> ToolResult {
            BwListLocksOptions opts;
            auto user = OptString(params, "user");
            if (!user.empty()) opts.user = user;
            auto search = OptString(params, "search");
            if (!search.empty()) opts.search = search;
            opts.max_results = OptInt(params, "max_results", 100);

            auto result = BwListLocks(session, opts);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            nlohmann::json j = nlohmann::json::array();
            for (const auto& l : result.Value()) {
                nlohmann::json lj = {{"user", l.user},
                                     {"client", l.client},
                                     {"mode", l.mode},
                                     {"object", l.object},
                                     {"table_name", l.table_name},
                                     {"timestamp", l.timestamp},
                                     {"arg", l.arg},
                                     {"owner1", l.owner1},
                                     {"owner2", l.owner2}};
                if (!l.table_desc.empty()) lj["table_desc"] = l.table_desc;
                if (l.upd_count != 0) lj["upd_count"] = l.upd_count;
                if (l.dia_count != 0) lj["dia_count"] = l.dia_count;
                j.push_back(std::move(lj));
            }
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_delete_lock",
        "Delete a stuck BW object lock (admin operation). Use values from "
        "bw_list_locks output to identify the lock to delete.",
        MakeSchema(
            {{"user", StringProp("Lock owner user")},
             {"table_name", StringProp("Table name from lock entry (e.g., RSBWOBJ_ENQUEUE)")},
             {"arg", StringProp("Base64-encoded argument from lock entry")},
             {"lock_mode", StringProp("Lock mode (default: E)")},
             {"scope", StringProp("Lock scope (default: 1)")},
             {"owner1", StringProp("Base64-encoded owner1 from lock entry")},
             {"owner2", StringProp("Base64-encoded owner2 from lock entry")}},
            {"user", "table_name", "arg"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto user = RequireString(params, "user", err);
            if (!user) return err;
            auto table_name = RequireString(params, "table_name", err);
            if (!table_name) return err;
            auto arg = RequireString(params, "arg", err);
            if (!arg) return err;

            BwDeleteLockOptions opts;
            opts.user = *user;
            opts.table_name = *table_name;
            opts.arg = *arg;
            opts.lock_mode = OptString(params, "lock_mode", "E");
            opts.scope = OptString(params, "scope", "1");
            opts.owner1 = OptString(params, "owner1");
            opts.owner2 = OptString(params, "owner2");

            auto result = BwDeleteLock(session, opts);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            nlohmann::json j;
            j["status"] = "deleted";
            j["user"] = *user;
            return MakeOkResult(j);
        });

    // === System info tools ===

    registry.Register(
        "bw_dbinfo",
        "Get HANA database connection info (host, port, schema, database type).",
        MakeSchema({}, {}),
        [&session](const nlohmann::json&) -> ToolResult {
            auto result = BwGetDbInfo(session);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            const auto& info = result.Value();
            nlohmann::json j;
            j["host"] = info.host;
            j["port"] = info.port;
            j["schema"] = info.schema;
            j["database_type"] = info.database_type;
            if (!info.database_name.empty()) j["database_name"] = info.database_name;
            if (!info.instance.empty()) j["instance"] = info.instance;
            if (!info.user.empty()) j["user"] = info.user;
            if (!info.version.empty()) j["version"] = info.version;
            if (!info.patchlevel.empty()) j["patchlevel"] = info.patchlevel;
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_sysinfo",
        "Get BW system properties (system configuration key-value pairs).",
        MakeSchema({}, {}),
        [&session](const nlohmann::json&) -> ToolResult {
            auto result = BwGetSystemInfo(session);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            nlohmann::json j = nlohmann::json::array();
            for (const auto& p : result.Value()) {
                j.push_back({{"key", p.key},
                             {"value", p.value},
                             {"description", p.description}});
            }
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_changeability",
        "Get per-TLOGO changeability and transport settings. Shows which BW object "
        "types can be modified and whether they require transport requests.",
        MakeSchema({}, {}),
        [&session](const nlohmann::json&) -> ToolResult {
            auto result = BwGetChangeability(session);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            nlohmann::json j = nlohmann::json::array();
            for (const auto& e : result.Value()) {
                j.push_back({{"object_type", e.object_type},
                             {"changeable", e.changeable},
                             {"transportable", e.transportable},
                             {"description", e.description}});
            }
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_adturi",
        "Get BW-to-ADT URI mappings. Shows how BW modeling URIs map to "
        "standard ADT URIs for cross-navigation.",
        MakeSchema({}, {}),
        [&session](const nlohmann::json&) -> ToolResult {
            auto result = BwGetAdtUriMappings(session);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            nlohmann::json j = nlohmann::json::array();
            for (const auto& m : result.Value()) {
                j.push_back({{"bw_type", m.bw_type},
                             {"adt_type", m.adt_type},
                             {"bw_uri_template", m.bw_uri_template},
                             {"adt_uri_template", m.adt_uri_template}});
            }
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_xref",
        "Get cross-references (dependencies) for a BW object. Shows which objects "
        "use or are used by the specified object. Useful for impact analysis and "
        "data lineage exploration.",
        MakeSchema(
            {{"object_type", StringProp("Object type (ADSO, IOBJ, TRFN, DTPA, etc.)")},
             {"object_name", StringProp("Object name")},
             {"object_version", StringProp("Version: A (active), M (modified)")},
             {"association", StringProp("Filter by association code (001=Used by, 002=Uses, 003=Depends on)")},
             {"associated_object_type", StringProp("Filter by related type (IOBJ, ADSO, etc.)")},
             {"max_results", IntProp("Maximum number of results to return")}},
            {"object_type", "object_name"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto obj_type = RequireString(params, "object_type", err);
            if (!obj_type) return err;
            auto obj_name = RequireString(params, "object_name", err);
            if (!obj_name) return err;

            BwXrefOptions opts;
            opts.object_type = *obj_type;
            opts.object_name = *obj_name;
            auto version = OptString(params, "object_version");
            if (!version.empty()) opts.object_version = version;
            auto assoc = OptString(params, "association");
            if (!assoc.empty()) opts.association = assoc;
            auto assoc_type = OptString(params, "associated_object_type");
            if (!assoc_type.empty()) opts.associated_object_type = assoc_type;
            opts.max_results = OptInt(params, "max_results", 0);

            auto result = BwGetXrefsDetailed(session, opts);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            nlohmann::json j = nlohmann::json::array();
            for (const auto& r : result.Value().entries) {
                j.push_back({{"name", r.name},
                             {"type", r.type},
                             {"association_type", r.association_type},
                             {"association_label", r.association_label},
                             {"version", r.version},
                             {"status", r.status},
                             {"description", r.description},
                             {"uri", r.uri}});
            }
            if (result.Value().feed_incomplete) {
                return WithWarning(MakeOkResult(j),
                                   "there are more references than the " +
                                       std::to_string(j.size()) +
                                       " returned; raise max_results");
            }
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_nodes",
        "Get child node structure of a BW object. Lists component objects "
        "(transformations, DTPs, etc.) belonging to the specified object.",
        MakeSchema(
            {{"object_type", StringProp("Object type (ADSO, IOBJ, etc.)")},
             {"object_name", StringProp("Object name")},
             {"datasource", {{"type", "boolean"},
                              {"description", "Use DataSource structure path"}}},
             {"child_name", StringProp("Filter by child name")},
             {"child_type", StringProp("Filter by child type")}},
            {"object_type", "object_name"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto obj_type = RequireString(params, "object_type", err);
            if (!obj_type) return err;
            auto obj_name = RequireString(params, "object_name", err);
            if (!obj_name) return err;

            BwNodesOptions opts;
            opts.object_type = *obj_type;
            opts.object_name = *obj_name;
            opts.datasource = params.contains("datasource") &&
                              params["datasource"].is_boolean() &&
                              params["datasource"].get<bool>();
            auto child_name = OptString(params, "child_name");
            if (!child_name.empty()) opts.child_name = child_name;
            auto child_type = OptString(params, "child_type");
            if (!child_type.empty()) opts.child_type = child_type;

            auto result = BwGetNodes(session, opts);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            nlohmann::json j = nlohmann::json::array();
            for (const auto& r : result.Value()) {
                j.push_back({{"name", r.name},
                             {"type", r.type},
                             {"subtype", r.subtype},
                             {"description", r.description},
                             {"version", r.version},
                             {"status", r.status},
                             {"uri", r.uri}});
            }
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_search_metadata",
        "Get BW search metadata definitions (filters, fields, and search domains).",
        MakeSchema({}, {}),
        [&session](const nlohmann::json&) -> ToolResult {
            auto result = BwGetSearchMetadata(session);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            nlohmann::json j = nlohmann::json::array();
            for (const auto& e : result.Value()) {
                j.push_back({{"name", e.name},
                             {"value", e.value},
                             {"description", e.description},
                             {"category", e.category}});
            }
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_list_favorites",
        "List BW backend favorites entries.",
        MakeSchema({}, {}),
        [&session](const nlohmann::json&) -> ToolResult {
            auto result = BwListBackendFavorites(session);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            nlohmann::json j = nlohmann::json::array();
            for (const auto& f : result.Value()) {
                j.push_back({{"name", f.name},
                             {"type", f.type},
                             {"description", f.description},
                             {"uri", f.uri}});
            }
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_clear_favorites",
        "Delete all BW backend favorites.",
        MakeSchema({}, {}),
        [&session](const nlohmann::json&) -> ToolResult {
            auto result = BwDeleteAllBackendFavorites(session);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            nlohmann::json j;
            j["status"] = "cleared";
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_nodepath",
        "Resolve the repository node path for a BW object URI.",
        MakeSchema(
            {{"object_uri", StringProp("BW object URI (for example /sap/bw/modeling/adso/ZSALES/a)")}},
            {"object_uri"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto object_uri = RequireString(params, "object_uri", err);
            if (!object_uri) return err;

            auto result = BwGetNodePath(session, *object_uri);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            nlohmann::json j = nlohmann::json::array();
            for (const auto& n : result.Value()) {
                j.push_back({{"name", n.name},
                             {"type", n.type},
                             {"uri", n.uri}});
            }
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_application_log",
        "Query BW repository application log entries.",
        MakeSchema(
            {{"username", StringProp("User who wrote the log (default: the logon user)")},
             {"start_timestamp", StringProp("Start of the time window, yyyyMMddHHmmss in UTC (default: 24 hours ago)")},
             {"end_timestamp", StringProp("End of the time window, yyyyMMddHHmmss in UTC (default: now)")}},
            {}),
        [&session](const nlohmann::json& params) -> ToolResult {
            BwApplicationLogOptions opts;
            auto username = OptString(params, "username");
            if (!username.empty()) opts.username = username;
            auto start = OptString(params, "start_timestamp");
            if (!start.empty()) opts.start_timestamp = start;
            auto end = OptString(params, "end_timestamp");
            if (!end.empty()) opts.end_timestamp = end;

            auto result = BwGetApplicationLog(session, opts);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            nlohmann::json j = nlohmann::json::array();
            for (const auto& e : result.Value()) {
                j.push_back({{"identifier", e.identifier},
                             {"user", e.user},
                             {"timestamp", e.timestamp},
                             {"severity", e.severity},
                             {"text", e.text}});
            }
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_message_text",
        "Resolve formatted BW message text for a message identifier and text type.",
        MakeSchema(
            {{"identifier", StringProp("Message identifier")},
             {"text_type", StringProp("Text type")},
             {"msgv1", StringProp("Message variable 1")},
             {"msgv2", StringProp("Message variable 2")},
             {"msgv3", StringProp("Message variable 3")},
             {"msgv4", StringProp("Message variable 4")}},
            {"identifier", "text_type"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto identifier = RequireString(params, "identifier", err);
            if (!identifier) return err;
            auto text_type = RequireString(params, "text_type", err);
            if (!text_type) return err;

            BwMessageTextOptions opts;
            opts.identifier = *identifier;
            opts.text_type = *text_type;
            auto msgv1 = OptString(params, "msgv1");
            if (!msgv1.empty()) opts.msgv1 = msgv1;
            auto msgv2 = OptString(params, "msgv2");
            if (!msgv2.empty()) opts.msgv2 = msgv2;
            auto msgv3 = OptString(params, "msgv3");
            if (!msgv3.empty()) opts.msgv3 = msgv3;
            auto msgv4 = OptString(params, "msgv4");
            if (!msgv4.empty()) opts.msgv4 = msgv4;

            auto result = BwGetMessageText(session, opts);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            const auto& msg = result.Value();
            nlohmann::json j;
            j["identifier"] = msg.identifier;
            j["text_type"] = msg.text_type;
            j["text"] = msg.text;
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_validate",
        "Run BW validation endpoint for an object.",
        MakeSchema(
            {{"object_type", StringProp("Object type")},
             {"object_name", StringProp("Object name")},
             {"action", StringProp("exists (default), new, standard_transport or is_plannable")}},
            {"object_type", "object_name"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto object_type = RequireString(params, "object_type", err);
            if (!object_type) return err;
            auto object_name = RequireString(params, "object_name", err);
            if (!object_name) return err;

            BwValidationOptions opts;
            opts.object_type = *object_type;
            opts.object_name = *object_name;
            // "validate" is not an action the backend accepts; leaving this
            // empty takes BwValidationOptions' default of "exists".
            opts.action = OptString(params, "action", "");

            auto result = BwValidateObject(session, opts);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            nlohmann::json j = nlohmann::json::array();
            for (const auto& m : result.Value()) {
                j.push_back({{"severity", m.severity},
                             {"text", m.text},
                             {"object_type", m.object_type},
                             {"object_name", m.object_name},
                             {"code", m.code}});
            }
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_move_requests",
        "List BW move request entries.",
        MakeSchema({}, {}),
        [&session](const nlohmann::json&) -> ToolResult {
            auto result = BwListMoveRequests(session);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            nlohmann::json j = nlohmann::json::array();
            for (const auto& e : result.Value()) {
                j.push_back({{"request", e.request},
                             {"owner", e.owner},
                             {"status", e.status},
                             {"description", e.description}});
            }
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_valuehelp",
        "Read BW value-help endpoints under /sap/bw/modeling/is/values/*.",
        MakeSchema(
            {{"domain", StringProp("Value-help domain (for example infoareas, infoobject)")},
             {"query", StringProp("Raw query string k=v&k2=v2")},
             {"max_rows", IntProp("Maximum rows")},
             {"pattern", StringProp("Pattern filter")},
             {"object_type", StringProp("Object type filter")},
             {"infoprovider", StringProp("InfoProvider filter")}},
            {"domain"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto domain = RequireString(params, "domain", err);
            if (!domain) return err;

            BwValueHelpOptions opts;
            opts.domain = *domain;
            auto query = OptString(params, "query");
            if (!query.empty()) opts.raw_query = query;
            if (params.contains("max_rows") && params["max_rows"].is_number_integer()) {
                opts.max_rows = params["max_rows"].get<int>();
            }
            auto pattern = OptString(params, "pattern");
            if (!pattern.empty()) opts.pattern = pattern;
            auto object_type = OptString(params, "object_type");
            if (!object_type.empty()) opts.object_type = object_type;
            auto infoprovider = OptString(params, "infoprovider");
            if (!infoprovider.empty()) opts.infoprovider = infoprovider;

            auto result = BwGetValueHelp(session, opts);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            nlohmann::json j = nlohmann::json::array();
            for (const auto& row : result.Value()) {
                nlohmann::json obj = nlohmann::json::object();
                for (const auto& [k, v] : row.fields) obj[k] = v;
                j.push_back(std::move(obj));
            }
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_virtualfolders",
        "Read BW virtual folders endpoint when available.",
        MakeSchema(
            {{"package_name", StringProp("Package filter")},
             {"object_type", StringProp("Object type filter")},
             {"user_name", StringProp("User filter")}},
            {}),
        [&session](const nlohmann::json& params) -> ToolResult {
            std::optional<std::string> package_name;
            std::optional<std::string> object_type;
            std::optional<std::string> user_name;
            auto p = OptString(params, "package_name");
            if (!p.empty()) package_name = p;
            auto t = OptString(params, "object_type");
            if (!t.empty()) object_type = t;
            auto u = OptString(params, "user_name");
            if (!u.empty()) user_name = u;

            auto result = BwGetVirtualFolders(session, package_name, object_type, user_name);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            nlohmann::json j = nlohmann::json::array();
            for (const auto& row : result.Value()) {
                nlohmann::json obj = nlohmann::json::object();
                for (const auto& [k, v] : row.fields) obj[k] = v;
                j.push_back(std::move(obj));
            }
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_datavolumes",
        "Read BW data volumes endpoint when available.",
        MakeSchema(
            {{"infoprovider", StringProp("InfoProvider filter")},
             {"max_rows", IntProp("Maximum rows")}},
            {}),
        [&session](const nlohmann::json& params) -> ToolResult {
            std::optional<std::string> infoprovider;
            std::optional<int> max_rows;
            auto ip = OptString(params, "infoprovider");
            if (!ip.empty()) infoprovider = ip;
            if (params.contains("max_rows") && params["max_rows"].is_number_integer()) {
                max_rows = params["max_rows"].get<int>();
            }

            auto result = BwGetDataVolumes(session, infoprovider, max_rows);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            nlohmann::json j = nlohmann::json::array();
            for (const auto& row : result.Value()) {
                nlohmann::json obj = nlohmann::json::object();
                for (const auto& [k, v] : row.fields) obj[k] = v;
                j.push_back(std::move(obj));
            }
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_reporting",
        "Run BW reporting metadata request (BICS reporting endpoint).",
        MakeSchema(
            {{"compid", StringProp("Query/component id")},
             {"dbgmode", {{"type", "boolean"}, {"description", "Set dbgmode=true"}}},
             {"metadata_only", {{"type", "boolean"}, {"description", "MetadataOnly header"}}},
             {"incl_metadata", {{"type", "boolean"}, {"description", "InclMetadata header"}}},
             {"incl_object_values", {{"type", "boolean"}, {"description", "InclObjectValues header"}}},
             {"incl_except_def", {{"type", "boolean"}, {"description", "InclExceptDef header"}}},
             {"compact_mode", {{"type", "boolean"}, {"description", "CompactMode header"}}},
             {"from_row", IntProp("FromRow header")},
             {"to_row", IntProp("ToRow header")}},
            {"compid"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto compid = RequireString(params, "compid", err);
            if (!compid) return err;

            BwReportingOptions opts;
            opts.compid = *compid;
            opts.dbgmode = params.value("dbgmode", false);
            opts.metadata_only = params.value("metadata_only", false);
            opts.incl_metadata = params.value("incl_metadata", false);
            opts.incl_object_values = params.value("incl_object_values", false);
            opts.incl_except_def = params.value("incl_except_def", false);
            opts.compact_mode = params.value("compact_mode", false);
            if (params.contains("from_row") && params["from_row"].is_number_integer()) {
                opts.from_row = params["from_row"].get<int>();
            }
            if (params.contains("to_row") && params["to_row"].is_number_integer()) {
                opts.to_row = params["to_row"].get<int>();
            }

            auto result = BwGetReportingMetadata(session, opts);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            nlohmann::json j = nlohmann::json::array();
            for (const auto& row : result.Value()) {
                nlohmann::json obj = nlohmann::json::object();
                for (const auto& [k, v] : row.fields) obj[k] = v;
                j.push_back(std::move(obj));
            }
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_query_properties",
        "Read the query properties of one BW InfoProvider.",
        MakeSchema(
            {{"infoprovider", StringProp("InfoProvider name (e.g. ZSALES)")},
             {"object_type", StringProp("TLOGO of the InfoProvider (e.g. ADSO)")},
             {"version", StringProp("Version: a (active) or m (modified)")}},
            {"infoprovider"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto infoprovider = RequireString(params, "infoprovider", err);
            if (!infoprovider) return err;

            auto result = BwGetQueryProperties(session, *infoprovider,
                                               OptString(params, "object_type"),
                                               OptString(params, "version"));
            if (result.IsErr()) return MakeErrorResult(result.Error());

            nlohmann::json j = nlohmann::json::array();
            for (const auto& row : result.Value()) {
                nlohmann::json obj = nlohmann::json::object();
                for (const auto& [k, v] : row.fields) obj[k] = v;
                j.push_back(std::move(obj));
            }
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_transport_collect",
        "Collect dependent objects for transport. Gathers objects related to "
        "the specified object with dataflow grouping. Mode: 000=necessary, "
        "001=complete, 003=dataflow above, 004=dataflow below.",
        MakeSchema(
            {{"object_type", StringProp("Object type (ADSO, IOBJ, etc.)")},
             {"object_name", StringProp("Object name")},
             {"mode", StringProp("Collection mode: 000 (necessary), 001 (complete), 003 (above), 004 (below)")},
             {"transport", StringProp("Transport request number (optional)")}},
            {"object_type", "object_name"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto obj_type = RequireString(params, "object_type", err);
            if (!obj_type) return err;
            auto obj_name = RequireString(params, "object_name", err);
            if (!obj_name) return err;

            BwTransportCollectOptions opts;
            opts.object_type = *obj_type;
            opts.object_name = *obj_name;
            opts.mode = OptString(params, "mode", "000");
            auto transport = OptString(params, "transport");
            if (!transport.empty()) opts.transport = transport;

            auto result = BwTransportCollect(session, opts);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            const auto& cr = result.Value();
            nlohmann::json j;
            nlohmann::json details = nlohmann::json::array();
            for (const auto& d : cr.details) {
                details.push_back({{"name", d.name},
                                   {"type", d.type},
                                   {"description", d.description},
                                   {"status", d.status},
                                   {"uri", d.uri},
                                   {"last_changed_by", d.last_changed_by},
                                   {"last_changed_at", d.last_changed_at}});
            }
            j["details"] = details;

            nlohmann::json deps = nlohmann::json::array();
            for (const auto& d : cr.dependencies) {
                deps.push_back({{"name", d.name},
                                {"type", d.type},
                                {"version", d.version},
                                {"author", d.author},
                                {"package", d.package_name},
                                {"association_type", d.association_type},
                                {"associated_name", d.associated_name},
                                {"associated_type", d.associated_type}});
            }
            j["dependencies"] = deps;
            j["messages"] = cr.messages;
            return MakeOkResult(j);
        });

    // === Structured lineage tools ===

    registry.Register(
        "bw_read_transformation",
        "Read a BW transformation (TRFN) with parsed field mappings. Returns "
        "source/target objects, source and target field lists, and transformation "
        "rules (field-to-field mappings with typed steps: direct, formula, constant, "
        "routine, read, ...), flags, and routines as class and method.",
        MakeSchema(
            {{"name", StringProp("Transformation name")},
             {"version", StringProp("Version: a (active, default), m (modified)")},
             {"with_routine_source", BoolProp("Also fetch the ABAP source of the routines")}},
            {"name"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto name = RequireString(params, "name", err);
            if (!name) return err;
            auto version = OptString(params, "version", "a");

            // Resolve content type from discovery (best-effort)
            std::string resolved_ct;
            {
                auto disc = BwDiscover(session);
                if (disc.IsOk()) {
                    resolved_ct = BwResolveContentType(disc.Value(), "TRFN");
                }
            }

            auto result = BwReadTransformation(session, *name, version, resolved_ct);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            auto detail = std::move(result).Value();
            if (OptBool(params, "with_routine_source")) {
                BwReadTrfnRoutineSources(session, detail);
            }
            return MakeOkResult(BwTransformationToJson(detail));
        });

    registry.Register(
        "bw_read_adso",
        "Read a BW Advanced DataStore Object (ADSO) with parsed field list. "
        "Returns metadata and all fields with data types, lengths, and key flags.",
        MakeSchema(
            {{"name", StringProp("ADSO name")},
             {"version", StringProp("Version: a (active, default), m (modified)")}},
            {"name"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto name = RequireString(params, "name", err);
            if (!name) return err;
            auto version = OptString(params, "version", "a");

            // Resolve content type from discovery (best-effort)
            std::string resolved_ct;
            {
                auto disc = BwDiscover(session);
                if (disc.IsOk()) {
                    resolved_ct = BwResolveContentType(disc.Value(), "ADSO");
                }
            }

            auto result = BwReadAdsoDetail(session, *name, version, resolved_ct);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            return MakeOkResult(BwAdsoDetailToJson(result.Value()));
        });

    registry.Register(
        "bw_read_iobj",
        "Read a BW InfoObject: type, data type, aggregation and exception aggregation, "
        "unit, non-cumulative flows, compounding, attributes, master data, texts and "
        "hierarchies.",
        MakeSchema(
            {{"name", StringProp("InfoObject name")},
             {"version", StringProp("Version: a (active, default), m (modified)")}},
            {"name"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto name = RequireString(params, "name", err);
            if (!name) return err;
            auto version = OptString(params, "version", "a");

            // The reader negotiates the media type with discovery itself.
            auto result = BwReadInfoObjectDetail(session, *name, version);
            if (result.IsErr()) return MakeErrorResult(result.Error());
            return MakeOkResult(BwInfoObjectToJson(result.Value()));
        });

    registry.Register(
        "bw_read_hcpr",
        "Read a BW CompositeProvider: union and join nodes, part providers with their "
        "field mappings, join conditions, fields and settings.",
        MakeSchema(
            {{"name", StringProp("CompositeProvider name")},
             {"version", StringProp("Version: a (active, default), m (modified)")}},
            {"name"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto name = RequireString(params, "name", err);
            if (!name) return err;
            auto version = OptString(params, "version", "a");

            // The reader negotiates the media type with discovery itself.
            auto result = BwReadCompositeProviderDetail(session, *name, version);
            if (result.IsErr()) return MakeErrorResult(result.Error());
            return MakeOkResult(BwHcprToJson(result.Value()));
        });

    registry.Register(
        "bw_read_dtp",
        "Read a BW Data Transfer Process (DTP) with parsed source/target. "
        "Returns source and target object names, types, and source system info.",
        MakeSchema(
            {{"name", StringProp("DTP name")},
             {"version", StringProp("Version: a (active, default), m (modified)")}},
            {"name"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto name = RequireString(params, "name", err);
            if (!name) return err;
            auto version = OptString(params, "version", "a");

            // Resolve content type from discovery (best-effort)
            std::string resolved_ct;
            {
                auto disc = BwDiscover(session);
                if (disc.IsOk()) {
                    resolved_ct = BwResolveContentType(disc.Value(), "DTPA");
                }
            }

            auto result = BwReadDtpDetail(session, *name, version, resolved_ct);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            return MakeOkResult(BwDtpToJson(result.Value()));
        });

    registry.Register(
        "bw_read_rsds",
        "Read a BW DataSource (RSDS) with parsed segments and fields.",
        MakeSchema(
            {{"name", StringProp("DataSource name")},
             {"source_system", StringProp("Source system/logsys")},
             {"version", StringProp("Version: a (default), m, d")}},
            {"name", "source_system"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto name = RequireString(params, "name", err);
            if (!name) return err;
            auto source_system = RequireString(params, "source_system", err);
            if (!source_system) return err;

            auto version = OptString(params, "version", "a");
            auto result = BwReadRsdsDetail(session, *name, *source_system, version);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            return MakeOkResult(BwRsdsToJson(result.Value()));
        });

    registry.Register(
        "bw_read_query_component",
        "Read query-family BW components (QUERY/VARIABLE/RKF/CKF/FILTER/STRUCTURE) "
        "with structured references.",
        MakeSchema(
            {{"component_type", StringProp("Component type: query|variable|rkf|ckf|filter|structure")},
             {"name", StringProp("Component name")},
             {"version", StringProp("Version: a (default), m, d")}},
            {"component_type", "name"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto component_type = RequireString(params, "component_type", err);
            if (!component_type) return err;
            auto name = RequireString(params, "name", err);
            if (!name) return err;
            auto version = OptString(params, "version", "a");

            std::string resolved_ct;
            {
                auto disc = BwDiscover(session);
                if (disc.IsOk()) {
                    resolved_ct = BwResolveContentType(disc.Value(), *component_type);
                }
            }

            auto result = BwReadQueryComponent(session, *component_type, *name, version, resolved_ct);
            if (result.IsErr()) return MakeErrorResult(result.Error());
            const auto& detail = result.Value();
            auto graph = BwBuildQueryGraph(detail);
            std::string component_type_lc = *component_type;
            std::transform(component_type_lc.begin(), component_type_lc.end(),
                           component_type_lc.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            if (component_type_lc == "query") {
                auto assembled = BwAssembleQueryGraph(session, detail, version);
                if (assembled.IsErr()) return MakeErrorResult(assembled.Error());
                graph = assembled.Value();
            }

            nlohmann::json j;
            j["schema_version"] = graph.schema_version;
            j["root_node_id"] = graph.root_node_id;
            j["metadata"] = {
                {"name", detail.name},
                {"component_type", detail.component_type},
                {"description", detail.description},
                {"info_provider", detail.info_provider},
                {"info_provider_type", detail.info_provider_type},
                {"attributes", detail.attributes}
            };
            nlohmann::json nodes = nlohmann::json::array();
            for (const auto& n : graph.nodes) {
                nodes.push_back({{"id", n.id},
                                 {"type", n.type},
                                 {"name", n.name},
                                 {"role", n.role},
                                 {"label", n.label},
                                 {"attributes", n.attributes}});
            }
            j["nodes"] = std::move(nodes);
            nlohmann::json edges = nlohmann::json::array();
            for (const auto& e : graph.edges) {
                edges.push_back({{"id", e.id},
                                 {"from", e.from},
                                 {"to", e.to},
                                 {"type", e.type},
                                 {"role", e.role},
                                 {"attributes", e.attributes}});
            }
            j["edges"] = std::move(edges);
            j["warnings"] = graph.warnings;
            j["provenance"] = graph.provenance;

            // Backward-compatible fields retained during contract transition.
            j.update(BwQueryComponentToJson(detail));
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_read_dataflow",
        "Read BW DataFlow (DMOD) topology with nodes and connections.",
        MakeSchema(
            {{"name", StringProp("DMOD name")},
             {"version", StringProp("Version: a (default), m, d")}},
            {"name"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto name = RequireString(params, "name", err);
            if (!name) return err;
            auto version = OptString(params, "version", "a");

            std::string resolved_ct;
            {
                auto disc = BwDiscover(session);
                if (disc.IsOk()) {
                    resolved_ct = BwResolveContentType(disc.Value(), "DMOD");
                }
            }

            auto result = BwReadDataFlow(session, *name, version, resolved_ct);
            if (result.IsErr()) return MakeErrorResult(result.Error());
            const auto& detail = result.Value();

            nlohmann::json j;
            j["name"] = detail.name;
            j["description"] = detail.description;
            j["attributes"] = detail.attributes;

            nlohmann::json nodes = nlohmann::json::array();
            for (const auto& node : detail.nodes) {
                nodes.push_back({{"id", node.id},
                                 {"name", node.name},
                                 {"type", node.type},
                                 {"attributes", node.attributes}});
            }
            j["nodes"] = std::move(nodes);

            nlohmann::json connections = nlohmann::json::array();
            for (const auto& connection : detail.connections) {
                connections.push_back({{"from", connection.from},
                                       {"to", connection.to},
                                       {"type", connection.type},
                                       {"attributes", connection.attributes}});
            }
            j["connections"] = std::move(connections);
            return MakeOkResult(j);
        });

    registry.Register(
        "bw_lineage_graph",
        "Build canonical BW lineage graph from a DTP root. Produces nodes, "
        "edges, provenance, and warnings for data catalog ingestion.",
        MakeSchema(
            {{"dtp_name", StringProp("DTP name (lineage root)")},
             {"trfn_name", StringProp("Optional explicit TRFN name")},
             {"version", StringProp("Version: a (default), m, d")},
             {"include_xref", {{"type", "boolean"}, {"description", "Include xref expansion (default true)"}}},
             {"max_xref", IntProp("Maximum xref neighbors")}},
            {"dtp_name"}),
        [&session](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto dtp_name = RequireString(params, "dtp_name", err);
            if (!dtp_name) return err;

            BwLineageGraphOptions opts;
            opts.dtp_name = *dtp_name;
            opts.version = OptString(params, "version", "a");
            auto trfn_name = OptString(params, "trfn_name");
            if (!trfn_name.empty()) {
                opts.trfn_name = trfn_name;
            }
            if (params.contains("include_xref") && params["include_xref"].is_boolean()) {
                opts.include_xref = params["include_xref"].get<bool>();
            }
            if (params.contains("max_xref") && params["max_xref"].is_number_integer()) {
                opts.max_xref = params["max_xref"].get<int>();
            }

            auto result = BwBuildLineageGraph(session, opts);
            if (result.IsErr()) return MakeErrorResult(result.Error());

            const auto& graph = result.Value();
            nlohmann::json j;
            j["schema_version"] = graph.schema_version;
            j["root"] = {{"type", graph.root_type}, {"name", graph.root_name}};

            nlohmann::json nodes = nlohmann::json::array();
            for (const auto& n : graph.nodes) {
                nlohmann::json nj = {{"id", n.id},
                                     {"type", n.type},
                                     {"name", n.name},
                                     {"role", n.role}};
                if (!n.uri.empty()) nj["uri"] = n.uri;
                if (!n.version.empty()) nj["version"] = n.version;
                if (!n.attributes.empty()) nj["attributes"] = n.attributes;
                nodes.push_back(std::move(nj));
            }
            j["nodes"] = std::move(nodes);

            nlohmann::json edges = nlohmann::json::array();
            for (const auto& e : graph.edges) {
                nlohmann::json ej = {{"id", e.id},
                                     {"from", e.from},
                                     {"to", e.to},
                                     {"type", e.type}};
                if (!e.attributes.empty()) ej["attributes"] = e.attributes;
                edges.push_back(std::move(ej));
            }
            j["edges"] = std::move(edges);

            nlohmann::json prov = nlohmann::json::array();
            for (const auto& p : graph.provenance) {
                prov.push_back({{"operation", p.operation},
                                {"endpoint", p.endpoint},
                                {"status", p.status}});
            }
            j["provenance"] = std::move(prov);
            j["warnings"] = graph.warnings;
            return MakeOkResult(j);
        });

    registry.Register(
        "catalog_build",
        "Build a unified cross-domain catalog (ABAP/DDIC/CDS packages and/or BW infoareas) "
        "into a Catalog Feed v1 JSON payload (entities/fields/edges), with stable, "
        "cross-run entity IDs.",
        MakeSchema(
            {{"sid", StringProp("System ID to stamp on entities (e.g. A4H)")},
             {"package", StringProp("ABAP/DDIC/CDS package(s), comma-separated")},
             {"infoarea", StringProp("BW infoarea(s), comma-separated")},
             {"max_depth", IntProp("Max package-tree recursion depth (default: 50)")},
             {"include_raw_source", BoolProp("Also return each object's raw source/XML")},
             {"iobj_details", BoolProp("BW: read every referenced InfoObject (default: true)")},
             {"with_routine_source", BoolProp("BW: also fetch transformation routine ABAP")}},
            {"sid"}),
        [&session](const nlohmann::json& params) {
            return HandleCatalogBuildTool(session, params);
        });

    registry.Register(
        "catalog_export",
        "Build a catalog over the given scope (same parameters as catalog_build) and "
        "render it as Catalog Feed v1 JSON (default), an OpenMetadata table profile, "
        "or a Mermaid flowchart.",
        MakeSchema(
            {{"sid", StringProp("System ID to stamp on entities (e.g. A4H)")},
             {"package", StringProp("ABAP/DDIC/CDS package(s), comma-separated")},
             {"infoarea", StringProp("BW infoarea(s), comma-separated")},
             {"max_depth", IntProp("Max package-tree recursion depth (default: 50)")},
             {"include_raw_source", BoolProp("Also return each object's raw source/XML")},
             {"iobj_details", BoolProp("BW: read every referenced InfoObject (default: true)")},
             {"with_routine_source", BoolProp("BW: also fetch transformation routine ABAP")},
             {"format", StringProp("json (default) | openmetadata | mermaid")},
             {"service_name", StringProp("OpenMetadata service name (default: erpl_adt)")},
             {"system_id", StringProp("OpenMetadata system id (default: sid)")}},
            {"sid"}),
        [&session](const nlohmann::json& params) {
            return HandleCatalogExportTool(session, params);
        });
    // One reviewed classification for every tool, applied in one place:
    // see mcp/tool_metadata.hpp.
    ApplyToolMetadata(registry);
    ApplyToolOutputSchemas(registry);
}

} // namespace erpl_adt
