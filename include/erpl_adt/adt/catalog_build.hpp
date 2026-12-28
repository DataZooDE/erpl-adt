#pragma once

#include <functional>
#include <erpl_adt/adt/bw_export.hpp>
#include <erpl_adt/adt/catalog_model.hpp>
#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>

#include <map>
#include <optional>
#include <chrono>
#include <set>
#include <string>
#include <vector>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// CatalogBuildOptions — scope for a catalog build.
//
// `packages` walks ABAP/DDIC/CDS objects via ListPackageTree (recursive);
// `infoareas` walks BW objects via BwExportInfoarea. Either may be empty.
// ---------------------------------------------------------------------------
// When a long read says how far it is: every 25 objects, and when `every` has
// passed since it last did.
class ProgressThrottle {
public:
    ProgressThrottle(std::chrono::steady_clock::duration every,
                     std::chrono::steady_clock::time_point start)
        : every_(every), last_(start) {}
    [[nodiscard]] bool Due(std::size_t done, std::chrono::steady_clock::time_point now) {
        if (done % 25 != 0 && now - last_ < every_) return false;
        last_ = now;
        return true;
    }

private:
    std::chrono::steady_clock::duration every_;
    std::chrono::steady_clock::time_point last_;
};

struct CatalogBuildOptions {
    std::string system_sid;
    std::vector<std::string> packages;
    std::vector<std::string> infoareas;
    std::optional<std::string> type_filter;  // e.g. "TABL", "CLAS" — ABAP/DDIC scope only
    int max_depth = 50;
    bool resolve_ddic_types = false;  // true = enrich TABL fields via data-element lookups (slower)
    // true = also stash each object's full raw source/XML into
    // CatalogEntity.raw_json — a fallback for whatever isn't structurally
    // modeled yet. Off by default: a full-system crawl already touches
    // thousands of objects, and most of them are never opened again, so
    // carrying full source for all of them by default would bloat the
    // DB for little benefit.
    bool include_raw_source = false;
    // BW: read every InfoObject the objects refer to (--no-iobj-details).
    bool iobj_details = true;
    // BW: fetch the ABAP source of transformation routines
    // (--with-routine-source; implied by include_raw_source).
    bool with_routine_source = false;
    // BW: names of stored process chains of the infoarea. One that runs none of
    // its DTPs any more would not be met.
    std::set<std::string> known_chains = {};
    // Told after each object of a package or infoarea that was read: how many
    // of the current scope so far.
    std::function<void(std::size_t)> on_object = {};
};

// What the BW scopes of one run share, so that each InfoObject is read once.
struct CatalogBwCache {
    BwIobjCache iobjects;
    std::set<std::string> emitted;  // InfoObjects already in a feed
};

// ---------------------------------------------------------------------------
// CatalogBuild — walk a scope and normalize into a Catalog Feed v1.
//
// Reuses existing readers (ListPackageTree, GetTableDefinition,
// GetCdsStructure, BwExportInfoarea) — this is a mapping/aggregation layer,
// not a new extraction protocol. Partial-failure tolerant: an unresolved
// object is recorded in feed.warnings, not a hard error — one bad object
// must not fail the whole build.
//
// Never hard-fails except for i/o errors unrelated to any single object
// (e.g. session/auth failure surfaces immediately since nothing downstream
// can succeed either).
// ---------------------------------------------------------------------------
[[nodiscard]] Result<CatalogFeed, Error> CatalogBuild(
    IAdtSession& session,
    const CatalogBuildOptions& options);

// ---------------------------------------------------------------------------
// CatalogScopeRead — what the walk of one scope proves. "Not in the feed" means
// "gone" only for `listed` (GitHub #133). How much is known of a single object
// is in CatalogEntity::detail. Everything missing is in feed.warnings too.
// ---------------------------------------------------------------------------
struct CatalogScopeRead {
    // Packages, or the infoarea, whose objects are all in the feed. What the
    // user left out (max_depth, type_filter) is not in here and no failure.
    std::set<std::string> listed;
    // Packages of which some objects are unknown. Another scope of the same run
    // can have listed them, but then without the part that failed here.
    std::set<std::string> not_listed;
    // Entities whose edges are all in the feed (CatalogEdge::owner_id).
    std::set<std::string> edges_read;
    // Something that was asked for could not be read.
    bool failed = false;
    // SAP says there is no such package or infoarea.
    bool missing = false;
    // An infoarea with nothing in its list. SAP answers that way for an empty
    // one and for one that does not exist.
    bool listed_nothing = false;
    // Referenced InfoObjects whose definition was not read. They do not make
    // the scope one to resume, but the run is not complete.
    std::set<std::string> unread;
    // Routines whose source was asked for and not read; as `unread`.
    std::set<std::string> code_unread;
    // SAP does not let a part of the definitions be read (process chains, the
    // steps of a transformation); as `unread`.
    bool details_unread = false;
    // The process chains were read: a known one that is not in the feed is gone.
    bool chains_read = false;
};

// ---------------------------------------------------------------------------
// Per-item building blocks, exposed so CatalogSync's resumable loop
// (adt/catalog_sync.hpp) can process one package/infoarea at a time with a
// checkpoint written between items, instead of only via CatalogBuild's
// single all-or-nothing walk of the whole scope. `seen_ids` must be the same
// set threaded across every call in a run: the entities that were read, so that
// overlapping scopes read them once. Run RemoveDuplicates on the feed afterwards.
// ---------------------------------------------------------------------------
[[nodiscard]] bool IsFatalForWholeBuild(const Error& error);

// Leaves one entity per id, the one that is known best, and one edge per id. An
// object can be listed by one scope and only mentioned by another.
void RemoveDuplicates(CatalogFeed& feed);

// One warning per object type whose definitions are not completely understood.
[[nodiscard]] std::vector<std::string> UnknownPartsWarnings(
    const std::map<std::string, std::set<std::string>>& by_type);

[[nodiscard]] Result<CatalogScopeRead, Error> BuildAbapDdicCdsScope(
    IAdtSession& session, const std::string& package, const CatalogBuildOptions& options,
    CatalogFeed& feed, std::set<std::string>& seen_ids);

[[nodiscard]] Result<CatalogScopeRead, Error> BuildBwScope(
    IAdtSession& session, const std::string& infoarea, const CatalogBuildOptions& options,
    CatalogFeed& feed, std::set<std::string>& seen_ids, CatalogBwCache* cache = nullptr);

} // namespace erpl_adt
