"""The lineage graph shows what SQL says.

L1: the node set of catalog_lineage_diagram (skipped by a binary that does not have the tool yet).
L2 is test/components/lineage in the kit. L3 (`make ui-dod-browser`): the web UI and the lineage
MCP app in chromium. Where the binary lacks the tool, diagram_sample stands in for it.
UI_DOD_SHOTS=<dir> writes screenshots, light and dark.
"""

import contextlib
import os
from pathlib import Path

import pytest

import browser
import devserve
import diagram_sample
import m34_apps
import mcp_apps

SHOTS = os.environ.get("UI_DOD_SHOTS")
NODES = ("rect[data-node]", "data-node")


@pytest.fixture(scope="module")
def has_tool(mcp):
    return any(t["name"] == diagram_sample.TOOL for t in mcp.rpc("tools/list")["tools"])


def _walk(sql, name, direction, depth=5):
    return sql("x_graph_walk", id=sql.id_of(name), direction=direction, max_depth=depth)


def _ids(rows):
    return sorted(r["id"] for r in rows)


@pytest.mark.parametrize("name,direction", [("ZSDR01", "down"), ("ZSDC01", "up"),
                                            ("ZSDR01", "both")])
def test_the_payload_nodes_equal_the_sql_walk(sql, mcp, has_tool, name, direction):
    if not has_tool:
        pytest.skip(f"this binary has no {diagram_sample.TOOL}")
    got = mcp.tool(diagram_sample.TOOL,
                   {"id": sql.id_of(name), "direction": direction, "max_depth": 5})
    assert got["renderer"] == "anofox", got.get("reason")
    assert _ids(got["nodes"]) == _ids(_walk(sql, name, direction))


@pytest.mark.parametrize("name", ["ZSDR01", "ZSDC01", "ZRSDS_ERP"])
def test_the_walk_agrees_with_the_table_queries(sql, name):
    for direction, query in (("down", "downstream"), ("up", "upstream")):
        want = {r["technical_name"] for r in sql(query, id=sql.id_of(name), max_depth=5)}
        got = {r["technical_name"] for r in _walk(sql, name, direction) if r["depth"] > 0}
        assert got == want


@pytest.fixture(scope="module")
def built(tmp_path_factory):
    return mcp_apps.build(tmp_path_factory.mktemp("kit"))


@pytest.fixture(scope="module")
def web(sql, mcp, has_tool, built):
    """The web UI in front of the server (or its stand-in)."""
    backend = contextlib.nullcontext(mcp.base_url) if has_tool \
        else diagram_sample.standing_in(mcp.base_url, sql)
    with backend as base, devserve.serving(base, web_dir=built / "dist" / "web",
                                           apps_dir=built / "dist" / "mcp-apps") as url:
        yield url


def _shot(url, name, **options):
    if SHOTS:
        for scheme in ("light", "dark"):
            browser.screenshot(url, Path(SHOTS) / f"{name}-{scheme}.png", color_scheme=scheme,
                               **options)


@browser.browser_test
@pytest.mark.parametrize("name,lens,direction", [("ZSDR01", "downstream", "down"),
                                                 ("ZSDC01", "lineage", "both"),
                                                 ("ZSDR01", "lineage", "both")])
def test_the_rendered_nodes_equal_the_sql_walk(sql, web, name, lens, direction):
    url = f"{web}/entity/{sql.id_of(name)}/relate?lens={lens}"
    _shot(url, f"web-{lens}-{name}")
    page = browser.read(url, attribute=NODES)
    assert sorted(page["attributes"]) == _ids(_walk(sql, name, direction))


@browser.browser_test
def test_the_dark_scheme_gets_the_dark_picture(sql, web):
    url = f"{web}/entity/{sql.id_of('ZSDR01')}/relate?lens=lineage"
    fill = ("rect[data-lane]", "fill")
    light = browser.read(url, attribute=fill)["attributes"]
    switched = browser.read(url, attribute=fill,
                            actions=[{"colorScheme": "dark"}])["attributes"]
    assert light and switched and set(light).isdisjoint(switched)


@browser.browser_test
@pytest.mark.parametrize("by_keyboard", [False, True])
def test_a_node_opens_its_entity(sql, web, by_keyboard):
    target = sql.id_of("ZSDC01")
    node = f'rect[data-node="{target}"]'
    actions = [{"focus": node}, {"press": "Enter"}] if by_keyboard else [{"tap": node}]
    page = browser.read(f"{web}/entity/{sql.id_of('ZSDR01')}/relate?lens=downstream",
                        actions=actions)
    assert page["url"].endswith(f"/entity/{target}"), page["url"]
    assert "Sales: orders and billing" in page["texts"]


@browser.browser_test
def test_the_table_is_one_click_away(sql, web):
    page = browser.read(f"{web}/entity/{sql.id_of('ZSDR01')}/relate?lens=downstream",
                        actions=[{"click": "Table"}, {"wait": "ZQ_SALES_OVERVIEW"}],
                        attribute=NODES)
    assert page["url"].endswith("lens=downstream&view=table")
    assert page["attributes"] == []
    for row in sql("downstream", id=sql.id_of("ZSDR01"), max_depth=5):
        assert row["technical_name"] in page["texts"]


@browser.browser_test
def test_the_rail_leads_to_the_graph(sql, web):
    start = sql.id_of("ZSDR01")
    url = f"{web}/entity/{start}"
    _shot(url, "web-entity-rail-ZSDR01", viewport=(1440, 1100))
    page = browser.read(url, attribute=NODES)
    assert sorted(page["attributes"]) == _ids(_walk(sql, "ZSDR01", "both", 2))
    after = browser.read(url, actions=[{"tap": "a[aria-label='Open the lineage graph']"}])
    assert after["url"].endswith(f"/entity/{start}/relate?lens=lineage&view=graph")


@browser.browser_test
def test_without_a_picture_the_table_stands_in(sql, mcp, built):
    start = sql.id_of("ZSDR01")
    with diagram_sample.standing_in(mcp.base_url, sql, renderer="none") as base, \
            devserve.serving(base, web_dir=built / "dist" / "web") as web:
        url = f"{web}/entity/{start}/relate?lens=downstream"
        _shot(url, "web-fallback-ZSDR01")
        page = browser.read(url, attribute=NODES)
    assert "No graph: extension not available" in page["texts"]
    assert page["attributes"] == []
    for row in sql("downstream", id=start, max_depth=5):
        assert row["technical_name"] in page["texts"]


@browser.browser_test
def test_the_app_draws_the_graph(sql, web):
    start = sql.id_of("ZSDC01")
    url = m34_apps.host_url(web, "lineage", diagram_sample.TOOL,
                            {"id": start, "direction": "up", "max_depth": 5})
    if SHOTS:
        for theme in ("light", "dark"):
            browser.screenshot(f"{url}&theme={theme}",
                               Path(SHOTS) / f"app-lineage-ZSDC01-{theme}.png",
                               viewport=(900, 560), color_scheme=theme)
    page = browser.read(url, attribute=NODES, viewport=(900, 560))
    assert sorted(page["attributes"]) == _ids(_walk(sql, "ZSDC01", "up"))
