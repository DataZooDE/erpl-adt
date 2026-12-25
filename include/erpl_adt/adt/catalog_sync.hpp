#pragma once

#include <erpl_adt/adt/catalog_build.hpp>
#include <erpl_adt/adt/catalog_model.hpp>
#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/storage/i_catalog_store.hpp>

#include <functional>
#include <memory>
#include <string>

namespace erpl_adt {

// The session CatalogSync reads through: `inner`, but every request after
// `stop` turns true is refused. `inner` must outlive it.
[[nodiscard]] std::unique_ptr<IAdtSession> MakeInterruptibleSession(IAdtSession& inner,
                                                                    std::function<bool()> stop);

// ---------------------------------------------------------------------------
// Progress + checkpoint/resume support for CatalogSync. Reported once per
// package/infoarea as CatalogSync processes its scope one item at a time —
// checkpoint state is stored in the same DuckDB file via
// ICatalogStore's sync-checkpoint methods (see i_catalog_store.hpp).
// ---------------------------------------------------------------------------
struct CatalogSyncProgress {
    std::string item_kind;  // "package" | "infoarea"
    std::string item_name;
    int index = 0;  // 1-based
    int total = 0;
};
using CatalogSyncProgressCallback = std::function<void(const CatalogSyncProgress&)>;

struct CatalogSyncPipelineOptions {
    // If true, resume from the checkpoint already stored in `store` (see
    // ICatalogStore::LoadSyncCheckpoint) — skips packages/infoareas it
    // already marks done, continuing where an interrupted run left off. The
    // checkpoint's recorded scope must match `options` exactly (sid +
    // packages + infoareas, order-insensitive) — a mismatch is a user error
    // (wrong --db, wrong scope) and fails fast rather than silently
    // resuming the wrong thing. So is a difference in the read options; a
    // checkpoint written before they were stored is accepted. If nothing is
    // open, a new sync starts: resuming it would make old data look fresh.
    // If false, always starts fresh, discarding any prior checkpoint (whether
    // it finished, was interrupted, or belonged to a different scope entirely).
    bool resume = false;

    // Invoked after each package/infoarea finishes (whether freshly
    // processed or skipped because a resumed run already completed it —
    // skipped items are NOT reported, only fresh work is).
    CatalogSyncProgressCallback on_progress;

    // Asked between requests: true stops the run. What is committed stays, the
    // item in progress is not written, and the run is recorded "interrupted".
    std::function<bool()> interrupted;

    // Receives remarks for the user that are no warning, e.g. that there was
    // nothing to resume.
    std::function<void(const std::string&)> on_notice;
};

// ---------------------------------------------------------------------------
// CatalogSync — syncs `options`' scope into `store`, upserting only the
// delta (added + changed) and deleting anything that's disappeared from the
// scope, recording a sync_runs row. Unlike `catalog build --db` (full
// wipe-and-replace via WriteFeed), this minimizes write churn — though the
// SAP-side read is still a full walk of the scope (ADT has no bulk "changed
// since" query), so this optimizes store writes, not the SAP round-trip.
//
// Always processes one package/infoarea at a time (instead of building the
// whole scope in memory before writing anything), upserting each item's
// slice to the store and recording checkpoint progress (in the same
// DuckDB file, via ICatalogStore's sync-checkpoint methods — no separate
// sidecar file) as it goes. A fatal error (connection/auth/CSRF) after item
// N leaves items 1..N durably committed and resumable via
// `pipeline_opts.resume = true` on a later call against the same store,
// instead of discarding all N items' work.
//
// "Not read" is not "gone":
//   - Removed is only what a package or infoarea does not contain any more, when
//     this run listed that package or infoarea completely. Sub-packages count as
//     packages of their own; BW objects belong to the infoarea that was synced,
//     never to an ABAP package. A query must in addition be unknown to SAP.
//   - Replaced is only what was read. Fields and attributes that were not looked
//     up keep their stored value, and an object that is only mentioned by another
//     one never touches a stored entity (see CatalogDetail).
//   - What the user left out (--max-depth, type filter, no --resolve-ddic-types)
//     is protected like that and no failure. If something that was asked for could
//     not be read, the run ends with status "partial" and names the scopes; they
//     are not checkpointed as done, so a run with `resume` reads them again.
//   - A resumed run removes nothing: it did not see its completed scopes.
// ---------------------------------------------------------------------------
[[nodiscard]] Result<CatalogSyncRunSummary, Error> CatalogSync(
    IAdtSession& session, ICatalogStore& store, const CatalogBuildOptions& options,
    const std::string& scope_label,
    const CatalogSyncPipelineOptions& pipeline_opts = {});

} // namespace erpl_adt
