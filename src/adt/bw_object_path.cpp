#include <erpl_adt/adt/bw_object_path.hpp>

#include <erpl_adt/core/url.hpp>

#include <algorithm>
#include <cctype>

namespace erpl_adt {

namespace {

std::string ToLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

} // anonymous namespace

std::string BwObjectPath(const std::string& type, const std::string& name,
                         const std::string& version, const std::string& source_system) {
    std::string path = "/sap/bw/modeling/" + UrlEncode(ToLower(type)) + "/" +
                       UrlEncode(ToLower(name));
    if (!source_system.empty()) path += "/" + UrlEncode(source_system);
    if (!version.empty()) path += "/" + UrlEncode(version);
    return path;
}

} // namespace erpl_adt
