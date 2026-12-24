#pragma once

#include <erpl_adt/adt/bw_iobj.hpp>
#include <erpl_adt/adt/bw_json.hpp>

#include <nlohmann/json.hpp>
#include <tinyxml2.h>

namespace erpl_adt::bw_iobj {

// Everything of the document that BwIobjOptions holds.
void ReadOptions(const tinyxml2::XMLElement* root, BwInfoObjectDetail& d);

// Adds it to the JSON of the InfoObject.
void AddOptionsJson(const BwInfoObjectDetail& d, nlohmann::json& j);

// The important ones for the text output.
void AddOptionsLines(const BwInfoObjectDetail& d, BwLines& lines);

}  // namespace erpl_adt::bw_iobj
