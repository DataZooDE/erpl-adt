"""FL: field lineage. What an arrow of the lineage picture carries, and one field's way."""

from dod_case import Case


def edge(name, source, target):
    ends = {"from_id": f"$id:{source}", "to_id": f"$id:{target}"}
    return Case(name, calls=[("catalog_lineage_edge", ends)],
                queries=[("rows", "fl_arrow_fields", ends)],
                ids={"from_id": source, "to_id": target})


def field(name, entity, field_name):
    return Case(name,
                calls=[("catalog_get", {"id": f"$id:{entity}"}),
                       ("catalog_field_lineage_diagram",
                        {"id": f"$id:{entity}", "field": field_name, "variant": "light"})],
                queries=[("steps", "fl_field_walk",
                          {"id": f"$id:{entity}", "field": field_name, "direction": "both",
                           "max_depth": 10})],
                ids={"id": entity})


CASES = [
    edge("fl_edge_ztrfn_zsdr01", "ZTRFN_COMPLEX", "ZSDR01"),
    edge("fl_edge_zrsds_ztrfn", "ZRSDS_ERP", "ZTRFN_COMPLEX"),
    edge("fl_edge_zdtp_zsdr01", "ZDTP_ERP_SALES", "ZSDR01"),
    field("fl_field_zsdr01_material", "ZSDR01", "MATERIAL"),
    field("fl_field_zq_overview_0calmonth", "ZQ_SALES_OVERVIEW", "0CALMONTH"),
]
