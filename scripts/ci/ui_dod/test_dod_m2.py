"""M2, the entity MCP app: L1 (payloads) and L3 (the app in the scripted host) against SQL.

L2 is packages/erpl-adt-ui/test/mcp-apps/entity.test.ts.
"""

import os
from pathlib import Path

import pytest

import browser
import mcp_apps

NAMES = ["0D_FC_PRICE", "0D_FC_N_STK", "0CALDAY", "ZSDC01", "ZTRFN_COMPLEX"]


def test_catalog_get_opens_this_app(mcp):
    tools = {t["name"]: t for t in mcp.rpc("tools/list")["tools"]}
    assert tools["catalog_get"]["_meta"]["ui"]["resourceUri"] == "ui://erpl-adt/entity"


@pytest.mark.parametrize("name", NAMES)
def test_the_payloads_equal_sql(sql, mcp, name):
    header = sql("v3_header", name=name)[0]
    got = mcp.tool("catalog_get", {"id": header["id"]})
    for key in ("display_name", "domain", "object_type", "technical_name", "extracted_at"):
        assert got[key] == header[key], key
    for direction, query, end in (("in", "c3_used_by", "from"), ("out", "c3_depends_on", "to")):
        edges = mcp.tool("catalog_edges", {"id": header["id"], "direction": direction,
                                           "max_results": 500})["edges"]
        assert sorted({(e["kind"], e[f"{end}_technical_name"]) for e in edges}) == sorted(
            (r["kind"], r[f"{end}_technical_name"]) for r in sql(query, name=name)), direction


@pytest.mark.parametrize("name", ["0D_FC_PRICE", "0D_FC_N_STK"])
def test_the_infoobject_payload_equals_sql(sql, mcp, name):
    got = mcp.tool("catalog_get", {"id": sql.id_of(name)})["bw"]["infoobject"]
    want = sql("v4_iobj", name=name)[0]
    for key in ("iobj_type", "aggregation", "exception_aggregation", "exception_ref_iobj",
                "unit_iobj", "inflow_iobj", "outflow_iobj"):
        assert (got.get(key) or None) == want[key], key


def test_mappings_and_unread_parts_equal_sql(sql, mcp):
    mappings = mcp.tool("catalog_get", {"id": sql.id_of("ZSDC01")})["bw"]["hcpr_mappings"]
    for row in sql("v4_hcpr_mapping_counts", name="ZSDC01"):
        assert sum(m["node"] == row["node"] and m["input"] == row["input"]
                   for m in mappings) == row["n"], row
    unknown = mcp.tool("catalog_get", {"id": sql.id_of("ZTRFN_COMPLEX")})["bw"]["unknown_parts"]
    assert unknown == [r["path"] for r in sql("v4_unknown", name="ZTRFN_COMPLEX")]


@pytest.fixture(scope="module")
def host(mcp, tmp_path_factory):
    with mcp_apps.hosting(mcp, mcp_apps.build(tmp_path_factory.mktemp("apps"))) as url:
        yield url


def entity(sql, host, name):
    return host("entity", "catalog_get", {"id": sql.id_of(name)})


@browser.browser_test
@pytest.mark.parametrize("name", NAMES)
def test_the_app_shows_what_sql_says(sql, host, name):
    want = sql("v3_header", name=name)[0]
    lines = browser.text(entity(sql, host, name),
                         actions=[{"wait": "USED BY"}, {"wait": "DOWNSTREAM"}])
    text = " ".join(" ".join(lines).split())
    assert want["display_name"] in text
    assert f"{want['domain']} · {want['object_type']} · {name} · extracted today" in text
    assert ("Incomplete" in lines) == want["incomplete"]
    assert "Curate" not in lines and "NAVIGATE" not in [line.upper() for line in lines]
    # The rail stands under the page. A long section shows its first rows.
    used_by = mcp_apps.section(lines, "USED BY", "DOWNSTREAM")
    for row in sql("v5_used_by", name=name)[:20]:
        assert row["technical_name"] in mcp_apps.unbadged(used_by) or any(
            line.startswith("Show all") for line in used_by), (row, lines)


@browser.browser_test
def test_used_by_loads_that_entity_in_the_app(sql, host):
    """0CALDAY -> USED BY 0D_FC_PRICE, and back."""
    target = sql("v3_header", name="0D_FC_PRICE")[0]
    assert "0D_FC_PRICE" in [r["technical_name"] for r in sql("v5_used_by", name="0CALDAY")]
    actions = [{"click": "0D_FC_PRICE"}, {"wait": "BW · IOBJ · 0D_FC_PRICE"}, {"wait": "AV0"}]
    lines = browser.text(entity(sql, host, "0CALDAY"), actions=actions)
    assert target["display_name"] in lines, lines
    for row in sql("v5_depends_on", name="0D_FC_PRICE"):
        assert row["technical_name"] in mcp_apps.unbadged(
            mcp_apps.section(lines, "DEPENDS ON", "USED BY")), lines

    back = browser.text(entity(sql, host, "0CALDAY"), actions=[*actions, {"click": "← Back"}])
    assert any(line.startswith("BW · IOBJ · 0CALDAY") for line in back), back
    assert target["display_name"] not in back[:3]


@browser.browser_test
def test_screenshots(sql, host, tmp_path_factory):
    out = Path(os.environ.get("UI_DOD_SHOTS") or tmp_path_factory.mktemp("shots"))
    for name in ("0D_FC_PRICE", "ZSDC01"):
        browser.screenshot(entity(sql, host, name), out / f"app-entity-{name}.png")
    browser.screenshot(entity(sql, host, "0D_FC_PRICE"), out / "app-entity-0D_FC_PRICE-narrow.png",
                       viewport=(640, 900))
