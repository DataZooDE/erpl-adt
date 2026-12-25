#pragma once

#include <erpl_adt/adt/catalog_model.hpp>
#include <erpl_adt/core/result.hpp>

#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// CatalogSearchHit — one ranked result from ICatalogStore::Search.
// ---------------------------------------------------------------------------
struct CatalogSearchHit {
    CatalogEntity entity;
    double score = 0.0;
};

// ---------------------------------------------------------------------------
// SyncCheckpointState — resumable progress for CatalogSync's per-item loop,
// persisted inside the same DuckDB file as the catalog data (not a separate
// sidecar file) so there's exactly one artifact to move/copy/back up. At
// most one checkpoint exists at a time — starting a fresh (non-resumed)
// sync replaces it. `exists = false` means nothing to resume (a normal,
// non-error state, e.g. before the first-ever sync of a fresh file).
// ---------------------------------------------------------------------------
struct SyncCheckpointState {
    bool exists = false;
    bool interrupted = false;  // true if the last recorded status was "interrupted"
    std::string sid;
    std::vector<std::string> requested_packages;
    std::vector<std::string> requested_infoareas;
    std::set<std::string> completed_packages;
    std::set<std::string> completed_infoareas;
    // The options the completed scopes were read with, as given to
    // ResetSyncCheckpoint. Empty in a file written before they were stored.
    std::string read_options;
};

// Whose package_or_infoarea a filter means. A BW object is never in the list of
// an ABAP package, even if an older version stored that package as its scope.
enum class CatalogScopeKind { Any, Package, Infoarea };

// ---------------------------------------------------------------------------
// ICatalogStore — abstract read/write interface over the persisted catalog
// (DuckDB-backed today; abstracted so callers — CLI, MCP tools, tests — never
// depend on DuckDB directly). Mirrors the IAdtSession/IXmlCodec abstraction
// discipline: constructor-injectable, hand-mockable, no hidden globals.
// ---------------------------------------------------------------------------
class ICatalogStore {
public:
    virtual ~ICatalogStore() = default;

    // Runs `write`: everything it writes to this store is committed together,
    // or, if it returns an error or one of its writes fails, not at all. The
    // search index is rebuilt once, after the commit. A batch inside a batch
    // is part of the outer one.
    [[nodiscard]] virtual Result<void, Error> InBatch(
        const std::function<Result<void, Error>()>& write) = 0;

    // Writes every entity/field/edge in `feed` (upsert by primary key) and
    // rebuilds the derived search text/FTS index. Does not touch sync_runs.
    [[nodiscard]] virtual Result<void, Error> WriteFeed(const CatalogFeed& feed) = 0;

    [[nodiscard]] virtual Result<std::optional<CatalogEntity>, Error> GetEntity(
        const EntityId& id) = 0;

    // The ids of the entities with this technical name (case-insensitive),
    // ordered by id; `object_type` narrows them when it is not empty.
    [[nodiscard]] virtual Result<std::vector<EntityId>, Error> FindEntitiesByName(
        const std::string& technical_name, const std::string& object_type = "") = 0;

    [[nodiscard]] virtual Result<std::vector<CatalogField>, Error> GetFields(
        const EntityId& entity_id) = 0;

    // The rows of the bw_* tables for one entity; empty for a non-BW entity
    // and for a file written before these tables existed.
    [[nodiscard]] virtual Result<std::vector<CatalogBwRow>, Error> GetBwRows(
        const EntityId& entity_id) = 0;

    // GetBwRows of many entities, with one query per bw table. An entity
    // without rows is left out.
    [[nodiscard]] virtual Result<std::map<std::string, std::vector<CatalogBwRow>>, Error>
        GetBwRowsOf(const std::vector<EntityId>& ids) = 0;

    // The SAP systems the stored entities come from.
    [[nodiscard]] virtual Result<std::set<std::string>, Error> ListSystemIds() = 0;

    // The ids of the entities of one SAP system.
    [[nodiscard]] virtual Result<std::set<std::string>, Error> ListEntityIdsOfSystem(
        const std::string& system_sid) = 0;

    // Edges pointing AT `id` (catalog-wide where-used) and edges pointing
    // FROM `id` (outgoing lineage/uses), ordered by edge id and each capped at
    // `max_results`. `offset` continues where a former call stopped.
    [[nodiscard]] virtual Result<std::vector<CatalogEdge>, Error> GetEdgesTo(
        const EntityId& id, int max_results, int offset = 0) = 0;
    [[nodiscard]] virtual Result<std::vector<CatalogEdge>, Error> GetEdgesFrom(
        const EntityId& id, int max_results, int offset = 0) = 0;

