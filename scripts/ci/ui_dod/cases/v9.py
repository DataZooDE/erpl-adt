"""V9, UC7: what the Curate form loads and what SQL says it shows.

The write itself is not recorded: all cases share one server copy. The DoD test
writes on a copy of its own.
"""

from dod_case import Case

CASES = [
    Case("v9_curate",
         calls=[("catalog_get", {"id": "$id:0D_FC_PRICE"})],
         queries=[("head", "v9_head", {"name": "0D_FC_PRICE"}),
                  ("row", "v9_curated", {"name": "0D_FC_PRICE"})],
         ids={"id": "0D_FC_PRICE"}),
]
