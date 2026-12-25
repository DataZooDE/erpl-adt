"""C2, UC10: what an ADSO feeds into, on the BW fixture (R1)."""

from dod_case import Case

CASES = [
    Case(f"c2_downstream_{name.lower()}",
         calls=[("catalog_lineage", {"id": f"$id:{name}"})],
         queries=[("downstream", {"id": f"$id:{name}", "max_depth": 5})],
         ids={"id": name})
    for name in ("ZSDR01", "ZSDR02")
]
