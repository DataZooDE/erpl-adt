"""V5: the entity rail (provenance, depends on, used by, downstream, drivers)."""

from dod_case import Case

# The page size and the lineage depth the rail asks for.
PAGE = 500
DEPTH = 3


def _case(entity: str) -> Case:
    name = {"name": entity}
    ident = f"$id:{entity}"
    return Case(f"v5_{entity.lower()}",
                calls=[("catalog_get", {"id": ident}),
                       ("catalog_edges", {"id": ident, "max_results": PAGE}),
                       ("catalog_edges", {"id": ident, "direction": "in", "max_results": PAGE}),
                       ("catalog_lineage", {"id": ident, "max_depth": DEPTH}),
                       ("catalog_driver_tree", {"id": ident})],
                queries=[("provenance", "v5_provenance", name),
                         ("depends_on", "v5_depends_on", name),
                         ("used_by", "v5_used_by", name),
                         ("downstream", "downstream", {"id": ident, "max_depth": DEPTH}),
                         ("drivers", "v5_drivers", name)],
                ids={"id": entity})


ENTITIES = ["0CALDAY", "0CURRENCY", "0D_FC_PRICE", "ZSDR01", "ZSDC01"]
CASES = [_case(entity) for entity in ENTITIES]
