#include <erpl_adt/adt/ddic.hpp>

#include "adt_utils.hpp"
#include "atom_parser.hpp"
#include "ddic_ddl_parser.hpp"
#include "node_structure.hpp"
#include <erpl_adt/core/log.hpp>
#include "xml_utils.hpp"
#include <erpl_adt/adt/packages.hpp>
#include <erpl_adt/core/url.hpp>
#include <nlohmann/json.hpp>
#include <tinyxml2.h>

#include <algorithm>
#include <cctype>
#include <map>
#include <optional>
#include <queue>
#include <regex>
#include <set>
#include <string>
#include <variant>
#include <vector>

namespace erpl_adt {

namespace {

std::string GetText(const tinyxml2::XMLElement* el, const char* name) {
    auto* child = el->FirstChildElement(name);
    if (child && child->GetText()) return child->GetText();
    return "";
}

Result<NodeStructure, Error> ParseNodeStructure(const std::string& operation,
                                                const std::string& url, std::string_view xml) {
    using R = Result<NodeStructure, Error>;
    NodeStructure structure;
    if (xml.empty()) {
        structure.no_answer = true;
        return R::Ok(std::move(structure));
    }

    tinyxml2::XMLDocument doc;
    if (auto parse_error = adt_utils::ParseXmlOrError(
            doc, xml, operation, url, "Failed to parse node structure XML")) {
        return R::Err(std::move(*parse_error));
    }

    // asx:abap > asx:values > DATA > TREE_CONTENT > SEU_ADT_REPOSITORY_OBJ_NODE
    const tinyxml2::XMLElement* tree = doc.RootElement();
    for (const char* name : {"values", "DATA", "TREE_CONTENT"}) {
        tree = atom_parser::FirstChildByLocalName(tree, name);
    }
    if (tree == nullptr) {
        return R::Err(Error{operation, url, std::nullopt,
                            "The answer is not a node structure (no TREE_CONTENT): the content "
                            "is unknown, not empty",
                            std::nullopt});
    }

    for (auto* node = tree->FirstChildElement("SEU_ADT_REPOSITORY_OBJ_NODE"); node;
         node = node->NextSiblingElement("SEU_ADT_REPOSITORY_OBJ_NODE")) {
        PackageEntry entry;
        entry.object_type = GetText(node, "OBJECT_TYPE");
        entry.object_name = GetText(node, "OBJECT_NAME");
        entry.object_uri = GetText(node, "OBJECT_URI");
        entry.description = GetText(node, "DESCRIPTION");
        entry.expandable = GetText(node, "EXPANDABLE") == "X";

        // SAP reports a node it could not render as a pseudo-entry with an
        // empty OBJECT_TYPE and a message in OBJECT_NAME ("Error loading
        // node:"), not as an error. Passing it through made a diagnostic
        // message look like an object in every listing that hit one.
        if (entry.object_type.empty() && entry.object_uri.empty()) {
            LogDebug("packages", "skipping unrenderable node: " + entry.object_name);
            structure.unrendered.push_back(std::move(entry.object_name));
            continue;
        }

        if (!entry.object_name.empty()) {
            structure.entries.push_back(std::move(entry));
        }
    }

    return R::Ok(std::move(structure));
}

std::string ToUpper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}

void RecordUnrendered(const std::string& package, const NodeStructure& structure,
                      std::vector<PackageTreeGap>* gaps) {
    if (gaps == nullptr || structure.unrendered.empty()) return;
    gaps->push_back({package, "SAP could not render " +
                                  std::to_string(structure.unrendered.size()) +
                                  " node(s): " + structure.unrendered.front(),
                     PackageTreeGap::Kind::Unrendered});
}

// A follow-up request that fails like this fails for every further one too.
bool EndsTheRead(const Error& error) {
    return error.IsSessionFailure() || error.category == ErrorCategory::Authentication;
}

// SAP refused or failed this one request; the next one can still succeed.
bool ConcernsOneObject(const Error& error) {
    return !EndsTheRead(error) && (error.category == ErrorCategory::Internal ||
                                   error.category == ErrorCategory::NotFound ||
                                   error.category == ErrorCategory::Timeout);
}

// Both routes answered 404. The structures route serves tables too, so its
// answer decides; the tables route knows nothing about structures.
Error TableNotFound(const std::string& name, const std::string& structures_body) {
    return Error::NotFound("GetTableDefinition", name, "Table or structure not found",
                           structures_body);
}

Result<TableInfo, Error> ParseTableDefinition(
    std::string_view xml, const std::string& table_name) {
    tinyxml2::XMLDocument doc;
    if (auto parse_error = adt_utils::ParseXmlOrError(
            doc, xml, "GetTableDefinition", table_name,
            "Failed to parse table XML")) {
        return Result<TableInfo, Error>::Err(std::move(*parse_error));
    }

    auto* root = doc.RootElement();
    if (!root) {
        return Result<TableInfo, Error>::Err(Error{
            "GetTableDefinition", table_name, std::nullopt,
            "Empty table response", std::nullopt});
    }

    TableInfo info;
    info.name = xml_utils::AttrAny(root, "adtcore:name", "name");
    info.description = xml_utils::AttrAny(root, "adtcore:description", "description");
    info.delivery_class = xml_utils::AttrAny(root, "tabl:deliveryClass", "deliveryClass");

    // Parse fields from child elements.
    for (auto* el = root->FirstChildElement(); el; el = el->NextSiblingElement()) {
        std::string el_name = el->Name() ? el->Name() : "";
        if (el_name.find("field") == std::string::npos &&
            el_name.find("Field") == std::string::npos &&
            el_name.find("column") == std::string::npos) {
            continue;
        }

        TableField field;
        field.name = xml_utils::AttrAny(el, "adtcore:name", "name");
        field.type = xml_utils::AttrAny(el, "tabl:type", "type");
        field.description = xml_utils::AttrAny(el, "adtcore:description", "description");
        field.key_field = (xml_utils::AttrAny(el, "tabl:keyField", "keyField") == "true");

        auto len_str = xml_utils::AttrAny(el, "tabl:length", "length");
        if (!len_str.empty()) {
            try {
                std::size_t pos = 0;
                int value = std::stoi(len_str, &pos);
                if (pos == len_str.size()) {
                    field.length = value;
                }
            } catch (const std::exception&) {}
        }
        auto dec_str = xml_utils::AttrAny(el, "tabl:decimals", "decimals");
        if (!dec_str.empty()) {
            try {
                std::size_t pos = 0;
                int value = std::stoi(dec_str, &pos);
                if (pos == dec_str.size()) {
                    field.decimals = value;
                }
            } catch (const std::exception&) {}
        }

        if (!field.name.empty()) {
            info.fields.push_back(std::move(field));
        }
    }

    return Result<TableInfo, Error>::Ok(std::move(info));
}

// Extract length/decimals from abap.type_name(length,decimals) syntax.
// Returns a pair of optionals; empty if the type is not an abap.* built-in
// with parenthesised parameters.
std::pair<std::optional<int>, std::optional<int>> ParseAbapBuiltinParams(
        const std::string& type) {
    static const std::regex kRe(R"(^abap\.\w+\((\d+)(?:,(\d+))?\)$)",
                                std::regex::icase);
    std::smatch m;
    if (!std::regex_match(type, m, kRe)) {
        return {std::nullopt, std::nullopt};
    }
    std::optional<int> length;
    std::optional<int> decimals;
    try { length = std::stoi(m[1].str()); } catch (...) {}
    if (m[2].matched) {
        try { decimals = std::stoi(m[2].str()); } catch (...) {}
    }
    return {length, decimals};
}

// Parse a data element XML response and return length, decimals, description, abap_type.
struct DataElementInfo {
    std::optional<int> length;
    std::optional<int> decimals;
    std::string description;
    std::string abap_type;
    // Set only when dtel:typeKind == "domain" — dtel:typeName is then the
    // domain name to feed into GetDomain (ddic_domain.hpp) for fixed
    // values. A data element typed directly against a built-in (typeKind
    // != "domain") has no domain to look up. Confirmed live against A4H
    // (S_CARR_ID -> typeKind=domain, typeName=S_CARR_ID).
    std::optional<std::string> domain_name;
};

DataElementInfo ParseDataElementXml(const std::string& xml) {
    DataElementInfo info;
    tinyxml2::XMLDocument doc;
    if (doc.Parse(xml.c_str()) != tinyxml2::XML_SUCCESS) return info;
    auto* root = doc.RootElement();
    if (!root) return info;

    info.description = xml_utils::AttrAny(root, "adtcore:description", "description");

    auto* dtel = root->FirstChildElement("dtel:dataElement");
    if (!dtel) return info;

    auto len_str = GetText(dtel, "dtel:dataTypeLength");
    if (!len_str.empty()) {
        try {
            int v = std::stoi(len_str);
            if (v > 0) info.length = v;
        } catch (...) {}
    }
    auto dec_str = GetText(dtel, "dtel:dataTypeDecimals");
    if (!dec_str.empty()) {
        try {
            int v = std::stoi(dec_str);
            if (v > 0) info.decimals = v;
        } catch (...) {}
    }
    auto type_str = GetText(dtel, "dtel:dataType");
    if (!type_str.empty()) info.abap_type = type_str;

    auto type_kind = GetText(dtel, "dtel:typeKind");
    if (type_kind == "domain") {
        auto domain_name = GetText(dtel, "dtel:typeName");
        if (!domain_name.empty()) info.domain_name = domain_name;
    }
    return info;
}

// Enrich fields parsed from DDL source with length, decimals, and description:
//   - abap.* built-in types: extract params from the type string (no HTTP call)
//   - data element names: fetch /sap/bc/adt/ddic/dataelements/{name}
// A missing or unauthorised data element does not abort the table read; its
// name goes to TableInfo::unresolved_types. Err: the session is unusable.
Result<void, Error> EnrichFieldsFromDataElements(IAdtSession& session, TableInfo& table) {
    auto& fields = table.fields;
    // Collect unique non-abap type names that need a data element lookup.
    std::set<std::string> to_fetch;
    for (const auto& f : fields) {
        if (f.type.empty()) continue;
        auto [len, dec] = ParseAbapBuiltinParams(f.type);
        if (!len.has_value() && f.type.substr(0, 5) != "abap." &&
            f.type.find(' ') == std::string::npos) {  // not `reference to x`
            to_fetch.insert(f.type);
        }
    }

    // Fetch each unique data element once and cache the result.
    // Accept header is required — this endpoint 400s ("Accept header
    // missing") on a bare request with none, which silently no-ops this
    // entire enrichment step (resp.IsOk() but status_code=400, never 200).
    // The generic "application/xml" media type is itself rejected with 406
    // ("not acceptable") — only a wildcard subtype ("application/*") works.
    HttpHeaders headers;
    headers["Accept"] = "application/*";
    std::map<std::string, DataElementInfo> cache;
    std::set<std::string> domains_to_fetch;
    for (const auto& type_name : to_fetch) {
        auto url = "/sap/bc/adt/ddic/dataelements/" + UrlEncode(type_name);
        auto resp = session.Get(url, headers);
        if (resp.IsErr()) return Result<void, Error>::Err(std::move(resp).Error());
        const auto& http = resp.Value();
        if (http.status_code != 200) {
            auto error = Error::FromHttpStatus("GetTableDefinition", url,
                                               http.status_code, http.body);
            if (EndsTheRead(error)) return Result<void, Error>::Err(std::move(error));
            table.unresolved_types.push_back(ToUpper(type_name));
            if (http.status_code != 404) table.failed_lookups.push_back(ToUpper(type_name));
            continue;
        }
        auto info = ParseDataElementXml(http.body);
        if (info.abap_type.empty()) {
            table.unresolved_types.push_back(ToUpper(type_name));
            table.failed_lookups.push_back(ToUpper(type_name));
        }
        if (info.domain_name.has_value()) domains_to_fetch.insert(*info.domain_name);
        cache[type_name] = std::move(info);
    }

    // Fetch each unique domain once (one extra round-trip per distinct
    // domain referenced, same cost model as the data-element fetch above —
    // both are gated behind resolve_types, no separate flag needed).
    std::map<std::string, std::vector<DomainFixValue>> domain_fix_values;
    for (const auto& domain_name : domains_to_fetch) {
        auto domain = GetDomain(session, domain_name);
        if (domain.IsErr()) {
            if (EndsTheRead(domain.Error())) {
                return Result<void, Error>::Err(std::move(domain).Error());
            }
            // A field without fixed values would look free to take any value.
            table.unresolved_domains.push_back(ToUpper(domain_name));
            if (domain.Error().http_status != 404) {
                table.failed_lookups.push_back(ToUpper(domain_name));
            }
            continue;
        }
        if (!domain.Value().fix_values.empty()) {
            domain_fix_values[domain_name] = domain.Value().fix_values;
        }
    }

    // Enrich each field.
    for (auto& f : fields) {
        if (f.type.empty()) continue;
        auto [len, dec] = ParseAbapBuiltinParams(f.type);
        if (len.has_value()) {
            f.length   = len;
            f.decimals = dec;
        } else {
            auto it = cache.find(f.type);
            if (it != cache.end()) {
                f.length      = it->second.length;
                f.decimals    = it->second.decimals;
                f.description = it->second.description;
                f.abap_type   = it->second.abap_type;
                if (it->second.domain_name.has_value()) {
                    auto fv_it = domain_fix_values.find(*it->second.domain_name);
                    if (fv_it != domain_fix_values.end()) {
                        f.fixed_values = fv_it->second;
                    }
                }
            }
        }
    }
    return Result<void, Error>::Ok();
}

constexpr const char* kTablesPath = "/sap/bc/adt/ddic/tables/";
constexpr const char* kStructuresPath = "/sap/bc/adt/ddic/structures/";
// Prefer the known version, but take what another release serves: the parser
// reads the attributes it knows and gets the fields from the DDL source.
constexpr const char* kTableAccept =
    "application/vnd.sap.adt.tables.v2+xml, application/*;q=0.5";

Result<HttpResponse, Error> GetDdlSource(IAdtSession& session, const std::string& object_url) {
    HttpHeaders headers;
    headers["Accept"] = "text/plain";
    return session.Get(object_url + "/source/main", headers);
}

// Turns parsed DDL into the flat column list of the database table. Includes
// are structures of their own: each distinct one costs one request.
class DdlFlattener {
public:
    // Without `expand`, includes are only named in TableInfo::unresolved_includes.
    DdlFlattener(IAdtSession& session, TableInfo& info, bool expand)
        : session_(session), info_(info), expand_(expand) {}

