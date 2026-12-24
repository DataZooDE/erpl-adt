#pragma once

#include <string>

namespace erpl_adt {

// <anonymizationRule> of an InfoObject or a DataStore object.
struct BwAnonymizationRule {
    std::string name;
    std::string name_type;
    std::string rule_content_type;
    std::string rule_def;
    std::string rule_sub_type;
    std::string rule_type;
};

}  // namespace erpl_adt
