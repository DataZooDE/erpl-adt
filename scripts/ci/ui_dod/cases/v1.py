"""V1: what the sidebar shows."""

from dod_case import Case

CASES = [
    Case("v1_sidebar",
         calls=[("catalog_stats", {}), ("catalog_object_types", {})],
         queries=[("v1_domain_counts", {}), ("v1_footer", {})]),
]
