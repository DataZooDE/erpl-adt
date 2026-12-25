#include <erpl_adt/adt/catalog_ids.hpp>

#include "sha256.hpp"

#include <string>

namespace erpl_adt {

namespace {

// Escapes '\' and '|' so that concatenating escaped fields with a literal
// '|' separator is unambiguous — without this, ("TABL|DT", "MARA") and
// ("TABL", "DT|MARA") would hash to identical bytes.
void AppendEscaped(std::string& out, std::string_view field) {
    for (char c : field) {
        if (c == '\\' || c == '|') out += '\\';
        out += c;
    }
}

} // anonymous namespace

EntityId DeriveEntityId(std::string_view system_sid,
                         CatalogDomain domain,
                         std::string_view object_type,
                         std::string_view technical_name) {
    std::string input;
    input.reserve(system_sid.size() + object_type.size() + technical_name.size() + 16);
    AppendEscaped(input, system_sid);
    input += '|';
    AppendEscaped(input, ToString(domain));
    input += '|';
    AppendEscaped(input, object_type);
    input += '|';
    AppendEscaped(input, technical_name);

    return EntityId::Create(Sha256Hex(input)).Value();
}

} // namespace erpl_adt
