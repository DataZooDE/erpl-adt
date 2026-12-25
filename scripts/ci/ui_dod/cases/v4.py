"""V4: the BW section of the entity page, per InfoProvider kind."""

from dod_case import Case


def _case(case_name: str, entity: str, *queries: str) -> Case:
    return Case(case_name,
                calls=[("catalog_get", {"id": f"$id:{entity}"})],
                queries=[(q, f"v4_{q}", {"name": entity}) for q in queries],
                ids={"id": entity})


CASES = [
    _case("v4_iobj_price", "0D_FC_PRICE", "iobj"),
    _case("v4_iobj_stock", "0D_FC_N_STK", "iobj"),
    _case("v4_iobj_cust", "0D_FC_CUST", "iobj", "attributes"),
    _case("v4_hcpr", "ZSDC01", "hcpr_nodes", "hcpr_inputs", "hcpr_mapping_counts", "hcpr_mappings"),
    _case("v4_adso", "ZT133E1", "adso"),
    _case("v4_trfn", "ZTRFN_COMPLEX", "trfn_settings", "trfn_rules", "trfn_routines", "unknown"),
]
