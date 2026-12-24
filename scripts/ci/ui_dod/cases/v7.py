"""V7: what each lens of the Relationships view loads and what SQL says it shows."""

from dod_case import Case


def lens(name, entity, tool, query, params=None, **arguments):
    return Case(name,
                calls=[("catalog_get", {"id": f"$id:{entity}"}),
                       (tool, {"id": f"$id:{entity}", **arguments})],
                queries=[("header", "v7_header", {"name": entity}),
                         ("counts", "v7_counts", {"id": f"$id:{entity}"}),
                         ("rows", query, params or {"name": entity})],
                ids={"id": entity})


CASES = [
    lens("v7_used_by", "0CALDAY", "catalog_where_used", "c3_used_by"),
    lens("v7_depends_on", "0D_FC_PRICE", "catalog_edges", "c3_depends_on"),
    lens("v7_downstream", "ZSDR01", "catalog_lineage", "downstream",
         {"id": "$id:ZSDR01", "max_depth": 5}),
    lens("v7_drivers", "0D_FC_PRICE", "catalog_driver_tree", "v7_formulas"),
]
