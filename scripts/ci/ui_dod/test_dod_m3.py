"""M3: the lineage MCP app says what SQL says.

L1: the payloads of its tools. L3 (`make ui-dod-browser`): the built app in the scripted MCP Apps
host, against the real /mcp.
"""

import os
from pathlib import Path

import pytest

import browser
import devserve
import m34_apps

SHOTS = os.environ.get("UI_DOD_SHOTS")
KINDS = {"uses_iobj": "uses", "unit_of": "Unit"}


@pytest.fixture(scope="module")
def apps(tmp_path_factory):
    return m34_apps.build(tmp_path_factory.mktemp("apps"))


def test_the_app_is_one_small_file(apps):
    m34_apps.check_single_file(apps / "lineage.html")


def test_used_by_payload_equals_sql(sql, mcp):
    want = sql("c3_used_by", name="0CURRENCY")
    edges = mcp.tool("catalog_where_used", {"id": sql.id_of("0CURRENCY")})["edges"]
    assert sorted({(e["from_technical_name"], e["kind"]) for e in edges}) == \
        sorted((r["from_technical_name"], r["kind"]) for r in want)
    assert len(want) == 2


def test_downstream_payload_equals_sql(sql, mcp):
    start = sql.id_of("ZSDR01")
    want = [r["technical_name"] for r in sql("downstream", id=start, max_depth=5)]
    chain = mcp.tool("catalog_lineage", {"id": start})["chain"]
    assert sorted({e["to_technical_name"] for e in chain}) == sorted(want)
    assert want[0] == "ZSDC01" and {"ZQ_SALES_BY_CUSTOMER", "ZQ_SALES_OVERVIEW"} <= set(want)


def _show(url, path, actions=None):
    if SHOTS:
        browser.screenshot(url, Path(SHOTS) / path, viewport=(760, 420), actions=actions)
    return browser.text(url, actions=actions)


@browser.browser_test
def test_used_by_in_the_host_equals_sql(sql, mcp, apps):
    with devserve.serving(mcp.base_url, apps_dir=apps) as base:
        url = m34_apps.host_url(base, "lineage", "catalog_where_used", {"id": sql.id_of("0CURRENCY")})
        lines = _show(url, "app-lineage-0CURRENCY.png")
    for row in sql("c3_used_by", name="0CURRENCY"):
        for value in (row["from_technical_name"], row["from_display_name"], KINDS[row["kind"]]):
            assert value in lines, (value, lines)


@browser.browser_test
def test_downstream_in_the_host_equals_sql(sql, mcp, apps):
    start = sql.id_of("ZSDR01")
    with devserve.serving(mcp.base_url, apps_dir=apps) as base:
        url = m34_apps.host_url(base, "lineage", "catalog_lineage", {"id": start})
        lines = _show(url, "app-lineage-ZSDR01-downstream.png", actions=[{"click": "Table"}])
    assert "HOPS" in lines, lines
    for row in sql("downstream", id=start, max_depth=5):
        assert row["technical_name"] in lines
