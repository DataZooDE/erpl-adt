"""M3: what the lineage MCP app loads and what SQL says it shows."""

from dod_case import Case

CASES = [
    Case("m3_used_by",
         calls=[("catalog_get", {"id": "$id:0CURRENCY"}),
                # The "Used by" lens reads both directions.
                ("catalog_edges", {"id": "$id:0CURRENCY"}),
                ("catalog_edges", {"id": "$id:0CURRENCY", "direction": "in"}),
                ("catalog_where_used", {"id": "$id:0CURRENCY"})],
         queries=[("rows", "c3_used_by", {"name": "0CURRENCY"})],
         ids={"id": "0CURRENCY"}),
    Case("m3_downstream",
         calls=[("catalog_get", {"id": "$id:ZSDR01"}),
                ("catalog_lineage", {"id": "$id:ZSDR01"})],
         queries=[("rows", "downstream", {"id": "$id:ZSDR01", "max_depth": 5})],
         ids={"id": "ZSDR01"}),
]
