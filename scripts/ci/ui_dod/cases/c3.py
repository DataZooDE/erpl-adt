from dod_case import Case

CASES = [
    Case("c3_depends_on",
         calls=[("catalog_edges", {"id": "$id:0D_FC_PRICE", "direction": "out"})],
         queries=[("depends_on", "c3_depends_on", {"name": "0D_FC_PRICE"})],
         ids={"id": "0D_FC_PRICE"}),
    Case("c3_used_by",
         calls=[("catalog_where_used", {"id": "$id:0CALDAY"}),
                ("catalog_edges", {"id": "$id:0CALDAY", "direction": "in"})],
         queries=[("used_by", "c3_used_by", {"name": "0CALDAY"})],
         ids={"id": "0CALDAY"}),
    Case("c3_system",
         calls=[("catalog_stats", {}), ("catalog_get", {"id": "$id:0D_FC_PRICE"})],
         queries=[("systems", "c3_systems", {}), ("schema_version", "c3_schema_version", {})],
         ids={"id": "0D_FC_PRICE"}),
]