    [[nodiscard]] Result<void, Error> Append(const ddic_ddl::DdlDefinition& ddl) {
        const auto name = ToUpper(info_.name);
        open_.push_back(name);
        return Flatten(name, ddl, info_.fields);
    }

private:
    Result<void, Error> Flatten(const std::string& name, const ddic_ddl::DdlDefinition& ddl,
                                std::vector<TableField>& fields) {
        for (const auto& statement : ddl.unparsed) {
            info_.unparsed_statements.push_back(statement);
        }
        for (const auto& component : ddl.components) {
            if (const auto* field = std::get_if<TableField>(&component)) {
                fields.push_back(*field);
                continue;
            }
            auto included = Expand(std::get<ddic_ddl::Include>(component), fields);
            if (included.IsErr()) return included;
        }
        if (ddl.not_extensible) return Result<void, Error>::Ok();
        // The source of an object does not mention its append structures.
        auto appends = Appends(name);
        if (appends.IsErr()) return Result<void, Error>::Err(std::move(appends).Error());
        for (const auto& append : appends.Value()) {
            ddic_ddl::Include include;
            include.structure = append;
            auto included = Expand(include, fields);
            if (included.IsErr()) return included;
        }
        return Result<void, Error>::Ok();
    }

    // Names of the append structures of `name`, upper case.
    Result<std::vector<std::string>, Error> Appends(const std::string& name) {
        using R = Result<std::vector<std::string>, Error>;
        if (!expand_ || !appends_served_) {
            AddOnce(info_.unchecked_appends, name);
            return R::Ok({});
        }
        if (const auto known = appends_.find(name); known != appends_.end()) {
            return R::Ok(known->second);
        }
        const auto url = kStructuresPath + UrlEncode(name) + "/enhancement/elements";
        auto response = session_.Get(url, {{"Accept", "application/vnd.sap.adt.elementinfo+xml"}});
        if (response.IsErr()) return R::Err(std::move(response).Error());
        const auto& http = response.Value();
        auto names = http.status_code == 200 ? ParseAppendNames(http.body) : std::nullopt;
        if (!names) {
            auto error = Error::FromHttpStatus("GetTableDefinition", url,
                                               http.status_code, http.body);
            if (EndsTheRead(error)) return R::Err(std::move(error));
            // The object exists, its source was just read: this release does
            // not serve the resource. Do not ask again for every include.
            if (http.status_code == 404) appends_served_ = false;
            if (http.status_code != 404) AddOnce(info_.failed_lookups, name);
            LogInfo("ddic", "appends of " + name + " not read: " + error.ToString());
            AddOnce(info_.unchecked_appends, name);
            return R::Ok({});
        }
        appends_.emplace(name, *names);
        return R::Ok(std::move(*names));
    }

