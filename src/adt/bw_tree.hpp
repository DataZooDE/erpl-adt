#pragma once

#include <nlohmann/json.hpp>
#include <tinyxml2.h>

#include <set>
#include <string>

namespace erpl_adt::bw_tree {

// A BW modeling element as JSON, for the documents whose only schema is the
// EMF model of SAP's Eclipse client (query elements and DTPs):
//
// - attributes and children are keys in snake_case ("sapHANAExecution" becomes
//   "sap_hanaexecution"), the xsi:type is "kind";
// - an element with only text is that text, the text beside attributes or
//   children is "text";
// - elements a document holds many of are arrays, even when there is one; any
//   other that occurs more than once is an array too, so nothing is lost;
// - a value of a name that is a boolean or a number is typed, if it is one.
//
// An attribute whose key a child takes too becomes "<key>_attribute".
[[nodiscard]] nlohmann::json ElementToJson(const tinyxml2::XMLElement* element);

// The JSON key of an XML name.
[[nodiscard]] std::string SnakeName(std::string_view name);

// Keys of `add` that `into` does not have, at any depth: objects are merged,
// arrays element by element, and what is there already stays as it is.
void AddMissing(nlohmann::json& into, const nlohmann::json& add);

}  // namespace erpl_adt::bw_tree
