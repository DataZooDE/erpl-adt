"""DoD of V5, the entity rail: L1 (the payloads equal SQL) and L3 (the screen equals SQL).

L2 is packages/erpl-adt-ui/test/components/entity/v5_rail.dod.test.ts.
"""

import os
from pathlib import Path

import pytest

import browser
import mcp_apps
import devserve
from dod_case import dependency_edges

ENTITIES = ["0CALDAY", "0CURRENCY", "0D_FC_PRICE", "ZSDR01", "ZSDC01"]
# What the rail writes for a kind (components/shared/format.ts).
KINDS = {"uses_iobj": "uses", "hcpr_input": "Input", "unit_of": "Unit",
         "exception_ref": "Exception aggregation reference"}


@pytest.fixture(scope="module", autouse=True)
def edges_tool(mcp):
    if "catalog_edges" not in [t["name"] for t in mcp.rpc("tools/list")["tools"]]:
        pytest.skip("this erpl-adt has no catalog_edges")


def _edges(mcp, relation, entity_id):
    out, into = (mcp.tool("catalog_edges", {"id": entity_id, "direction": direction,
                                            "max_results": 500})["edges"]
                 for direction in ("out", "in"))
    return sorted({(e[f"{end}_technical_name"], e["kind"])
                   for e, end in dependency_edges(relation, out, into)})


def _rows(rows):
    return [(r["technical_name"], r["kind"]) for r in rows]


@pytest.mark.parametrize("name", ENTITIES)
def test_edge_payloads(sql, mcp, name):
    entity = sql.id_of(name)
    assert _edges(mcp, "depends-on", entity) == sorted(_rows(sql("v5_depends_on", name=name)))
    assert _edges(mcp, "used-by", entity) == sorted(_rows(sql("v5_used_by", name=name)))
    # catalog_where_used answers what the rail shows under "Used by".
    used = mcp.tool("catalog_where_used", {"id": entity, "max_results": 500})["edges"]
    assert {e["user_technical_name"] for e in used} == {
        r["technical_name"] for r in sql("v5_used_by", name=name)}


def test_a_composite_provider_depends_on_its_inputs(sql):
    inputs = [("ZSDR01", "hcpr_input"), ("ZSDR02", "hcpr_input")]
    assert [r for r in _rows(sql("v5_depends_on", name="ZSDC01")) if r[1] == "hcpr_input"] == inputs
    assert _rows(sql("v5_used_by", name="ZSDR01")) == [("ZSDC01", "hcpr_input")]
    assert _rows(sql("v5_depends_on", name="ZSDC01"))[:2] == inputs


@pytest.mark.parametrize("name", ENTITIES)
def test_provenance_payload(sql, mcp, name):
    row = sql("v5_provenance", name=name)[0]
    got = mcp.tool("catalog_get", {"id": sql.id_of(name)})
    for key in ("system_sid", "package_or_infoarea", "changed_at", "extracted_at"):
        assert got.get(key) == row[key], key


def test_changed_by_payload(sql, mcp):
    got = mcp.tool("catalog_get", {"id": sql.id_of("0D_FC_PRICE")})
    if "changed_by" not in got:
        pytest.skip("catalog_get does not emit changed_by: the rail leaves the line out")
    assert got["changed_by"] == sql("v5_provenance", name="0D_FC_PRICE")[0]["changed_by"]


@pytest.mark.parametrize("name", ENTITIES)
def test_downstream_and_drivers_payload(sql, mcp, name):
    entity = sql.id_of(name)
    chain = mcp.tool("catalog_lineage", {"id": entity, "max_depth": 3})["chain"]
    nearest = {}
    for edge in chain:
        target = edge["to_technical_name"]
        nearest[target] = min(edge["depth"], nearest.get(target, edge["depth"]))
    want = {r["technical_name"]: r["depth"] for r in sql("downstream", id=entity, max_depth=3)}
    assert nearest == want
    fields = mcp.tool("catalog_driver_tree", {"id": entity}).get("fields", [])
    assert [(f["name"], f["formula"]) for f in fields] == [
        (r["name"], r["formula"]) for r in sql("v5_drivers", name=name)]