    // Latest first. With `status`, only the runs that ended like that.
    [[nodiscard]] virtual Result<std::vector<CatalogSyncRunSummary>, Error> RecentSyncRuns(
        int max_results, const std::string& status = "") = 0;

    struct CatalogStats {
        int64_t entity_count = 0;
        int64_t field_count = 0;
        int64_t edge_count = 0;
        int64_t unresolved_edge_count = 0;
        int64_t curated_entity_count = 0;
    };
    [[nodiscard]] virtual Result<CatalogStats, Error> Stats() = 0;

    // One row per distinct (domain, object_type) actually present in the
    // catalog, with a count — lets a caller (the Discover UI's object-type
    // filter) offer exactly what's really there instead of a hardcoded
    // guess at every domain's possible object types (which vary a lot,
    // especially BW: IOBJ/ADSO/CUBE/ELEM/... vs ABAP's TABL/CLAS/FUGR/...).
    struct ObjectTypeCount {
        std::string domain;
        std::string object_type;
        int64_t count = 0;
    };
    // `query` narrows counts to the same match a SearchFtsPage call with
    // this query text would return — empty (or "*") means "browse all",
    // matching SearchFtsPage's own convention, so the Discover UI's chip
    // counts stay in sync with whatever the user has actually typed
    // instead of always reflecting the whole catalog.
    [[nodiscard]] virtual Result<std::vector<ObjectTypeCount>, Error> ListObjectTypeCounts(
        const std::string& query = "") = 0;

    // One row per distinct (domain, object_type, object_subtype) actually
    // present — a level deeper than ListObjectTypeCounts, only meaningful
    // where object_subtype is set (BW ELEM today: REP/VAR/CKF/RKF/FILT/STR).
    // Kept as its own method rather than widening ListObjectTypeCounts so
    // the existing (domain, object_type) grain — and the object-type filter
    // counts that already depend on it — don't change.
    struct ObjectSubtypeCount {
        std::string domain;
        std::string object_type;
        std::string object_subtype;
        int64_t count = 0;
    };
    [[nodiscard]] virtual Result<std::vector<ObjectSubtypeCount>, Error>
        ListObjectSubtypeCounts(const std::string& query = "") = 0;

    // Curation of an object that a sync or a build no longer found. It is kept,
    // and goes back onto the object when one with the same id (system, type,
    // name) is written again.
    struct OrphanedCuration {
        std::string system_sid;
        std::string object_type;
        std::string technical_name;
    };
    [[nodiscard]] virtual Result<std::vector<OrphanedCuration>, Error> ListOrphanedCuration() = 0;

    // Business overlay fields for one entity (`catalog annotate`, P3).
    // std::nullopt fields are left unchanged; empty string clears a field.
    // Fails (rather than silently creating a stub) if `id` isn't an
    // existing entity — an overlay entry with no matching entity is an
    // orphan, reported by the caller, not written.
    struct OverlayFields {
        std::optional<std::string> definition;
        std::optional<std::string> owner;
        std::optional<std::string> lob;
        std::optional<std::string> confidentiality;
    };
    [[nodiscard]] virtual Result<void, Error> ApplyOverlay(
        const EntityId& id, const OverlayFields& fields, const std::string& curated_by) = 0;

    // Makes what ApplyOverlay wrote searchable. It rebuilds the whole text
    // index, so call it once after a batch.
    [[nodiscard]] virtual Result<void, Error> RefreshSearchIndex() = 0;

    // --- Reading many at once ------------------------------------------
    // What an export of a whole catalog reads: one call for a batch of
    // entities instead of three queries each. The answers are those of
    // GetEntity, GetFields and GetEdgesFrom; an unknown id is left out.
    // The defaults ask one by one.
    [[nodiscard]] virtual Result<std::vector<CatalogEntity>, Error> GetEntities(
        const std::vector<EntityId>& ids) {
        using R = Result<std::vector<CatalogEntity>, Error>;
        std::vector<CatalogEntity> entities;
        for (const auto& id : ids) {
            auto found = GetEntity(id);
            if (found.IsErr()) return R::Err(std::move(found).Error());
            auto entity = std::move(found).Value();
            if (entity.has_value()) entities.push_back(std::move(*entity));
        }
        return R::Ok(std::move(entities));
    }
    [[nodiscard]] virtual Result<std::map<std::string, std::vector<CatalogField>>, Error>
        GetFieldsOf(const std::vector<EntityId>& ids) {
        using R = Result<std::map<std::string, std::vector<CatalogField>>, Error>;
        std::map<std::string, std::vector<CatalogField>> fields;
        for (const auto& id : ids) {
            auto found = GetFields(id);
            if (found.IsErr()) return R::Err(std::move(found).Error());
            if (!found.Value().empty()) fields[id.Value()] = std::move(found).Value();
        }
        return R::Ok(std::move(fields));
    }
    [[nodiscard]] virtual Result<std::map<std::string, std::vector<CatalogEdge>>, Error>
        GetEdgesFromOf(const std::vector<EntityId>& ids) {
        using R = Result<std::map<std::string, std::vector<CatalogEdge>>, Error>;
        std::map<std::string, std::vector<CatalogEdge>> edges;
        for (const auto& id : ids) {
            auto found = GetEdgesFrom(id, std::numeric_limits<int>::max() - 1);
            if (found.IsErr()) return R::Err(std::move(found).Error());
            if (!found.Value().empty()) edges[id.Value()] = std::move(found).Value();
        }
        return R::Ok(std::move(edges));
    }

