"""C1 DoD (L1): every linked view is listed and readable over the real server."""

from pathlib import Path

MIME = "text/html;profile=mcp-app"
DIST = Path(__file__).resolve().parents[3] / "packages" / "erpl-adt-ui" / "dist" / "mcp-apps"

TOOL_VIEWS = {
    "catalog_search": "ui://erpl-adt/search",
    "catalog_object_types": "ui://erpl-adt/search",
    "catalog_object_subtypes": "ui://erpl-adt/search",
    "catalog_get": "ui://erpl-adt/entity",
    "catalog_where_used": "ui://erpl-adt/lineage",
    "catalog_edges": "ui://erpl-adt/lineage",
    "catalog_lineage": "ui://erpl-adt/lineage",
    "catalog_lineage_diagram": "ui://erpl-adt/lineage",
    "catalog_driver_tree": "ui://erpl-adt/lineage",
    "catalog_sync_status": "ui://erpl-adt/sync",
    "catalog_stats": "ui://erpl-adt/sync",
}


def test_tools_link_to_listed_views(mcp):
    tools = mcp.rpc("tools/list", {})["tools"]
    linked = {t["name"]: t["_meta"]["ui"]["resourceUri"] for t in tools if "_meta" in t}
    assert linked == TOOL_VIEWS

    listed = mcp.rpc("resources/list", {})["resources"]
    assert sorted(r["uri"] for r in listed) == sorted(set(TOOL_VIEWS.values()))
    assert {r["mimeType"] for r in listed} == {MIME}


def test_views_are_the_committed_files(mcp):
    """The binary serves exactly what is committed under dist/mcp-apps."""
    for uri in sorted(set(TOOL_VIEWS.values())):
        (content,) = mcp.rpc("resources/read", {"uri": uri})["contents"]
        committed = (DIST / f"{uri.rsplit('/', 1)[1]}.html").read_bytes()
        assert content["mimeType"] == MIME
        assert content["text"].encode("utf-8") == committed


def test_server_under_test_is_the_fixture(sql, mcp):
    (want,) = sql("c1_exception_aggregation", name="0D_FC_PRICE")
    entity = mcp.tool("catalog_get", {"id": sql.id_of("0D_FC_PRICE")})
    assert entity["bw"]["infoobject"]["exception_aggregation"] == want["exception_aggregation"]
