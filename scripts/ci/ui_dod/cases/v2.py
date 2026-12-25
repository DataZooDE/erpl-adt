"""V2, UC1/UC3: the Discover explorer's tree, type rows and search."""

from dod_case import Case

TYPES = ("ADSO", "HCPR", "IOBJ", "TRFN")
SUBTYPES = ("CHA", "KYF", "TIM", "UNI")


def rows(**filters):
    return ("catalog_search", {"query": "", "domain": "BW", **filters, "max_results": 100})


CASES = [
    Case("v2_discover",
         calls=[("catalog_object_types", {}),
                ("catalog_object_subtypes", {}),
                *[rows(object_type=t) for t in TYPES],
                *[rows(object_type="IOBJ", subtype=s) for s in SUBTYPES],
                ("catalog_search", {"query": "0D_FC_PRICE", "max_results": 50}),
                ("catalog_search", {"query": "0D_FC_PRICE", "domain": "BW", "max_results": 50}),
                # A prefix, for the walk through several results.
                ("catalog_search", {"query": "0D_FC", "max_results": 50})],
         queries=[("types", "v2_type_tree", {}),
                  ("subtypes", "v2_subtype_tree", {}),
                  *[(f"rows_{t}", "v2_rows_by_type", {"domain": "BW", "type": t}) for t in TYPES],
                  ("top", "v2_search_top", {"name": "0D_FC_PRICE"})]),
]
