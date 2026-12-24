from dod_case import Case

CASES = [
    Case("stats",
         calls=[("catalog_stats", {}), ("catalog_sync_status", {"max_results": 10})],
         queries=[("stats", {}), ("sync_runs", {})]),
    Case("sync",
         calls=[("catalog_sync_status", {"max_results": 10}), ("catalog_stats", {})],
         queries=[("stats", {}), ("sync_runs", {}), ("run_labels", {})]),
]
