"""X: the query block of the BW section, and the DTP, DataSource and process chain blocks."""

from dod_case import Case


def _case(case_name: str, entity: str, *queries: str) -> Case:
    return Case(case_name,
                calls=[("catalog_get", {"id": f"$id:{entity}"}),
                       ("catalog_edges", {"id": f"$id:{entity}", "max_results": 500}),
                       ("catalog_edges", {"id": f"$id:{entity}", "direction": "in",
                                         "max_results": 500})],
                queries=[(q, q, {"name": entity}) for q in queries],
                ids={"id": entity})


QUERY = ("x_query_provider", "x_query_axes", "x_query_filters", "x_query_keyfigures",
         "x_query_variables", "x_query_conditions")

CASES = [
    _case("x_query_overview", "ZQ_SALES_OVERVIEW", *QUERY),
    _case("x_query_customer", "ZQ_SALES_BY_CUSTOMER", *QUERY),
    _case("x_query_stock", "ZQ_STOCK_BY_PERIOD", *QUERY),
    _case("x_dtp", "ZDTP_ERP_SALES", "x_dtp"),
    _case("x_rsds", "ZRSDS_ERP", "x_rsds_settings", "x_rsds_fields"),
    _case("x_chain", "ZSALES_DAILY", "x_chain_settings", "x_chain_steps"),
]
