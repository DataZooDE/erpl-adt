"""Workstream B: the data flow from a DataSource to queries, both ways."""

from dod_case import Case

CASES = [
    Case("b_upstream_zsdc01",
         calls=[("catalog_lineage", {"id": "$id:ZSDC01", "direction": "up"})],
         queries=[("upstream", {"id": "$id:ZSDC01", "max_depth": 5})],
         ids={"id": "ZSDC01"}),
    Case("b_downstream_zrsds_erp",
         calls=[("catalog_lineage", {"id": "$id:ZRSDS_ERP"})],
         queries=[("downstream", {"id": "$id:ZRSDS_ERP", "max_depth": 5})],
         ids={"id": "ZRSDS_ERP"}),
]
