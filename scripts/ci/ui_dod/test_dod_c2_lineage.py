"""L1 DoD of C2: catalog_lineage on BW data equals the SQL walk over edges."""

import pytest


@pytest.mark.parametrize("name", ["ZSDR01", "ZSDR02"])
def test_downstream_of_an_adso(sql, mcp, name):
    start = sql.id_of(name)
    want = [(r["technical_name"], r["depth"])
            for r in sql("downstream", id=start, max_depth=5)]
    chain = mcp.tool("catalog_lineage", {"id": start})["chain"]

    names = {r["id"]: r["technical_name"]
             for r in sql("entity_names")}
    depths: dict[str, int] = {}
    for edge in chain:
        target = names[edge["to_id"]]
        depths[target] = min(edge["depth"], depths.get(target, edge["depth"]))

    assert want, "the fixture has a CompositeProvider on this ADSO"
    assert sorted(depths.items(), key=lambda item: (item[1], item[0])) == want
