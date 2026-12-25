"""V8, UC8: what the Feed export view loads and what SQL says it offers."""

from dod_case import Case

CASES = [
    Case("v8_export",
         calls=[("catalog_search", {"query": "", "max_results": 500})],
         queries=[("scopes", "v8_scopes", {}), ("systems", "v8_systems", {})]),
]
