"""M2, the entity MCP app: page, BW section and rail of one entity, and USED BY loading another."""

from dod_case import Case

# The page size and the lineage depth the rail asks for.
PAGE, DEPTH = 500, 3

# technical name -> the further queries of its BW section
ENTITIES = {
    "0D_FC_PRICE": ["v4_iobj"],
    "0D_FC_N_STK": ["v4_iobj"],
    "0CALDAY": [],
    "ZSDC01": ["v4_hcpr_mapping_counts"],
    "ZTRFN_COMPLEX": ["v4_unknown"],
}


def _case(entity: str, extra: list) -> Case:
    name = {"name": entity}
    ident = f"$id:{entity}"
    return Case(f"m2_{entity.lower()}",
                calls=[("catalog_get", {"id": ident}),
                       ("catalog_edges", {"id": ident, "max_results": PAGE}),
                       ("catalog_edges", {"id": ident, "direction": "in", "max_results": PAGE}),
                       ("catalog_lineage", {"id": ident, "max_depth": DEPTH}),
                       ("catalog_driver_tree", {"id": ident})],
                queries=[("header", "v3_header", name),
                         ("used_by", "c3_used_by", name),
                         ("depends_on", "c3_depends_on", name),
                         # What the rail shows: the edges read in the direction of dependency.
                         ("rail_used_by", "v5_used_by", name),
                         ("rail_depends_on", "v5_depends_on", name),
                         *[(q.split("_", 1)[1], q, name) for q in extra]],
                ids={"id": entity})


CASES = [_case(entity, extra) for entity, extra in ENTITIES.items()]