    // nullopt: not the answer this resource gives. An object without appends
    // answers an <elementInfo> without children.
    static std::optional<std::vector<std::string>> ParseAppendNames(const std::string& body) {
        tinyxml2::XMLDocument doc;
        if (doc.Parse(body.data(), body.size()) != tinyxml2::XML_SUCCESS ||
            !atom_parser::HasLocalName(doc.RootElement(), "elementInfo")) {
            return std::nullopt;
        }
        std::vector<std::string> names;
        const auto* info = doc.RootElement();
        for (const auto* el = info->FirstChildElement(); el != nullptr;
             el = el->NextSiblingElement()) {
            if (!atom_parser::HasLocalName(el, "elementInfo")) continue;
            auto append = atom_parser::AttrByLocalName(el, "name");
            if (append.empty()) return std::nullopt;
            names.push_back(ToUpper(std::move(append)));
        }
        return names;
    }

    Result<void, Error> Expand(const ddic_ddl::Include& include,
                               std::vector<TableField>& fields) {
        // SAP does not activate a cyclic include; never trust that for a loop.
        const bool cyclic =
            std::find(open_.begin(), open_.end(), include.structure) != open_.end();
        if (!expand_ || cyclic) {
            AddOnce(info_.unresolved_includes, include.structure);
            return Result<void, Error>::Ok();
        }
        auto loaded = Load(include.structure);
        if (loaded.IsErr()) return Result<void, Error>::Err(std::move(loaded).Error());
        const auto& ddl = loaded.Value();
        if (!ddl.is_definition) {
            const auto state = customer_includes_.find(include.structure);
            if (state == customer_includes_.end()) {
                AddOnce(info_.unresolved_includes, include.structure);
            } else if (state->second != NotFoundKind::ObjectMissing) {
                AddOnce(info_.unconfirmed_includes, include.structure);
            }
            return Result<void, Error>::Ok();
        }

        std::vector<TableField> included;
        open_.push_back(include.structure);
        auto flattened = Flatten(include.structure, ddl, included);
        open_.pop_back();
        if (flattened.IsErr()) return flattened;

        for (auto& field : included) {
            for (const auto& changed : include.foreign_keys) {
                if (adt_utils::IEquals(changed.field, field.name) ||
                    adt_utils::IEquals(changed.field, field.name + include.suffix)) {
                    field.check_table = changed.check_table;
                }
            }
            field.name += include.suffix;
            field.key_field = include.key;
            fields.push_back(std::move(field));
        }
        return Result<void, Error>::Ok();
    }

