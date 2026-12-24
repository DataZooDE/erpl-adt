"""L1 DoD of workstream B: queries and the data flow from DataSource to query."""

import pytest


def _walk(sql, mcp, name, direction):
    """technical_name -> nearest depth of catalog_lineage from `name`."""
    end = "to_id" if direction == "down" else "from_id"
    result = mcp.tool("catalog_lineage", {"id": sql.id_of(name), "direction": direction})
    depths: dict[str, int] = {}
    for edge in result["chain"]:
        other = sql.name_of(edge[end])
        depths[other] = min(edge["depth"], depths.get(other, edge["depth"]))
    return depths


def _by_sql(sql, query, name):
    return {r["technical_name"]: r["depth"]
            for r in sql(query, id=sql.id_of(name), max_depth=5)}


def test_query_count_per_provider(sql, mcp):
    want = {r["provider"]: r["queries"] for r in sql("b_queries_per_provider")}
    assert want.keys() >= {"ZSDC01", "ZT133E1"}
    for provider, count in want.items():
        edges = mcp.tool("catalog_edges", {"id": sql.id_of(provider), "direction": "out"})["edges"]
        queries = {e["to_id"] for e in edges if e["to_object_type"] == "ELEM"}
        assert len(queries) == count, provider


@pytest.mark.parametrize("source,target", [("ZRSDS_ERP", "ZTRFN_COMPLEX"),
                                           ("ZTRFN_COMPLEX", "ZSDR01")])
def test_transformation_is_a_data_flow(sql, mcp, source, target):
    want = [r for r in sql("b_data_flow") if (r["from"], r["to"]) == (source, target)]
    assert [r["kind"] for r in want] == ["lineage"]
    edges = mcp.tool("catalog_edges", {"id": sql.id_of(source), "direction": "out",
                                       "kinds": ["lineage"]})["edges"]
    got = [e for e in edges if e["to_technical_name"] == target]
    assert [e["resolution"] for e in got] == ["resolved"]


def test_upstream_of_the_composite_provider(sql, mcp):
    want = _by_sql(sql, "upstream", "ZSDC01")
    assert want["ZRSDS_ERP"] > 1
    assert _walk(sql, mcp, "ZSDC01", "up") == want


def test_downstream_of_the_datasource(sql, mcp):
    want = _by_sql(sql, "downstream", "ZRSDS_ERP")
    queries = {r["technical_name"] for r in sql("b_queries_on", provider="ZSDC01")}
    assert queries and queries <= want.keys()
    assert _walk(sql, mcp, "ZRSDS_ERP", "down") == want
