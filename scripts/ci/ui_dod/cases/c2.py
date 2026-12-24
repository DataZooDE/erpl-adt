"""C2, UC10: what an ADSO feeds into, on the BW fixture (R1)."""

import hashlib

from cases import Case


def _adso(name: str) -> str:
    return hashlib.sha256(f"A4H|BW|ADSO|{name}".encode()).hexdigest()


CASES = [
    Case(
        f"c2_downstream_{name.lower()}",
        calls=[("catalog_lineage", {"id": _adso(name)})],
        queries=[("downstream", {"id": _adso(name), "max_depth": 5})],
    )
    for name in ("ZSDR01", "ZSDR02")
]
