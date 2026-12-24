"""Workstream C: the lineage diagram. The payloads carry a real anofox SVG, so
recording them needs the anofox_visualization extension (network on first use).
"""

from dod_case import Case

DEPTH = 8


def diagram(name, entity, direction, sides, **arguments):
    arguments = {"id": f"$id:{entity}", "direction": direction, "max_depth": DEPTH, **arguments}
    queries = []
    for side in sides:
        params = {"id": f"$id:{entity}", "max_depth": DEPTH, "up": side == "up"}
        queries.append((f"nodes_{side}", "c4_nodes", params))
        queries.append((f"edges_{side}", "c4_edges", params))
    return Case(name, calls=[("catalog_lineage_diagram", arguments)], queries=queries,
                ids={"id": entity})


CASES = [
    diagram("c4_diagram_zsdc01_both", "ZSDC01", "both", ["down", "up"]),
    diagram("c4_diagram_zsdc01_dark", "ZSDC01", "both", ["down", "up"], variant="dark"),
    diagram("c4_diagram_zrsds_erp_down", "ZRSDS_ERP", "down", ["down"]),
    diagram("c4_diagram_zsdc01_up", "ZSDC01", "up", ["up"]),
    diagram("c4_diagram_zq_sales_overview_up", "ZQ_SALES_OVERVIEW", "up", ["up"]),
]