    // Ok without a definition: the include could not be read. Err: nothing
    // further can succeed on this session.
    Result<ddic_ddl::DdlDefinition, Error> Load(const std::string& structure) {
        using R = Result<ddic_ddl::DdlDefinition, Error>;
        if (const auto known = loaded_.find(structure); known != loaded_.end()) {
            return R::Ok(known->second);
        }
        const auto url = kStructuresPath + UrlEncode(structure);
        auto response = GetDdlSource(session_, url);
        if (response.IsErr()) return R::Err(std::move(response).Error());
        const auto& http = response.Value();
        ddic_ddl::DdlDefinition ddl;
        if (http.status_code == 200) {
            ddl = ddic_ddl::ParseDdl(http.body);
            if (!ddl.is_definition) AddOnce(info_.failed_lookups, structure);
        } else {
            auto error = Error::FromHttpStatus("GetTableDefinition", url,
                                               http.status_code, http.body);
            if (EndsTheRead(error)) return R::Err(std::move(error));
            if (http.status_code != 404) AddOnce(info_.failed_lookups, structure);
            // A customizing include (CI_...) is delivered without a definition
            // until the customer creates it: it has no fields to miss. An
            // unclear 404 is most likely that, but not proven.
            if (http.status_code == 404 && structure.rfind("CI_", 0) == 0 &&
                error.not_found != NotFoundKind::RouteMissing) {
                customer_includes_.emplace(structure, error.not_found);
            } else {
                LogInfo("ddic", "include " + structure + " not read: " + error.ToString());
            }
        }
        loaded_.emplace(structure, ddl);
        return R::Ok(std::move(ddl));
    }