@pytest.fixture(scope="module")
def web(mcp):
    """The built web UI on the real server."""
    with devserve.serving(mcp.base_url) as url:
        yield url


def _section(sql, web, name, section, actions=None):
    return browser.text(browser.app_url(web, f"/entity/{sql.id_of(name)}"),
                        selector=f'erpl-entity-rail [data-section="{section}"]', actions=actions)


def _shown(lines, rows):
    """Every row stands on screen as its name followed by its kind."""
    names = mcp_apps.unbadged(lines)
    pairs = set(zip(names, names[1:]))
    for row in rows:
        assert (row["technical_name"], KINDS[row["kind"]]) in pairs, (row, lines)


@browser.browser_test
def test_used_by_on_screen(sql, web):
    want = sql("v5_used_by", name="0CALDAY")
    lines = _section(sql, web, "0CALDAY", "used-by")
    _shown(lines, want)
    # Grouped by type and name on screen, so only the multiset of kinds is SQL's.
    assert sorted(line for line in lines if line in KINDS.values()) == sorted(KINDS[r["kind"]] for r in want)


@browser.browser_test
def test_depends_on_on_screen(sql, web):
    _shown(_section(sql, web, "0D_FC_PRICE", "depends-on"), sql("v5_depends_on", name="0D_FC_PRICE"))


@browser.browser_test
def test_the_inputs_of_a_composite_provider_on_screen(sql, web):
    inputs = [r for r in sql("v5_depends_on", name="ZSDC01") if r["kind"] == "hcpr_input"]
    assert inputs
    # Among the rows shown before "Show all".
    _shown(_section(sql, web, "ZSDC01", "depends-on"), inputs)
    _shown(_section(sql, web, "ZSDR01", "used-by"), sql("v5_used_by", name="ZSDR01"))


@browser.browser_test
def test_provenance_on_screen(sql, web):
    row = sql("v5_provenance", name="0D_FC_PRICE")[0]
    lines = _section(sql, web, "0D_FC_PRICE", "provenance")
    # The browser of the harness is in UTC.
    for value in (row["system_sid"], row["package_or_infoarea"], f"{row['changed_at'][:16]} UTC"):
        assert value in lines


@browser.browser_test
def test_downstream_on_screen_and_no_drivers(sql, web):
    want = sql("downstream", id=sql.id_of("ZSDR01"), max_depth=3)
    lines = _section(sql, web, "ZSDR01", "downstream")
    for row in want:
        hops = f"{row['depth']} hop{'s' if row['depth'] > 1 else ''}"
        names = mcp_apps.unbadged(lines)
        assert (row["technical_name"], hops) in set(zip(names, names[1:]))
    assert sql("v5_drivers", name="ZSDR01") == []
    assert _section(sql, web, "ZSDR01", "drivers") == []


@browser.browser_test
def test_a_row_opens_its_entity(sql, web):
    target = sql("v5_used_by", name="0CALDAY")[0]["technical_name"]
    title = f"BW · IOBJ · {target}"
    lines = browser.text(browser.app_url(web, f"/entity/{sql.id_of('0CALDAY')}"),
                         actions=[{"wait": "USED BY"}, {"click": target}, {"wait": title}])
    assert any(line.startswith(title) for line in lines)


@browser.browser_test
def test_screenshot(sql, web):
    """Not a comparison: the picture for the review."""
    out = os.environ.get("UI_DOD_SHOTS")
    if not out:
        pytest.skip("set UI_DOD_SHOTS to take screenshots")
    for name in ("0CALDAY", "0D_FC_PRICE", "ZSDC01"):
        browser.screenshot(browser.app_url(web, f"/entity/{sql.id_of(name)}"),
                           Path(out) / f"rail-{name}.png")
