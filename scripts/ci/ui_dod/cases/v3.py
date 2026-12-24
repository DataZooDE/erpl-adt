"""V3: the entity page (UC1, UC3, UC4, UC5): header, pill and fields."""

from dod_case import Case

# technical name -> case name suffix
ENTITIES = ["0D_FC_PRICE", "0D_FC_N_STK", "ZSDC01", "ZT133E1", "ZTRFN_COMPLEX"]

CASES = [
    Case(f"v3_{name.lower()}",
         calls=[("catalog_get", {"id": f"$id:{name}"})],
         queries=[("header", "v3_header", {"name": name}),
                  ("fields", "v3_fields", {"name": name})],
         ids={"id": name})
    for name in ENTITIES
]
