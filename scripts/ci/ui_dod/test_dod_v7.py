"""V7: the Relationships view says what SQL says.

L1: paging through each lens with its tool adds up to the edge count. L3 (`make ui-dod-browser`):
the app shell in chromium at /entity/<id>/relate against the real /mcp. The shell is bundled from
the sources, so this needs no committed dist/.
"""

import shutil
import subprocess

import pytest

import browser
import devserve
import export_fixtures
from dod_case import dependency_edges

KIT = export_fixtures.REPO / "packages" / "erpl-adt-ui"

BUILD = """
import * as esbuild from 'esbuild';
import { readFileSync, writeFileSync } from 'node:fs';
const out = process.argv[1];
await esbuild.build({
  entryPoints: ['src/web-entry.ts'], bundle: true, format: 'esm', outfile: out + '/app.js',
  logLevel: 'silent',
});
const css = ['tokens.css', 'base.css'].map((f) => readFileSync('src/theme/' + f, 'utf8')).join('');
writeFileSync(out + '/index.html', '<!doctype html><meta charset="utf-8"><style>' + css +
  '</style><body><erpl-app-shell></erpl-app-shell><script type="module" src="/app.js"></script>');
"""


def _paged(mcp, tool, entity_id):
    edges, cursor = [], 0
    while cursor is not None:
        page = mcp.tool(tool, {"id": entity_id, "max_results": 2, "cursor": cursor})
        edges += page["edges"]
        cursor = page["next_cursor"]
    return edges


@pytest.mark.parametrize("name", ["0CALDAY", "0CURRENCY", "0D_FC_PRICE"])
def test_paging_adds_up_to_the_edge_count(sql, mcp, name):
    entity_id = sql.id_of(name)
    counts = sql("v7_counts", id=entity_id)[0]
    out, into = (_paged(mcp, tool, entity_id) for tool in ("catalog_edges", "catalog_where_used"))
    assert len(dependency_edges("used-by", out, into)) == counts["used_by"]
    assert len(dependency_edges("depends-on", out, into)) == counts["depends_on"]


def test_there_are_no_drivers_on_the_fixture(sql, mcp):
    assert sql("v7_formulas", name="0D_FC_PRICE") == []
    assert mcp.tool("catalog_driver_tree", {"id": sql.id_of("0D_FC_PRICE")})["fields"] == []


@pytest.fixture(scope="module")
def app_dir(tmp_path_factory):
    if not shutil.which("node") or not (KIT / "node_modules" / "esbuild").is_dir():
        pytest.skip("needs node and `npm ci` in packages/erpl-adt-ui")
    out = tmp_path_factory.mktemp("app")
    result = subprocess.run(["node", "--input-type=module", "-e", BUILD, "--", str(out)],
                            cwd=KIT, capture_output=True, text=True, timeout=120)
    assert result.returncode == 0, result.stderr[-3000:]
    return out


@browser.browser_test
def test_the_lenses_in_the_browser_equal_sql(sql, mcp, app_dir):
    calday, adso = sql.id_of("0CALDAY"), sql.id_of("ZSDR01")
    with devserve.serving(mcp.base_url, web_dir=app_dir) as url:
        used_by = browser.text(f"{url}/entity/{calday}/relate",
                               actions=[{"wait": "ZT133E1"}])
        downstream = browser.text(f"{url}/entity/{adso}/relate?lens=used-by",
                                  actions=[{"wait": "Downstream"}, {"click": "Downstream"},
                                           {"click": "Table"}, {"wait": "ZSDC01"}])
        inputs = browser.text(f"{url}/entity/{sql.id_of('ZSDC01')}/relate?lens=depends-on",
                              actions=[{"wait": "ZSDR02"}])
    for row in sql("v7_used_by", name="0CALDAY"):
        assert row["other_technical_name"] in used_by
        assert row["other_display_name"] in used_by
    for name in ("ZSDR01", "ZSDR02"):
        assert name in inputs
    for row in sql("downstream", id=adso, max_depth=5):
        assert row["technical_name"] in downstream
