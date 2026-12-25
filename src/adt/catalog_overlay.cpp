#include <erpl_adt/adt/catalog_overlay.hpp>

#include <yaml-cpp/yaml.h>

#include <cctype>

namespace erpl_adt {

namespace {

} // anonymous namespace

std::optional<std::string> NormalizeConfidentiality(const std::string& value) {
    const auto lower = [](std::string text) {
        for (auto& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return text;
    };
    if (value.empty()) return value;
    for (const char* allowed : {"Public", "Internal", "Confidential"}) {
        if (lower(value) == lower(allowed)) return std::string(allowed);
    }
    return std::nullopt;
}

std::optional<std::string> CheckOverlayEntry(OverlayEntry& entry) {
    if (!entry.definition && !entry.owner && !entry.lob && !entry.confidentiality) {
        return "nothing to curate: give definition, owner, lob or confidentiality "
               "(\"\" clears a field)";
    }
    if (entry.confidentiality) {
        auto normal = NormalizeConfidentiality(*entry.confidentiality);
        if (!normal) {
            return "invalid confidentiality '" + *entry.confidentiality +
                   "' (expected Public|Internal|Confidential)";
        }
        entry.confidentiality = std::move(normal);
    }
    return std::nullopt;
}

Result<std::vector<OverlayEntry>, std::string> ParseOverlayYaml(const std::string& yaml_text) {
    std::vector<OverlayEntry> entries;
    if (yaml_text.find_first_not_of(" \t\r\n") == std::string::npos) {
        return Result<std::vector<OverlayEntry>, std::string>::Ok(std::move(entries));
    }

    YAML::Node root;
    try {
        root = YAML::Load(yaml_text);
    } catch (const YAML::Exception& ex) {
        return Result<std::vector<OverlayEntry>, std::string>::Err(
            std::string("Invalid overlay YAML: ") + ex.what());
    }

    if (!root.IsDefined() || root.IsNull()) {
        return Result<std::vector<OverlayEntry>, std::string>::Ok(std::move(entries));
    }
    if (!root.IsMap()) {
        return Result<std::vector<OverlayEntry>, std::string>::Err(
            "Overlay YAML must be a map keyed by entity_id");
    }

    for (const auto& kv : root) {
        OverlayEntry entry;
        entry.entity_id = kv.first.as<std::string>();
        const auto& node = kv.second;
        if (!node.IsMap()) {
            return Result<std::vector<OverlayEntry>, std::string>::Err(
                "Overlay entry '" + entry.entity_id + "' must be a map of business fields");
        }

        const auto fail = [&entry](const std::string& why) {
            return Result<std::vector<OverlayEntry>, std::string>::Err(
                "Overlay entry '" + entry.entity_id + "': " + why);
        };
        for (const auto& field : node) {
            const auto key = field.first.as<std::string>();
            auto* target = key == "definition"        ? &entry.definition
                           : key == "owner"           ? &entry.owner
                           : key == "lob"             ? &entry.lob
                           : key == "confidentiality" ? &entry.confidentiality
                                                      : nullptr;
            if (target == nullptr) {
                return fail("unknown field '" + key +
                            "' (definition, owner, lob, confidentiality)");
            }
            if (!field.second.IsScalar()) {
                return fail("'" + key + "' needs a text; \"\" clears the field");
            }
            *target = field.second.as<std::string>();
        }
        if (auto why = CheckOverlayEntry(entry)) return fail(*why);

        entries.push_back(std::move(entry));
    }

    return Result<std::vector<OverlayEntry>, std::string>::Ok(std::move(entries));
}

ApplyOverlayResult ApplyOverlay(ICatalogStore& store, const std::vector<OverlayEntry>& entries,
                                 const std::string& curated_by) {
    ApplyOverlayResult result;

    for (auto entry : entries) {
        if (auto why = CheckOverlayEntry(entry)) {
            result.write_errors.push_back(entry.entity_id + ": " + *why);
            continue;
        }
        auto id = EntityId::Create(entry.entity_id);
        if (id.IsErr()) {
            result.orphan_ids.push_back(entry.entity_id);
            continue;
        }

        auto existing = store.GetEntity(id.Value());
        if (existing.IsErr()) {
            result.write_errors.push_back(entry.entity_id + ": " + existing.Error().ToString());
            continue;
        }
        if (!existing.Value().has_value()) {
            result.orphan_ids.push_back(entry.entity_id);
            continue;
        }

        ICatalogStore::OverlayFields fields;
        fields.definition = entry.definition;
        fields.owner = entry.owner;
        fields.lob = entry.lob;
        fields.confidentiality = entry.confidentiality;

        auto apply_result = store.ApplyOverlay(id.Value(), fields, curated_by);
        if (apply_result.IsErr()) {
            result.write_errors.push_back(entry.entity_id + ": " + apply_result.Error().ToString());
            continue;
        }
        ++result.applied_count;
    }

    if (result.applied_count > 0) {
        auto refreshed = store.RefreshSearchIndex();
        if (refreshed.IsErr()) result.write_errors.push_back(refreshed.Error().ToString());
    }

    return result;
}

} // namespace erpl_adt