    static void AddOnce(std::vector<std::string>& list, const std::string& name) {
        if (std::find(list.begin(), list.end(), name) == list.end()) list.push_back(name);
    }

    IAdtSession& session_;
    TableInfo& info_;
    bool expand_;
    bool appends_served_ = true;
    std::map<std::string, NotFoundKind> customer_includes_;  // CI_* that answered 404
    std::map<std::string, std::vector<std::string>> appends_;
    std::vector<std::string> open_;  // structures being expanded, outermost first
    std::map<std::string, ddic_ddl::DdlDefinition> loaded_;
};

// Fills `info` from the DDL source of the object at `object_url`.
Result<TableInfo, Error> CompleteFromDdl(IAdtSession& session, TableInfo info,
                                         const std::string& object_url,
                                         const HttpResponse& source, bool resolve_types) {
    using R = Result<TableInfo, Error>;
    const auto source_url = object_url + "/source/main";
    if (source.status_code != 200) {
        return R::Err(Error::FromHttpStatus("GetTableDefinition", source_url,
                                            source.status_code, source.body));
    }
    const auto ddl = ddic_ddl::ParseDdl(source.body);
    if (!ddl.is_definition) {
        // An empty field list would look like a table without columns.
        return R::Err(Error{"GetTableDefinition", source_url, source.status_code,
                            "The DDL source of " + info.name + " holds no 'define ... { }' block",
                            std::nullopt, ErrorCategory::Internal});
    }
    if (info.description.empty()) info.description = ddl.label;
    if (info.delivery_class.empty()) info.delivery_class = ddl.delivery_class;

    auto flattened = DdlFlattener(session, info, resolve_types).Append(ddl);
    if (flattened.IsErr()) return R::Err(std::move(flattened).Error());
    if (resolve_types) {
        auto enriched = EnrichFieldsFromDataElements(session, info);
        if (enriched.IsErr()) return R::Err(std::move(enriched).Error());
    }
    return R::Ok(std::move(info));
}

// SAP's answer for a package, with the two meanings of "no body" told apart
// when `verify_existence` is set.
Result<NodeStructure, Error> ReadPackage(IAdtSession& session, const std::string& package_name,
                                         bool verify_existence) {
    using R = Result<NodeStructure, Error>;
    auto structure = ReadNodeStructure(session, "ListPackageContents", "DEVC/K", package_name);
    if (structure.IsErr() || !structure.Value().no_answer || !verify_existence) return structure;

    // SAP's nodestructure endpoint returns HTTP 200 with an empty body for
    // BOTH "package is empty" and "package does not exist". Disambiguate with
    // a real existence check. Without it, `package list X` silently returns []
    // when X is missing, which is indistinguishable from a real "empty
    // package" — a #9-class failure mode.
    //
    // The check must not be a bare /sap/bc/adt/packages/<n> probe: SAP_BASIS
    // 7.40 has no such resource and 404s for every package, which turned every
    // childless package into "does not exist" (GitHub issue #35).
    auto name = PackageName::Create(package_name);
    if (name.IsErr()) return structure;
    auto existence = ResolvePackageExistence(session, name.Value());
    if (existence.IsErr()) {
        // Neither state is proven. [] would claim "empty", and catalog sync
        // would remove the content of the package because of it.
        auto error = std::move(existence).Error();
        error.message = "Package " + package_name +
                        " is empty or does not exist, and the check which of the two failed: " +
                        error.message;
        // A refused or missing check says nothing about the package. Only a
        // broken session keeps its own category.
        if (!EndsTheRead(error) && error.category != ErrorCategory::Connection) {
            error.category = ErrorCategory::Internal;
        }
        return R::Err(std::move(error));
    }
    if (!existence.Value().exists) {
        // adt-pattern-ok: no 404 to read, ResolvePackageExistence proved it
        Error error{"ListPackageContents", "/sap/bc/adt/packages/" + UrlEncode(package_name), 404,
                    "Package " + package_name + " does not exist",
                    std::nullopt, ErrorCategory::NotFound};
        error.not_found = NotFoundKind::ObjectMissing;
        return R::Err(std::move(error));
    }
    return structure;
}

} // anonymous namespace