    // How many objects each (domain, system, package or InfoArea) holds; an
    // empty name: objects without one. What can be exported is read off this
    // without reading the objects.
    struct ScopeCount {
        std::string domain;
        std::string system_sid;
        std::string package_or_infoarea;
        int64_t count = 0;
    };
    [[nodiscard]] virtual Result<std::vector<ScopeCount>, Error> ListScopeCounts() {
        return Result<std::vector<ScopeCount>, Error>::Ok({});
    }

    // An object of what a scoped export holds. A scope is a BW InfoArea or an
    // ABAP package of one system.
    struct ScopeObject {
        std::string kind;  // "infoarea" | "package"
        std::string system_sid;
        std::string name;
        std::string id;
        std::string reason;  // member | connector | referenced
    };
    // The objects of the scope `name`, or of every scope when it is empty, in one
    // query. SAP gives transformations, DTPs and InfoObjects no InfoArea, so
    // besides its members a scope has, over BW edges: the providers its
    // providers are composed of, the transformations and DTPs that load them
    // with their sources, and the InfoObjects all of these refer to.
    [[nodiscard]] virtual Result<std::vector<ScopeObject>, Error> ListScopeObjects(
        const std::string& name, CatalogScopeKind kind) = 0;

    // The edges that point at one of `ids`, ordered by target and edge id.
    [[nodiscard]] virtual Result<std::vector<CatalogEdge>, Error> GetEdgesToOf(
        const std::vector<EntityId>& ids) = 0;

    // --- Incremental sync (P4) -----------------------------------------
    // Currently-stored entity IDs, for diffing against a freshly built
    // feed (added = in feed, not here; removed = here, not in feed).
    // `package_or_infoarea_filter` restricts to entities whose
    // package_or_infoarea is in the list — a `catalog sync --package A`
    // must only ever consider A's own entities as candidates for removal,
    // never delete entities belonging to some other previously-sunk
    // package/infoarea that simply wasn't part of this sync's scope. An
    // empty filter means "all entities" (used by full-feed comparisons).
    [[nodiscard]] virtual Result<std::vector<std::string>, Error> ListEntityIds(
        const std::vector<std::string>& package_or_infoarea_filter = {},
        CatalogScopeKind kind = CatalogScopeKind::Any) = 0;

    // BW InfoObjects that no scope lists (no package_or_infoarea) and that no
    // other object leads to, directly or through other InfoObjects. They were
    // read because something referred to them, and nothing does any more. One
    // that was curated is never among them: its text cannot be read again.
    [[nodiscard]] virtual Result<std::vector<std::string>, Error>
        ListUnreferencedInfoObjects() = 0;

    // Upserts exactly these entities (replacing any existing row with the
    // same id) and replaces their fields wholesale — for the "added" and
    // "changed" set of an incremental sync, not a full-feed rebuild.
    [[nodiscard]] virtual Result<void, Error> UpsertEntitiesAndFields(
        const std::vector<CatalogEntity>& entities, const std::vector<CatalogField>& fields) = 0;

    // --- What a sync need not write again -------------------------------
    // The content hash (see adt/catalog_hash.hpp) stored with each of these
    // entities; an entity that is not stored, or has none, is left out. Every
    // write of an entity stores its hash.
    [[nodiscard]] virtual Result<std::map<std::string, std::string>, Error> GetContentHashes(
        const std::vector<EntityId>& ids) = 0;

    // Says that these entities were read again, and found as stored.
    [[nodiscard]] virtual Result<void, Error> RefreshExtractedAt(
        const std::vector<EntityId>& ids, const std::string& extracted_at) = 0;

    // The stored edges that have one of these ids or were read from one of
    // these owners, with owner_id: what UpsertEdges would replace.
    [[nodiscard]] virtual Result<std::vector<CatalogEdge>, Error> GetStoredEdges(
        const std::vector<std::string>& ids, const std::vector<std::string>& owners) = 0;

    // Deletes these entities, their fields and the edges that start at them or
    // were read from them — the "removed" set of an incremental sync.
    [[nodiscard]] virtual Result<void, Error> DeleteEntities(
        const std::vector<EntityId>& ids) = 0;

