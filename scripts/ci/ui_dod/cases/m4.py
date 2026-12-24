"""M4: what the sync MCP app loads and what SQL says it shows."""

from dod_case import Case

CASES = [
    Case("m4_sync",
         calls=[("catalog_sync_status", {"max_results": 10}), ("catalog_stats", {})],
         queries=[("stats", {}), ("run_labels", {}), ("v6_runs", {})]),
]