Result<NodeStructure, Error> ReadNodeStructure(
    IAdtSession& session, const std::string& operation, const std::string& parent_type,
    const std::string& parent_name) {
    using R = Result<NodeStructure, Error>;
    const auto url = "/sap/bc/adt/repository/nodestructure?parent_type=" + UrlEncode(parent_type) +
                     "&parent_name=" + UrlEncode(parent_name) + "&withShortDescriptions=true";
    auto response = session.Post(url, "", "application/xml");
    if (response.IsErr()) return R::Err(std::move(response).Error());
    const auto& http = response.Value();
    if (http.status_code != 200) {
        return R::Err(Error::FromHttpStatus(operation, url, http.status_code, http.body));
    }
    return ParseNodeStructure(operation, url, http.body);
}

// ---------------------------------------------------------------------------
// ListPackageContents
// ---------------------------------------------------------------------------
Result<std::vector<PackageEntry>, Error> ListPackageContents(
    IAdtSession& session,
    const std::string& package_name,
    bool verify_existence,
    std::vector<PackageTreeGap>* gaps) {
    auto structure = ReadPackage(session, package_name, verify_existence);
    if (structure.IsErr()) {
        return Result<std::vector<PackageEntry>, Error>::Err(std::move(structure).Error());
    }
    RecordUnrendered(package_name, structure.Value(), gaps);
    return Result<std::vector<PackageEntry>, Error>::Ok(
        std::move(structure).Value().entries);
}

std::vector<std::string> DescribePackageGaps(const std::vector<PackageTreeGap>& gaps) {
    std::vector<std::string> texts;
    for (const auto& gap : gaps) {
        texts.push_back("the list may be incomplete: package " + gap.package + ": " + gap.reason);
    }
    return texts;
}

