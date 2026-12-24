"""DoD of V4, the BW section: L1 (the payload equals SQL) and L3 (the screen equals SQL).

L2 is packages/erpl-adt-ui/test/components/bw/v4_bw.dod.test.ts. The L3 page holds only the BW
section, so it does not depend on the shell or the entity page.
"""

import subprocess
import urllib.parse
from pathlib import Path

import pytest

import browser
import devserve

KIT = Path(__file__).resolve().parents[3] / "packages" / "erpl-adt-ui"


@pytest.fixture(scope="module")
def links(mcp):
    """InfoObject references are links only on a server that names the ends of an edge."""
    if "catalog_edges" not in [t["name"] for t in mcp.rpc("tools/list")["tools"]]:
        pytest.skip("this erpl-adt has no catalog_edges: names stay text")


def _bw(sql, mcp, name):
    return mcp.tool("catalog_get", {"id": sql.id_of(name)})["bw"]


@pytest.mark.parametrize("name", ["0D_FC_PRICE", "0D_FC_N_STK"])
def test_infoobject_payload(sql, mcp, name):
    got = _bw(sql, mcp, name)["infoobject"]
    for key, value in sql("v4_iobj", name=name)[0].items():
        assert got.get(key) == value, key


def test_composite_provider_payload(sql, mcp):
    got = _bw(sql, mcp, "ZSDC01")
    want = sql("v4_hcpr_inputs", name="ZSDC01")
    assert [(i["node"], i["provider"]) for i in got["hcpr_inputs"]] == [
        (r["node"], r["provider"]) for r in want]
    counts = {}
    for mapping in got["hcpr_mappings"]:
        key = (mapping["node"], mapping["input"])
        counts[key] = counts.get(key, 0) + 1
    assert counts == {(r["node"], r["input"]): r["n"]
                      for r in sql("v4_hcpr_mapping_counts", name="ZSDC01")}


def test_unknown_parts_payload(sql, mcp):
    got = _bw(sql, mcp, "ZTRFN_COMPLEX")
    want = sql("v4_unknown", name="ZTRFN_COMPLEX")
    assert got["schema_complete"] is False
    assert got["unknown_parts"] == [r["path"] for r in want]
    assert got["unknown_parts_total"] == want[0]["total"]


@pytest.mark.parametrize("name", ["0D_FC_PRICE", "ZSDC01"])
def test_referenced_names_are_edge_ends(sql, mcp, links, name):
    edges = mcp.tool("catalog_edges", {"id": sql.id_of(name), "max_results": 500})["edges"]
    names = {e["to_technical_name"]: e["to_id"] for e in edges}
    if name == "0D_FC_PRICE":
        row = sql("v4_iobj", name=name)[0]
        wanted = [row["exception_ref_iobj"], row["unit_iobj"]]
    else:
        wanted = [r["target_field"] for r in sql("v4_hcpr_mappings", name=name)]
    for target in wanted:
        assert names.get(target) == sql.id_of(target), target


@pytest.fixture(scope="module")
def web(tmp_path_factory):
    """A page with the BW section alone."""
    out = tmp_path_factory.mktemp("v4-web")
    esbuild = KIT / "node_modules" / ".bin" / "esbuild"
    subprocess.run([str(esbuild), "test/components/bw/l3-entry.ts", "--bundle", "--format=esm",
                    f"--outfile={out / 'v4.js'}"], cwd=KIT, check=True, capture_output=True)
    theme = KIT / "src" / "theme"
    (out / "v4.css").write_text((theme / "tokens.css").read_text() + (theme / "base.css").read_text()
                                + "body { padding: 24px; max-width: 900px; height: auto; }")
    (out / "index.html").write_text(
        '<!doctype html><meta charset="utf-8"><link rel="stylesheet" href="/v4.css">'
        '<script type="module" src="/v4.js"></script>', encoding="utf-8")
    return out


@pytest.fixture(scope="module")
def page(sql, mcp, web):
    """The URL of an entity's BW section."""
    with devserve.serving(mcp.base_url, web_dir=web) as url:
        yield lambda name: f"{url}/?{urllib.parse.urlencode({'id': sql.id_of(name)})}"


def _facts(lines):
    return {lines[i]: lines[i + 1] for i in range(len(lines) - 1)}


@browser.browser_test
def test_key_figure_on_screen(sql, page):
    row = sql("v4_iobj", name="0D_FC_PRICE")[0]
    lines = browser.text(page("0D_FC_PRICE"), selector='[data-block="iobj"]',
                         actions=[{"wait": "INFOOBJECT"}])
    shown = _facts(lines)
    assert shown["Aggregation"] == row["aggregation"]
    assert shown["Unit"] == row["unit_iobj"]
    assert shown["Exception aggregation"] == (
        f"{row['exception_aggregation']} by {row['exception_ref_iobj']}")


@browser.browser_test
def test_composite_provider_on_screen(sql, page):
    lines = browser.text(page("ZSDC01"), selector='[data-block="node-U1"]',
                         actions=[{"wait": "UNION U1"}])
    for row in sql("v4_hcpr_mapping_counts", name="ZSDC01"):
        at = lines.index(row["input"])
        assert str(row["n"]) in lines[at + 1:at + 4], row


@browser.browser_test
def test_unread_parts_on_screen(sql, page):
    want = sql("v4_unknown", name="ZTRFN_COMPLEX")
    count = f"{want[0]['total']} parts not read"
    lines = browser.text(page("ZTRFN_COMPLEX"), actions=[
        {"wait": count}, {"click": count, "exact": False}, {"wait": want[-1]["path"]}])
    for row in want:  # in words, with the path as the server wrote it behind them
        assert any(line.endswith(row["path"]) for line in lines), (row, lines)


@browser.browser_test
def test_a_reference_navigates_to_its_entity(sql, page, links):
    ref = sql("v4_iobj", name="0D_FC_PRICE")[0]["exception_ref_iobj"]
    wanted = f"navigated {sql.id_of(ref)}"
    lines = browser.text(page("0D_FC_PRICE"),
                         actions=[{"wait": "INFOOBJECT"}, {"click": ref}, {"wait": wanted}])
    assert wanted in lines
