#pragma once

#include <erpl_adt/adt/bw_json.hpp>
#include <erpl_adt/adt/bw_lineage.hpp>

#include <tinyxml2.h>

namespace erpl_adt::bw_adso {

// Everything of the document that BwAdsoOptions holds.
void ReadOptions(const tinyxml2::XMLElement* root, BwAdsoDetail& d);

// Adds it to the JSON of the DataStore object.
void AddOptionsJson(const BwAdsoDetail& d, nlohmann::json& j);

// The important ones for the text output.
void AddOptionsLines(const BwAdsoDetail& d, BwLines& lines);

}  // namespace erpl_adt::bw_adso