// ---------------------------------------------------------------------------
// ListPackageTree
// ---------------------------------------------------------------------------
Result<std::vector<PackageEntry>, Error> ListPackageTree(
    IAdtSession& session,
    const PackageTreeOptions& options,
    std::vector<PackageTreeGap>* gaps,
    std::vector<std::string>* listed) {

    std::vector<PackageEntry> results;

    // BFS: queue of (package_name, depth) pairs.
    std::queue<std::pair<std::string, int>> queue;
    std::set<std::string> visited;

    queue.push({options.root_package, 0});
    visited.insert(options.root_package);

    while (!queue.empty()) {
        auto [pkg_name, depth] = queue.front();
        queue.pop();

        // Only the root needs an existence check — every other package in the
        // queue was listed as a child of one we just read, so it provably
        // exists and re-verifying it would cost a round trip per empty leaf.
        const bool verify = (depth == 0);
        auto contents = ReadPackage(session, pkg_name, verify);
        if (contents.IsErr()) {
            auto error = std::move(contents).Error();
            if (gaps == nullptr || options.fail_on_subpackage_error || depth == 0 ||
                !ConcernsOneObject(error)) {
                return Result<std::vector<PackageEntry>, Error>::Err(std::move(error));
            }
            gaps->push_back({pkg_name, error.ToString(), PackageTreeGap::Kind::Unreadable});
            continue;
        }
        auto structure = std::move(contents).Value();
        RecordUnrendered(pkg_name, structure, gaps);
        if (listed != nullptr && structure.unrendered.empty() && !options.type_filter.has_value()) {
            listed->push_back(pkg_name);
        }

        for (auto& entry : structure.entries) {
            // Sub-package: queue for recursive traversal.
            if (entry.object_type == "DEVC/K") {
                if (visited.count(entry.object_name) != 0) continue;
                if (depth + 1 < options.max_depth) {
                    visited.insert(entry.object_name);
                    queue.push({entry.object_name, depth + 1});
                } else if (gaps != nullptr) {
                    gaps->push_back({entry.object_name, "below the maximum depth of " +
                                                            std::to_string(options.max_depth),
                                     PackageTreeGap::Kind::BelowMaxDepth});
                }
                continue;
            }

            // Apply type filter if set.
            if (options.type_filter.has_value()) {
                // Match if object_type starts with the filter
                // e.g. filter "CLAS" matches "CLAS/OC"
                if (entry.object_type.substr(0, options.type_filter->size()) !=
                    *options.type_filter) {
                    continue;
                }
            }

            entry.package_name = pkg_name;
            results.push_back(std::move(entry));
        }
    }

    return Result<std::vector<PackageEntry>, Error>::Ok(std::move(results));
}

const char* ToString(TableResolution resolution) {
    switch (resolution) {
        case TableResolution::TableResource:     return "table_resource";
        case TableResolution::StructureResource: return "structure_resource";
    }
    return "table_resource";
}

// ---------------------------------------------------------------------------
// GetTableDefinition
// ---------------------------------------------------------------------------
Result<TableInfo, Error> GetTableDefinition(
    IAdtSession& session,
    const std::string& table_name,
    bool resolve_types) {
    using R = Result<TableInfo, Error>;
    const auto url = kTablesPath + UrlEncode(table_name);

    HttpHeaders headers;
    headers["Accept"] = kTableAccept;
    auto response = session.Get(url, headers);
    if (response.IsErr()) return R::Err(std::move(response).Error());

    const auto& http = response.Value();
    if (http.status_code == 404) {
        // Structures live under their own route, and old releases serve tables
        // there too because they have no tables route (GitHub #133). Whatever
        // the 404 says, ask: the body of an old release is not known.
        const auto structure_url = kStructuresPath + UrlEncode(table_name);
        auto source = GetDdlSource(session, structure_url);
        if (source.IsErr()) return R::Err(std::move(source).Error());
        if (source.Value().status_code == 404) {
            return R::Err(TableNotFound(table_name, source.Value().body));
        }
        TableInfo info;
        info.name = ToUpper(table_name);
        info.resolved_via = TableResolution::StructureResource;
        return CompleteFromDdl(session, std::move(info), structure_url, source.Value(),
                               resolve_types);
    }
    if (http.status_code != 200) {
        return R::Err(Error::FromHttpStatus("GetTableDefinition", table_name,
                                            http.status_code, http.body));
    }

    auto result = ParseTableDefinition(http.body, table_name);
    if (result.IsErr() || !result.Value().fields.empty()) return result;

    // Releases with DDL-based tables return only metadata (<blue:blueSource>).
    auto source = GetDdlSource(session, url);
    if (source.IsErr()) return R::Err(std::move(source).Error());
    return CompleteFromDdl(session, std::move(result).Value(), url, source.Value(),
                           resolve_types);
}

// ---------------------------------------------------------------------------
// TableInfoToJson / DescribeTableGaps
// ---------------------------------------------------------------------------
nlohmann::json FixedValuesToJson(const std::vector<DomainFixValue>& values) {
    auto array = nlohmann::json::array();
    for (const auto& value : values) {
        nlohmann::json item;
        item["low"] = value.low;
        if (!value.high.empty()) item["high"] = value.high;
        if (!value.text.empty()) item["text"] = value.text;
        array.push_back(std::move(item));
    }
    return array;
}

