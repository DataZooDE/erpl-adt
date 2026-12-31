#pragma once

#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>

#include <nlohmann/json_fwd.hpp>

#include <optional>
#include <string>
#include <vector>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// The SAP Gateway error log (/IWFND/ERROR_LOG): failed OData calls.
//
//   GET /sap/bc/adt/gw/errorlog?$top=n     Atom feed, newest first. Each entry
//                                          carries its whole detail as HTML.
//   GET /sap/bc/adt/gw/errorlog/<type>/<id>  the same HTML for one error. It has
//                                          no UTC time, is empty for client
//                                          errors, and an unknown id answers
//                                          200 with an empty form.
// So both commands read the feed; the second route is only the fallback for an
// error older than what the feed can deliver.
// ---------------------------------------------------------------------------
struct GatewayField {
    std::string name;   // REQUEST_URI; in header and service a translated label
    std::string value;  // "" for a heading
    int level = 0;      // depth in the tree
};

struct GatewayCall {
    int level = 0;
    std::string event;    // METHOD, FUNCTION, ...
    std::string program;
    std::string name;
    int line = 0;
};

struct GatewayError {
    std::string id;           // 32 hex digits
    std::string type;         // FrontendError, ClientError, ...
    std::string time;         // UTC; "" when only the second route knows it
    std::string user;
    std::string text;
    std::string request_uri;  // "" for client errors
    std::vector<GatewayField> header;
    std::vector<GatewayField> service;
    std::vector<GatewayField> context;
    std::vector<GatewayCall> call_stack;  // innermost first
};

struct GatewayErrorQuery {
    std::optional<std::string> owner;
    std::string since;  // UTC, see ParseLogTime
    std::optional<std::string> until;
    int max = 50;       // 1 .. 1000
    int first_page = 50;  // an entry has about 20 KB; grows until `since` is reached
};

struct GatewayErrorList {
    std::vector<GatewayError> errors;  // newest first
    bool truncated = false;
};

// "gateway:<id>", "FrontendError/<id>" or "<id>" -> the id in upper case;
// nullopt for anything else.
[[nodiscard]] std::optional<std::string> ParseGatewayErrorId(const std::string& text);

[[nodiscard]] Result<GatewayErrorList, Error> ListGatewayErrors(IAdtSession& session,
                                                                const GatewayErrorQuery& query);

[[nodiscard]] Result<GatewayError, Error> GetGatewayError(IAdtSession& session,
                                                          const std::string& id);

// With `detail`: also header, service, context and call_stack.
[[nodiscard]] nlohmann::json GatewayErrorToJson(const GatewayError& error, bool detail);

}  // namespace erpl_adt
