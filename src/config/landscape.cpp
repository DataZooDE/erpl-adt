#include <erpl_adt/config/landscape.hpp>
#include <erpl_adt/core/text_validation.hpp>

#include <tinyxml2.h>

#include <algorithm>
#include <cctype>
#include <charconv>
#include <fstream>
#include <functional>
#include <map>
#include <set>

namespace erpl_adt {
namespace {

std::string Attribute(const tinyxml2::XMLElement& element, const char* name) {
    const auto* value = element.Attribute(name);
    return value ? value : "";
}
bool SameAttributes(const tinyxml2::XMLElement& left, const tinyxml2::XMLElement& right) {
    const auto attributes = [](const tinyxml2::XMLElement& element) {
        std::map<std::string, std::string> values;
        for (const auto* attribute = element.FirstAttribute(); attribute; attribute = attribute->Next())
            values.emplace(attribute->Name(), attribute->Value());
        return values;
    };
    return attributes(left) == attributes(right);
}
// Resolve references only after every explicitly allowed local file is loaded.
// Work on the parsed document, never on the user's source files.
std::optional<std::string> ResolveReferences(tinyxml2::XMLElement& services) {
    std::map<std::string, tinyxml2::XMLElement*> by_id;
    for (auto* service = services.FirstChildElement("Service"); service;
         service = service->NextSiblingElement("Service")) {
        const auto id = LandscapeId::Create(Attribute(*service, "uuid"));
        if (id.IsErr()) return id.Error();
        if (!by_id.emplace(id.Value().Value(), service).second) return "Duplicate service UUID in landscape files.";
    }
    std::set<std::string> active;
    std::function<std::optional<std::string>(tinyxml2::XMLElement&)> resolve;
    resolve = [&](tinyxml2::XMLElement& service) -> std::optional<std::string> {
        if (Attribute(service, "type") != "Reference") return std::nullopt;
        const auto id = LandscapeId::Create(Attribute(service, "uuid")).Value().Value();
        if (active.size() >= 128) return "Landscape service reference depth limit exceeded.";
        if (!active.insert(id).second) return "Landscape service reference cycle detected.";
        const auto link = LandscapeId::Create(Attribute(service, "link"));
        if (link.IsErr()) return "Invalid or missing service reference link.";
        const auto found = by_id.find(link.Value().Value());
        if (found == by_id.end()) return "Missing service reference target: " + link.Value().Value();
        if (const auto error = resolve(*found->second)) return error;
        std::map<std::string, std::string> attributes;
        for (const auto* attribute = found->second->FirstAttribute(); attribute; attribute = attribute->Next()) {
            attributes[attribute->Name()] = attribute->Value();
        }
        for (const auto* attribute = service.FirstAttribute(); attribute; attribute = attribute->Next()) {
            if (std::string_view(attribute->Name()) != "type") attributes[attribute->Name()] = attribute->Value();
        }
        for (const auto& attribute : attributes) service.SetAttribute(attribute.first.c_str(), attribute.second.c_str());
        active.erase(id);
        return std::nullopt;
    };
    for (auto& service : by_id) {
        if (const auto error = resolve(*service.second)) return error;
    }
    return std::nullopt;
}
} // namespace

Result<LandscapeId, std::string> LandscapeId::Create(std::string_view value) {
    if (value.size() != 36) {
        return Result<LandscapeId, std::string>::Err("A landscape service UUID must contain 36 characters.");
    }
    std::string normalized(value);
    for (std::size_t i = 0; i < value.size(); ++i) {
        const bool separator = i == 8 || i == 13 || i == 18 || i == 23;
        const auto ch = static_cast<unsigned char>(value[i]);
        if ((separator && ch != '-') || (!separator && !std::isxdigit(ch))) {
            return Result<LandscapeId, std::string>::Err("Invalid landscape service UUID.");
        }
        normalized[i] = static_cast<char>(std::tolower(ch));
    }
    return Result<LandscapeId, std::string>::Ok(LandscapeId(std::move(normalized)));
}

namespace {
Result<std::vector<LandscapeDestination>, std::string> ParseLandscape(std::string_view xml) {
    using Parsed = Result<std::vector<LandscapeDestination>, std::string>;
    if (const auto error = ValidateUtf8Text(xml, true)) return Parsed::Err(*error);
    tinyxml2::XMLDocument document;
    if (document.Parse(xml.data(), xml.size()) != tinyxml2::XML_SUCCESS) {
        return Parsed::Err("Malformed SAP UI landscape XML.");
    }
    const auto* root = document.RootElement();
    if (!root || std::string_view(root->Name()) != "Landscape") {
        return Parsed::Err("Expected a SAP UI Landscape document.");
    }
    std::vector<LandscapeDestination> destinations;
    std::set<std::string> ids;
    auto* services = document.RootElement()->FirstChildElement("Services");
    if (!services) return Parsed::Ok(std::move(destinations));
    if (const auto error = ResolveReferences(*services)) return Parsed::Err(*error);
    for (const auto* service = services->FirstChildElement("Service"); service;
         service = service->NextSiblingElement("Service")) {
        if (Attribute(*service, "type") != "SAPGUI") continue;
        for (const auto* attribute = service->FirstAttribute(); attribute; attribute = attribute->Next()) {
            if (const auto error = ValidateUtf8Text(attribute->Value(), false)) return Parsed::Err(*error);
        }
        auto id = LandscapeId::Create(Attribute(*service, "uuid"));
        if (id.IsErr()) return Parsed::Err(id.Error());
        if (!ids.insert(id.Value().Value()).second) {
            return Parsed::Err("Duplicate service UUID in the landscape.");
        }
        LandscapeDestination destination(std::move(id).Value());
        destination.name = Attribute(*service, "name");
        if (destination.name.empty()) return Parsed::Err("A SAP GUI destination is missing its name.");
        const auto mode = Attribute(*service, "mode");
        if (mode == "1") destination.route = LandscapeRoute::Direct;
        else if (mode == "0" || (mode.empty() && !Attribute(*service, "msid").empty())) destination.route = LandscapeRoute::MessageServer;
        destination.server = Attribute(*service, "server");
        if (destination.route == LandscapeRoute::MessageServer) {
            const auto reference = LandscapeId::Create(Attribute(*service, "msid"));
            const tinyxml2::XMLElement* selected = nullptr;
            const auto* servers = root->FirstChildElement("Messageservers");
            bool duplicate = false;
            if (reference.IsOk() && servers) {
                for (const auto* server = servers->FirstChildElement("Messageserver"); server;
                     server = server->NextSiblingElement("Messageserver")) {
                    const auto server_id = LandscapeId::Create(Attribute(*server, "uuid"));
                    if (server_id.IsOk() && server_id.Value().Value() == reference.Value().Value()) {
                        if (selected && !SameAttributes(*selected, *server)) duplicate = true;
                        selected = server;
                    }
                }
            }
            if (duplicate) destination.message_server_error = "Duplicate message-server UUID in landscape files.";
            else if (!selected) destination.message_server_error = "Missing or invalid message-server reference in landscape destination.";
            else {
                auto route = MessageServerRoute::Create(Attribute(*selected, "host"),
                    Attribute(*selected, "port"), Attribute(*selected, "name"), destination.server);
                if (route.IsErr()) destination.message_server_error = "Invalid message-server route: " + route.Error();
                else destination.message_server = std::move(route).Value();
            }
        }
        const auto client = Attribute(*service, "client");
        if (!client.empty()) {
            auto parsed = SapClient::Create(client);
            if (parsed.IsErr()) return Parsed::Err("Invalid SAP client in landscape destination.");
            destination.client = std::move(parsed).Value();
        }
        destination.user = Attribute(*service, "user");
        const auto language = Attribute(*service, "language");
        if (!language.empty()) {
            auto parsed_language = SapLanguage::Create(language);
            if (parsed_language.IsErr()) return Parsed::Err("Unsupported logon language; use a two-letter ISO language.");
            destination.language = std::move(parsed_language).Value();
        }
        destination.snc_partner = Attribute(*service, "sncname");
        destination.snc_qop = Attribute(*service, "sncop");
        destination.snc_without_sso = Attribute(*service, "sncnosso") == "1";
        destination.routed = !Attribute(*service, "routerid").empty();
        destinations.push_back(std::move(destination));
    }
    return Parsed::Ok(std::move(destinations));
}
bool IsNetworkPath(std::string_view value) {
    const auto separator = [](char ch) { return ch == '/' || ch == '\\'; };
    return value.size() >= 2 && separator(value[0]) && separator(value[1]);
}

Result<std::filesystem::path, std::string> IncludePath(const std::string& url) {
    using PathResult = Result<std::filesystem::path, std::string>;
    std::string local = url;
    if (local.rfind("file:", 0) == 0) {
        local.erase(0, 5);
        if (local.rfind("//", 0) == 0) {
            local.erase(0, 2);
            if (local.rfind("localhost/", 0) == 0) local.erase(0, 9);
        }
        if (local.empty() || local.front() != '/') {
            return PathResult::Err("Remote file includes are not fetched; supply a local landscape copy.");
        }
#ifdef _WIN32
        if (local.size() > 3 && local[2] == ':') local.erase(0, 1);
#endif
        std::string decoded;
        for (std::size_t i = 0; i < local.size(); ++i) {
            if (local[i] != '%') { decoded += local[i]; continue; }
            if (i + 2 >= local.size()) return PathResult::Err("Invalid escaped include URL.");
            unsigned int value = 0;
            const auto parsed = std::from_chars(local.data() + i + 1, local.data() + i + 3, value, 16);
            if (parsed.ec != std::errc{} || parsed.ptr != local.data() + i + 3 || value == 0) {
                return PathResult::Err("Invalid escaped include URL.");
            }
            decoded += static_cast<char>(value);
            i += 2;
        }
        local = std::move(decoded);
    } else if (local.find("://") != std::string::npos) {
        return PathResult::Err("Remote includes are not fetched; supply a local landscape copy.");
    }
    if (const auto error = ValidateUtf8Text(local, false)) return PathResult::Err(*error);
    if (IsNetworkPath(local)) {
        return PathResult::Err("Remote network-share includes are not fetched.");
    }
    if (local.empty()) return PathResult::Err("An include URL is empty.");
    return PathResult::Ok(std::filesystem::u8path(local));
}
} // namespace

Result<std::vector<LandscapeDestination>, std::string> LoadLandscape(
    const std::filesystem::path& path,
    const std::optional<std::filesystem::path>& include_root) {
    using Loaded = Result<std::vector<LandscapeDestination>, std::string>;
    if (IsNetworkPath(path.u8string()) || (include_root && IsNetworkPath(include_root->u8string()))) {
        return Loaded::Err("Remote network-share landscapes and include roots are not read.");
    }
    std::optional<std::filesystem::path> root;
    std::error_code ec;
    if (include_root) {
        root = std::filesystem::canonical(*include_root, ec);
        if (ec || !std::filesystem::is_directory(*root, ec) || ec) {
            return Loaded::Err("The include-root must be a readable local directory.");
        }
    }
    std::set<std::filesystem::path> active;
    std::set<std::filesystem::path> loaded;
    tinyxml2::XMLDocument combined;
    auto* combined_root = combined.NewElement("Landscape");
    combined.InsertEndChild(combined_root);
    auto* combined_services = combined.NewElement("Services");
    combined_root->InsertEndChild(combined_services);
    auto* combined_servers = combined.NewElement("Messageservers");
    combined_root->InsertEndChild(combined_servers);
    std::size_t total_bytes = 0;
    std::function<std::optional<std::string>(const std::filesystem::path&, std::size_t)> visit;
    visit = [&](const std::filesystem::path& file, std::size_t depth) -> std::optional<std::string> {
        if (depth > 16 || loaded.size() + active.size() >= 128) return "Landscape include limit exceeded.";
        std::error_code error;
        const auto canonical = std::filesystem::weakly_canonical(file, error);
        if (error) return "Cannot resolve a landscape file for reading.";
        if (depth > 0) {
            if (!root) return "Local includes require an explicit --include-root directory.";
            const auto mismatch = std::mismatch(root->begin(), root->end(), canonical.begin(), canonical.end());
            if (mismatch.first != root->end()) return "A landscape include is outside the allowed include-root.";
        }
        if (active.count(canonical)) return "Landscape include cycle detected.";
        if (loaded.count(canonical)) return std::nullopt;
        if (!std::filesystem::is_regular_file(canonical, error) || error) return "Cannot read a regular landscape file.";
        std::ifstream input(canonical, std::ios::binary);
        if (!input) return "Cannot read the selected landscape file.";
        constexpr std::size_t file_limit = 4 * 1024 * 1024;
        std::string xml(file_limit + 1, '\0');
        input.read(xml.data(), static_cast<std::streamsize>(xml.size()));
        const auto count = input.gcount();
        if (input.bad()) return "Cannot read the complete landscape file.";
        if (count > static_cast<std::streamsize>(file_limit)) return "Landscape exceeds the 4 MiB size limit.";
        xml.resize(static_cast<std::size_t>(count));
        total_bytes += xml.size();
        if (total_bytes > 16 * 1024 * 1024) return "Landscape includes exceed the total size limit.";
        if (const auto invalid = ValidateUtf8Text(xml, true)) return invalid;
        tinyxml2::XMLDocument document;
        if (document.Parse(xml.data(), xml.size()) != tinyxml2::XML_SUCCESS) return "Malformed landscape XML.";
        if (!document.RootElement() || std::string_view(document.RootElement()->Name()) != "Landscape") {
            return "Expected a SAP UI Landscape document.";
        }
        active.insert(canonical);
        if (const auto* servers = document.RootElement()->FirstChildElement("Messageservers")) {
            for (const auto* server = servers->FirstChildElement("Messageserver"); server;
                 server = server->NextSiblingElement("Messageserver")) {
                combined_servers->InsertEndChild(server->DeepClone(&combined));
            }
        }
        if (const auto* services = document.RootElement()->FirstChildElement("Services")) {
            for (const auto* service = services->FirstChildElement("Service"); service;
                 service = service->NextSiblingElement("Service")) {
                combined_services->InsertEndChild(service->DeepClone(&combined));
            }
        }
        const auto* includes = document.RootElement()->FirstChildElement("Includes");
        std::vector<std::pair<int, std::string>> ordered;
        if (includes) {
            for (const auto* include = includes->FirstChildElement("Include"); include;
                 include = include->NextSiblingElement("Include")) {
                const auto index = Attribute(*include, "index");
                int number = 0;
                const auto result = std::from_chars(index.data(), index.data() + index.size(), number);
                if (result.ec != std::errc{} || result.ptr != index.data() + index.size() || number < 0) {
                    return "Landscape include needs a nonnegative integer index.";
                }
                ordered.emplace_back(number, Attribute(*include, "url"));
            }
        }
        std::stable_sort(ordered.begin(), ordered.end(),
                         [](const auto& left, const auto& right) { return left.first < right.first; });
        for (const auto& include : ordered) {
            const auto target = IncludePath(include.second);
            if (target.IsErr()) return target.Error();
            if (!root) return "Local includes require an explicit --include-root directory.";
            const auto next = target.Value().is_absolute() ? target.Value() : canonical.parent_path() / target.Value();
            const auto failure = visit(next, depth + 1);
            if (failure) return failure;
        }
        active.erase(canonical);
        loaded.insert(canonical);
        return std::nullopt;
    };
    const auto failure = visit(path, 0);
    if (failure) return Loaded::Err(*failure);
    tinyxml2::XMLPrinter printer;
    combined.Print(&printer);
    return ParseLandscape(printer.CStr());
}
} // namespace erpl_adt
