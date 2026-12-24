"""M1, the search MCP app: L1 (payloads) and L3 (the app in the scripted host) against SQL.

L2 is packages/erpl-adt-ui/test/mcp-apps/search.test.ts.
"""

import os
from pathlib import Path

import pytest

import browser
import mcp_apps

UC1 = "0D_FC_PRICE"
URI = "ui://erpl-adt/search"


def test_the_search_tools_open_this_app(mcp):
    tools = {t["name"]: t for t in mcp.rpc("tools/list")["tools"]}
    for name in ("catalog_search", "catalog_object_types", "catalog_object_subtypes"):
        assert tools[name]["_meta"]["ui"]["resourceUri"] == URI, name


def test_the_payloads_equal_sql(sql, mcp):
    types = mcp.tool("catalog_object_types", {})["types"]
    assert sorted((t["domain"], t["object_type"], t["count"]) for t in types) == [
        (r["domain"], r["object_type"], r["n"]) for r in sql("v2_type_tree")]
    hcpr = mcp.tool("catalog_search", {"query": "", "domain": "BW", "object_type": "HCPR",
                                       "max_results": 100})["hits"]
    assert [(h["technical_name"], h["display_name"]) for h in hcpr] == [
        (r["technical_name"], r["display_name"])
        for r in sql("v2_rows_by_type", domain="BW", type="HCPR")]
    found = mcp.tool("catalog_search", {"query": "price", "max_results": 50})["hits"]
    assert sorted(h["technical_name"] for h in found) == [
        r["technical_name"] for r in sql("m1_search_text", text="price")]
    top = mcp.tool("catalog_search", {"query": UC1})["hits"][0]
    assert top["id"] == sql("v2_search_top", name=UC1)[0]["id"]


@pytest.fixture(scope="module")
def host(mcp, tmp_path_factory):
    with mcp_apps.hosting(mcp, mcp_apps.build(tmp_path_factory.mktemp("apps"))) as url:
        yield url


def follows(lines, first, second):
    return any(a == first and b == second for a, b in zip(lines, lines[1:]))


def described(lines, name, description):
    """A search hit: its name, its type badge (and curation marker), its description."""
    return any(line == name and description in lines[i + 1:i + 4] for i, line in enumerate(lines))


@browser.browser_test
def test_a_search_lists_what_sql_finds(sql, host):
    want = sql("m1_search_text", text="price")
    url = host("search", "catalog_search", {"query": "price"})
    lines = browser.text(url, actions=[{"wait": want[0]["display_name"]}])
    for row in want:
        assert described(lines, row["technical_name"], row["display_name"]), lines
    assert "NAVIGATE" not in [line.upper() for line in lines]


@browser.browser_test
def test_a_hit_opens_in_the_app_and_back_returns(sql, host):
    hit = sql("v2_search_top", name=UC1)[0]
    url = host("search", "catalog_search", {"query": "price"})
    opened = browser.text(url, actions=[{"click": hit["technical_name"]},
                                        {"wait": f"BW · IOBJ · {UC1}"}, {"wait": "AV0"}])
    assert hit["display_name"] in opened and "← Back" in opened, opened
    for row in sql("v5_depends_on", name=UC1):
        assert row["technical_name"] in mcp_apps.unbadged(
            mcp_apps.section(opened, "DEPENDS ON", "USED BY")), opened

    back = browser.text(url, actions=[{"click": hit["technical_name"]}, {"click": "← Back"}])
    assert described(back, hit["technical_name"], hit["display_name"]), back
    assert "← Back" not in back


@browser.browser_test
def test_the_tree_and_its_rows_equal_sql(sql, host):
    url = host("search", "catalog_object_types", {})
    row = sql("v2_rows_by_type", domain="BW", type="HCPR")[0]
    types = browser.text(url, actions=[{"wait": "HCPR"}])
    for t in sql("v2_type_tree"):
        assert follows(types, t["object_type"], str(t["n"])), types
    assert row["technical_name"] not in types, "a type list, not an entity search"

    lines = browser.text(url, actions=[{"click": "HCPR"}, {"wait": row["technical_name"]}])
    assert follows(lines, row["technical_name"], row["display_name"]), lines


@browser.browser_test
def test_screenshots(sql, host, tmp_path_factory):
    out = Path(os.environ.get("UI_DOD_SHOTS") or tmp_path_factory.mktemp("shots"))
    row = sql("v2_rows_by_type", domain="BW", type="HCPR")[0]
    browser.screenshot(host("search", "catalog_object_types", {}), out / "app-search-hcpr.png",
                       actions=[{"click": "HCPR"}, {"wait": row["technical_name"]}])
    browser.screenshot(host("search", "catalog_search", {"query": "price"}),
                       out / "app-search-price.png", viewport=(640, 700))
