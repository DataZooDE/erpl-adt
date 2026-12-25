"""V6, UC6: what the Sync status view loads and what SQL says it shows."""

from dod_case import Case

CASES = [
    Case("v6_sync",
         calls=[("catalog_sync_status", {"max_results": 10}), ("catalog_stats", {})],
         queries=[("stats", {}), ("run_labels", {}), ("v6_runs", {})]),
]
