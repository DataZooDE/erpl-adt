"""V2, the Discover explorer: L1 (payload) and L3 (the component in chromium) against SQL."""

import os
import shutil
import subprocess
from pathlib import Path

import pytest

import browser
import devserve
import export_fixtures

KIT = export_fixtures.REPO / "packages" / "erpl-adt-ui"
UC1 = "0D_FC_PRICE"


def typed(lines, code, count):
    """A type row of the tree: its code, or its name and code ("Query elements ELEM"), then its count."""
    return any((a == code or a.endswith(" " + code)) and b == count for a, b in zip(lines, lines[1:]))


def test_object_types_and_subtypes_equal_sql(sql, mcp):
    types = mcp.tool("catalog_object_types", {})["types"]
    assert sorted((t["domain"], t["object_type"], t["count"]) for t in types) == [
        (r["domain"], r["object_type"], r["n"]) for r in sql("v2_type_tree")]

    subtypes = mcp.tool("catalog_object_subtypes", {})["subtypes"]
    assert sorted((s["domain"], s["object_type"], s["object_subtype"], s["count"])
                  for s in subtypes) == [
        (r["domain"], r["object_type"], r["object_subtype"], r["n"])
        for r in sql("v2_subtype_tree")]


def test_rows_of_every_type_equal_sql(sql, mcp):
    for t in sql("v2_type_tree"):
        hits = mcp.tool("catalog_search", {
            "query": "", "domain": t["domain"], "object_type": t["object_type"],
            "max_results": 100})["hits"]
        want = sql("v2_rows_by_type", domain=t["domain"], type=t["object_type"])
        assert [(h["technical_name"], h["display_name"]) for h in hits] == [
            (r["technical_name"], r["display_name"]) for r in want]


def test_search_puts_the_exact_name_first(sql, mcp):
    top = mcp.tool("catalog_search", {"query": UC1})["hits"][0]
    want = sql("v2_search_top", name=UC1)[0]
    assert (top["id"], top["technical_name"]) == (want["id"], want["technical_name"])


# The web UI as `npm run build` would make it, but from today's sources and outside dist/.
BUILD = """
import * as esbuild from 'esbuild';
import { readFileSync, writeFileSync } from 'node:fs';
const [out] = process.argv.slice(1);
await esbuild.build({
  entryPoints: ['src/web-entry.ts'], bundle: true, format: 'esm',
  outfile: out + '/app.js', tsconfig: 'tsconfig.json', logLevel: 'error',
});
const css = ['tokens', 'base'].map((n) => readFileSync(`src/theme/${n}.css`, 'utf8')).join('');
writeFileSync(out + '/app.css', css);
writeFileSync(out + '/index.html', '<!doctype html><meta charset="utf-8">'
  + '<link rel="stylesheet" href="/app.css"><body><erpl-app-shell></erpl-app-shell>'
  + '<script type="module" src="/app.js"></script>');
"""


@pytest.fixture(scope="module")
def web(tmp_path_factory, mcp):
    if not shutil.which("node") or not (KIT / "node_modules" / "esbuild").is_dir():
        pytest.skip("needs node and `npm ci` in packages/erpl-adt-ui")
    out = tmp_path_factory.mktemp("v2-web")
    built = subprocess.run(["node", "--input-type=module", "-e", BUILD, "--", str(out)],
                           cwd=KIT, capture_output=True, text=True, timeout=120)
    assert built.returncode == 0, built.stderr[-3000:]
    with devserve.serving(mcp.base_url, web_dir=out) as url:
        yield url


EXPLORER = "erpl-catalog-explorer"
SELECTED = 'erpl-catalog-explorer [aria-current="page"]'


def follows(lines, first, second):
    return any(a == first and b == second for a, b in zip(lines, lines[1:]))


# From a tree node, up past the top of the list is the search box.
TO_SEARCH = [{"click": "ADSO"}, {"press": "ArrowUp"}, {"press": "ArrowUp"}]


@browser.browser_test
def test_browsing_from_bw_to_the_composite_provider(sql, web):
    """UC3: DOMAINS -> BW -> HCPR -> ZSDC01."""
    lines = browser.text(web, EXPLORER, actions=[{"click": "HCPR"}, {"wait": "ZSDC01"}])
    for t in sql("v2_type_tree"):
        assert typed(lines, t["object_type"], str(t["n"])), lines
    row = sql("v2_rows_by_type", domain="BW", type="HCPR")[0]
    assert follows(lines, row["technical_name"], row["display_name"]), lines

    opened = browser.text(web, SELECTED, actions=[{"click": "HCPR"}, {"click": "ZSDC01"}])
    assert opened == [row["technical_name"], row["display_name"]], opened


@browser.browser_test
def test_searching_and_opening_with_the_keyboard(sql, web):
    """UC1: search 0D_FC_PRICE, Enter opens it, the explorer stays."""
    top = sql("v2_search_top", name=UC1)[0]
    actions = [*TO_SEARCH, {"type": UC1}, {"wait": top["display_name"]}]
    lines = browser.text(web, EXPLORER, actions=actions)
    # The box, then the hits.
    # The type badge stands between the name and the description.
    assert lines[:2] == [UC1, top["technical_name"]] and top["display_name"] in lines[2:4], lines

    opened = browser.text(web, SELECTED, actions=[*actions, {"press": "Enter"}])
    assert opened == [top["technical_name"], "IOBJ KYF", top["display_name"]], opened


@browser.browser_test
def test_the_sidebar_domain_keeps_the_explorer_to_it(sql, web):
    bw = sum(r["n"] for r in sql("v2_type_tree") if r["domain"] == "BW")
    lines = browser.text(web, EXPLORER, actions=[{"click": "BW"}, {"wait": "All domains"}])
    assert follows(lines, "BW", str(bw)) and "All domains" in lines, lines

    empty = browser.text(web, EXPLORER, actions=[{"click": "ABAP"}])
    assert "No ABAP objects" in empty, empty


@browser.browser_test
def test_screenshots(sql, web, tmp_path_factory):
    out = Path(os.environ.get("UI_DOD_SHOTS") or tmp_path_factory.mktemp("shots"))
    top = sql("v2_search_top", name=UC1)[0]
    browser.screenshot(web, out / "discover-empty.png")
    browser.screenshot(web, out / "discover-search-0D_FC_PRICE.png", actions=[
        *TO_SEARCH, {"type": UC1}, {"wait": top["display_name"]}, {"press": "Enter"}])
    browser.screenshot(web, out / "discover-bw-hcpr.png",
                       actions=[{"click": "HCPR"}, {"click": "ZSDC01"}])