    // Upserts exactly these edges (replacing any existing row with the same
    // id) — the incremental-write counterpart to UpsertEntitiesAndFields for
    // edges, used by CatalogSync's per-item resumable loop so BW lineage
    // edges aren't lost when a sync writes one package/infoarea at a time
    // instead of one full-feed WriteFeed call. The stored edges of the entities
    // in `complete_owners` are deleted first: `edges` holds all they have now.
    [[nodiscard]] virtual Result<void, Error> UpsertEdges(
        const std::vector<CatalogEdge>& edges,
        const std::vector<std::string>& complete_owners = {}) = 0;

    [[nodiscard]] virtual Result<void, Error> RecordSyncRun(
        const CatalogSyncRunSummary& run) = 0;

    // --- Sync checkpoint/resume (stored alongside the catalog data) ----
    // Starts a fresh checkpoint, replacing any prior one (whether it
    // finished, was interrupted, or belonged to a different scope
    // entirely) — the caller is responsible for deciding whether to call
    // this or resume from LoadSyncCheckpoint first.
    [[nodiscard]] virtual Result<void, Error> ResetSyncCheckpoint(
        const std::string& sid, const std::vector<std::string>& packages,
        const std::vector<std::string>& infoareas, const std::string& read_options = "") = 0;

    // Marks one package/infoarea done — upsert by (kind, name), so calling
    // this twice for the same item (e.g. a retried write) doesn't duplicate.
    [[nodiscard]] virtual Result<void, Error> RecordSyncCheckpointItem(
        const std::string& kind, const std::string& name, int entities, int fields) = 0;

    [[nodiscard]] virtual Result<void, Error> MarkSyncCheckpointInterrupted(
        const std::string& reason) = 0;
    [[nodiscard]] virtual Result<void, Error> MarkSyncCheckpointCompleted() = 0;

    [[nodiscard]] virtual Result<SyncCheckpointState, Error> LoadSyncCheckpoint() = 0;

    // Ranked search, best first: the technical name, a prefix or part of it,
    // BM25 over name, description and curation, then over field texts, and, when
    // that finds next to nothing, typos. Ties go by technical name. An empty
    // (or "*") query browses all entities in technical-name order.
    [[nodiscard]] virtual Result<std::vector<CatalogSearchHit>, Error> SearchFts(
        const std::string& query, int max_results) = 0;

    // Cursor-paginated, filterable form of SearchFts — the `catalog_search`
    // MCP tool's backing call. `offset` is an opaque-to-the-client integer
    // cursor (the previous page's offset + hits.size()); `domain`/
    // `curated_only` narrow the same query rather than filtering
    // client-side after the fact. Plain SearchFts(query, max_results)
    // remains the unfiltered/unpaginated convenience form used by the CLI
    // and by SearchHybrid's fusion.
    struct SearchOptions {
        int max_results = 20;
        int offset = 0;
        std::optional<std::string> domain;        // "ABAP" | "DDIC" | "CDS" | "BW"
        std::optional<std::string> object_type;   // exact match, e.g. "TABL/DT", "IOBJ"
        std::optional<std::string> object_subtype;  // exact match, e.g. "REP" (BW query)
        bool curated_only = false;
    };
    struct SearchPage {
        std::vector<CatalogSearchHit> hits;
        bool has_more = false;
    };
    [[nodiscard]] virtual Result<SearchPage, Error> SearchFtsPage(
        const std::string& query, const SearchOptions& options) = 0;

    // Replaces the embedding vector for one entity (upsert). `model` is
    // stored alongside so a future re-embed with a different model is
    // detectable rather than silently mixed with stale vectors.
    [[nodiscard]] virtual Result<void, Error> WriteEmbedding(
        const EntityId& entity_id, const std::vector<float>& embedding,
        const std::string& model) = 0;

    // Nearest-neighbor search over entity_embeddings (cosine distance via
    // the HNSW index), highest similarity first.
    [[nodiscard]] virtual Result<std::vector<CatalogSearchHit>, Error> SearchVss(
        const std::vector<float>& query_embedding, int max_results) = 0;

    // Reciprocal-rank fusion of SearchFts(query_text) and
    // SearchVss(query_embedding) — same tie-breaking rule every call
    // (NFR-4: deterministic ranking for a fixed cache state and query).
    [[nodiscard]] virtual Result<std::vector<CatalogSearchHit>, Error> SearchHybrid(
        const std::string& query_text, const std::vector<float>& query_embedding,
        int max_results) = 0;

    [[nodiscard]] virtual Result<int, Error> SchemaVersion() = 0;
    [[nodiscard]] virtual Result<int64_t, Error> EntityCount() = 0;
};

} // namespace erpl_adt