nlohmann::json TableInfoToJson(const TableInfo& table) {
    nlohmann::json j;
    j["name"] = table.name;
    j["description"] = table.description;
    j["delivery_class"] = table.delivery_class;
    j["resolved_via"] = ToString(table.resolved_via);
    auto fields = nlohmann::json::array();
    for (const auto& f : table.fields) {
        nlohmann::json fj = {{"name", f.name},
                             {"type", f.type},
                             {"description", f.description},
                             {"key_field", f.key_field}};
        if (f.length.has_value())   fj["length"]      = *f.length;
        if (f.decimals.has_value()) fj["decimals"]    = *f.decimals;
        if (!f.abap_type.empty())   fj["abap_type"]   = f.abap_type;
        if (!f.check_table.empty()) fj["check_table"] = f.check_table;
        if (!f.fixed_values.empty()) fj["fixed_values"] = FixedValuesToJson(f.fixed_values);
        fields.push_back(std::move(fj));
    }
    j["fields"] = std::move(fields);
    // Present only when something is missing.
    if (!table.unresolved_includes.empty()) j["unresolved_includes"] = table.unresolved_includes;
    if (!table.unconfirmed_includes.empty()) j["unconfirmed_includes"] = table.unconfirmed_includes;
    if (!table.unchecked_appends.empty()) j["unchecked_appends"] = table.unchecked_appends;
    if (!table.unparsed_statements.empty()) j["unparsed_statements"] = table.unparsed_statements;
    if (!table.unresolved_types.empty()) j["unresolved_types"] = table.unresolved_types;
    if (!table.unresolved_domains.empty()) j["unresolved_domains"] = table.unresolved_domains;
    return j;
}

std::vector<std::string> DescribeTableGaps(const TableInfo& table) {
    auto join = [](const std::vector<std::string>& items, const char* separator) {
        std::string text;
        for (const auto& item : items) {
            if (!text.empty()) text += separator;
            text += item;
        }
        return text;
    };
    std::vector<std::string> gaps;
    if (!table.unresolved_includes.empty()) {
        gaps.push_back("fields of these includes are not listed: " +
                       join(table.unresolved_includes, ", "));
    }
    if (!table.unconfirmed_includes.empty()) {
        gaps.push_back("SAP's answer does not prove it, but these customer includes were probably "
                       "never created and have no fields: " +
                       join(table.unconfirmed_includes, ", "));
    }
    if (!table.unchecked_appends.empty()) {
        gaps.push_back("not checked for append structures, whose fields would be missing: " +
                       join(table.unchecked_appends, ", "));
    }
    if (!table.unparsed_statements.empty()) {
        gaps.push_back("these DDL statements were not understood, fields may be missing: " +
                       join(table.unparsed_statements, "; "));
    }
    if (!table.unresolved_types.empty()) {
        gaps.push_back("no data element details (length, description) for: " +
                       join(table.unresolved_types, ", "));
    }
    if (!table.unresolved_domains.empty()) {
        gaps.push_back("allowed values (fixed values) not read for the domains: " +
                       join(table.unresolved_domains, ", "));
    }
    return gaps;
}

// ---------------------------------------------------------------------------
// GetTableRaw
// ---------------------------------------------------------------------------
Result<std::string, Error> GetTableRaw(IAdtSession& session, const std::string& table_name) {
    using R = Result<std::string, Error>;
    const auto encoded = UrlEncode(table_name);
    auto table = session.Get(kTablesPath + encoded, {{"Accept", kTableAccept}});
    if (table.IsErr()) return R::Err(std::move(table).Error());
    if (table.Value().status_code == 200) return R::Ok(table.Value().body);
    if (table.Value().status_code != 404) {
        return R::Err(Error::FromHttpStatus("GetTableRaw", table_name,
                                            table.Value().status_code, table.Value().body));
    }
    auto structure = session.Get(kStructuresPath + encoded, {{"Accept", "application/*"}});
    if (structure.IsErr()) return R::Err(std::move(structure).Error());
    const auto& http = structure.Value();
    if (http.status_code == 200) return R::Ok(http.body);
    if (http.status_code == 404) {
        return R::Err(TableNotFound(table_name, http.body));
    }
    return R::Err(Error::FromHttpStatus("GetTableRaw", table_name, http.status_code, http.body));
}

// ---------------------------------------------------------------------------
// GetCdsSource
// ---------------------------------------------------------------------------
Result<std::string, Error> GetCdsSource(
    IAdtSession& session,
    const std::string& cds_name) {
    auto url = "/sap/bc/adt/ddic/ddl/sources/" + UrlEncode(cds_name) + "/source/main";

    HttpHeaders headers;
    headers["Accept"] = "text/plain";

    auto response = session.Get(url, headers);
    if (response.IsErr()) {
        return Result<std::string, Error>::Err(std::move(response).Error());
    }

    const auto& http = response.Value();
    if (http.status_code == 404) {
        return Result<std::string, Error>::Err(
            Error::NotFound("GetCdsSource", cds_name, "CDS view not found", http.body));
    }
    if (http.status_code != 200) {
        return Result<std::string, Error>::Err(
            Error::FromHttpStatus("GetCdsSource", cds_name, http.status_code, http.body));
    }

    return Result<std::string, Error>::Ok(http.body);
}

} // namespace erpl_adt
