"""C3 DoD (L1): edges and their endpoint names equal SQL over the fixture catalog."""

SIDE_FIELDS = ("technical_name", "object_type", "display_name")


def _rows(edges, side):
    """Distinct (kind, names of one end), as the queries give them."""
    return {(e["kind"], *(e[f"{side}_{f}"] for f in SIDE_FIELDS)) for e in edges}


def _want(rows, side):
    return {(r["kind"], *(r[f"{side}_{f}"] for f in SIDE_FIELDS)) for r in rows}


def test_depends_on_of_a_key_figure(sql, mcp):
    want = sql("c3_depends_on", name="0D_FC_PRICE")
    got = mcp.tool("catalog_edges", {"id": sql.id_of("0D_FC_PRICE")})["edges"]
    assert want and _rows(got, "to") == _want(want, "to")
    assert {("exception_ref", "0CALDAY"), ("unit_of", "0CURRENCY")} <= {
        (e["kind"], e["to_technical_name"]) for e in got}
    assert {e["from_technical_name"] for e in got} == {"0D_FC_PRICE"}


def test_used_by_of_a_time_characteristic(sql, mcp):
    want = sql("c3_used_by", name="0CALDAY")
    entity = sql.id_of("0CALDAY")
    # An InfoObject is used by what points at it, so the two tools answer alike.
    where_used = mcp.tool("catalog_where_used", {"id": entity})["edges"]
    assert want and _rows(where_used, "from") == _want(want, "from")
    assert mcp.tool("catalog_edges", {"id": entity, "direction": "in"})["edges"] == [
        {k: v for k, v in e.items() if not k.startswith("user_")} for e in where_used]


def test_paging_and_kinds(sql, mcp):
    entity = sql.id_of("0D_FC_PRICE")
    all_edges = mcp.tool("catalog_edges", {"id": entity})["edges"]
    pages, cursor = [], 0
    while cursor is not None:
        page = mcp.tool("catalog_edges", {"id": entity, "max_results": 1, "cursor": cursor})
        pages += page["edges"]
        cursor = page["next_cursor"]
    assert len(all_edges) > 1 and pages == all_edges
    only = mcp.tool("catalog_edges", {"id": entity, "kinds": ["unit_of"]})["edges"]
    assert only == [e for e in all_edges if e["kind"] == "unit_of"] and only


def test_stats_carry_schema_version_and_sync_info(sql, mcp):
    stats = mcp.tool("catalog_stats", {})
    assert stats["schema_version"] == sql("c3_schema_version")[0]["schema_version"]
    newest = sql("sync_runs")[0]
    assert stats["cache_last_run"]["status"] == newest["status"]
    assert stats["cache_synced_at"] == stats["cache_last_run"]["finished_at"]


def test_stats_and_entities_name_the_system(sql, mcp):
    want = [r["system_sid"] for r in sql("c3_systems")]
    assert len(want) == 1  # the fixture is one system
    stats = mcp.tool("catalog_stats", {})
    assert stats["system_sids"] == want and stats["system_sid"] == want[0]
    entity = mcp.tool("catalog_get", {"id": sql.id_of("0D_FC_PRICE")})
    assert entity["system_sid"] == want[0]
    hits = mcp.tool("catalog_search", {"query": ""})["hits"]
    assert hits and {h["system_sid"] for h in hits} == set(want)
