"""M1, the search MCP app: the tree, a search, and the entity a hit opens in the app."""

from dod_case import Case

# The page sizes the explorer and the rail ask for, and the rail's lineage depth.
SEARCH_PAGE, TYPE_PAGE, RAIL_PAGE, DEPTH = 50, 100, 500, 3
HIT = "$id:0D_FC_PRICE"

CASES = [
    Case("m1_search",
         calls=[("catalog_object_types", {}),
                ("catalog_object_subtypes", {}),
                ("catalog_search", {"query": "price", "max_results": SEARCH_PAGE}),
                ("catalog_search", {"query": "", "domain": "BW", "object_type": "HCPR",
                                    "max_results": TYPE_PAGE}),
                ("catalog_get", {"id": HIT}),
                ("catalog_edges", {"id": HIT, "max_results": RAIL_PAGE}),
                ("catalog_edges", {"id": HIT, "direction": "in", "max_results": RAIL_PAGE}),
                ("catalog_lineage", {"id": HIT, "max_depth": DEPTH}),
                ("catalog_driver_tree", {"id": HIT})],
         queries=[("types", "v2_type_tree", {}),
                  ("rows_HCPR", "v2_rows_by_type", {"domain": "BW", "type": "HCPR"}),
                  ("hits", "m1_search_text", {"text": "price"}),
                  ("top", "v2_search_top", {"name": "0D_FC_PRICE"})]),
]
