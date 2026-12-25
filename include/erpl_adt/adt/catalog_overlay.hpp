#pragma once

#include <erpl_adt/core/catalog_types.hpp>
#include <erpl_adt/core/result.hpp>
#include <erpl_adt/storage/i_catalog_store.hpp>

#include <optional>
#include <string>
#include <vector>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// OverlayEntry — one YAML entry: an entity_id and the business fields to
// curate onto it.
// ---------------------------------------------------------------------------
struct OverlayEntry {
    std::string entity_id;
    std::optional<std::string> definition;
    std::optional<std::string> owner;
    std::optional<std::string> lob;
    std::optional<std::string> confidentiality;  // Public | Internal | Confidential
};

// ---------------------------------------------------------------------------
// ParseOverlayYaml — parses a business-overlay YAML file, keyed by entity_id:
//
//   <entity_id>:
//     definition: "..."
//     owner: "..."
//     lob: "..."
//     confidentiality: Public|Internal|Confidential
//
// Pure/I-O-free — no store or SAP access. What would be dropped in silence is a
// parse error: an unknown key, an entry without a field, a value that is not a
// text (also a bare `owner:` or null; "" clears a field) and a confidentiality
// that is none of the three.
// ---------------------------------------------------------------------------
[[nodiscard]] Result<std::vector<OverlayEntry>, std::string> ParseOverlayYaml(
    const std::string& yaml_text);

// The stored form of a confidentiality level: Public, Internal or Confidential,
// read in any case; "" (clear) stays. nullopt for anything else.
[[nodiscard]] std::optional<std::string> NormalizeConfidentiality(const std::string& value);

// Why an entry cannot be applied (no field, or an unknown confidentiality), and
// the confidentiality in its stored form. nullopt: it can.
[[nodiscard]] std::optional<std::string> CheckOverlayEntry(OverlayEntry& entry);

// ---------------------------------------------------------------------------
// ApplyOverlayResult — outcome of applying a parsed overlay to a store.
// ---------------------------------------------------------------------------
struct ApplyOverlayResult {
    int applied_count = 0;
    std::vector<std::string> orphan_ids;   // entries whose entity_id doesn't exist (FR-11)
    std::vector<std::string> write_errors; // store-level failures, keyed by entity_id in the message
};

// ---------------------------------------------------------------------------
// ApplyOverlay — writes each entry's business fields into `store`,
// collecting orphans (unknown entity_id) rather than failing the whole
// batch on one bad entry.
// ---------------------------------------------------------------------------
[[nodiscard]] ApplyOverlayResult ApplyOverlay(ICatalogStore& store,
                                               const std::vector<OverlayEntry>& entries,
                                               const std::string& curated_by);

} // namespace erpl_adt
