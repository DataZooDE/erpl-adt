"""V3: the entity page says what SQL says.

L1: catalog_get (what the page reads) against v3_header.sql / v3_fields.sql, also after a
curation. L3 (`make ui-dod-browser`): the page in chromium against the real /mcp. The page is
bundled on its own with the kit's esbuild, so this does not depend on the app shell.
"""

import json
import shutil
import subprocess
import urllib.parse

import pytest

import browser
import devserve
import export_fixtures
import mcp_client

KIT = export_fixtures.REPO / "packages" / "erpl-adt-ui"
NAMES = ["0D_FC_PRICE", "0D_FC_N_STK", "ZSDC01", "ZT133E1", "ZTRFN_COMPLEX"]
UC7 = {"definition": "Price per base unit, averaged per calendar day (AV0)",
       "owner": "Sales Controlling", "lob": "Sales", "confidentiality": "internal"}

# The page alone, with the entity of ?id=.
ENTRY = """
import './src/components/entity/page';
import './src/components/shared';
import { HttpTransport } from './src/transport/http';
const page = document.createElement('erpl-entity-page');
page.transport = new HttpTransport();
page.entityId = new URLSearchParams(location.search).get('id');
document.body.append(page);
"""
BUILD = """
import * as esbuild from 'esbuild';
import { readFileSync, writeFileSync } from 'node:fs';
const [entry, out] = process.argv.slice(1);
await esbuild.build({
  stdin: { contents: entry, resolveDir: '.', loader: 'ts' }, bundle: true, format: 'esm',
  outfile: out + '/app.js', logLevel: 'silent',
});
const css = ['tokens.css', 'base.css'].map((f) => readFileSync('src/theme/' + f, 'utf8')).join('');
writeFileSync(out + '/index.html', '<!doctype html><meta charset="utf-8"><style>' + css +
  '</style><body><script type="module" src="/app.js"></script>');
"""


def _equal_to_sql(sql, server, name):
    want = sql("v3_header", name=name)[0]
    got = server.tool("catalog_get", {"id": want["id"]})
    for key in ("display_name", "domain", "object_type", "technical_name", "extracted_at"):
        assert got[key] == want[key], key
    bw = got.get("bw", {})
    assert bool(bw.get("unknown_parts") or bw.get("schema_complete") is False) == want["incomplete"]
    curated = got.get("biz_curated_by") is not None or got.get("biz_curated_at") is not None
    assert curated == want["curated"]
    return got


@pytest.mark.parametrize("name", NAMES)
def test_catalog_get_is_what_sql_says(sql, mcp, name):
    got = _equal_to_sql(sql, mcp, name)
    fields = sql("v3_fields", name=name)
    assert (sorted((f["name"], f.get("description") or "") for f in got.get("fields", []))
            == sorted((f["name"], f["description"]) for f in fields))


@pytest.fixture(scope="module")
def page_dir(tmp_path_factory):
    if not shutil.which("node") or not (KIT / "node_modules" / "esbuild").is_dir():
        pytest.skip("needs node and `npm ci` in packages/erpl-adt-ui")
    out = tmp_path_factory.mktemp("page")
    result = subprocess.run(["node", "--input-type=module", "-e", BUILD, "--", ENTRY, str(out)],
                            cwd=KIT, capture_output=True, text=True, timeout=120)
    assert result.returncode == 0, result.stderr[-3000:]
    return out


def _lines(page_dir, server, entity_id, wait, actions=()):
    with devserve.serving(server.base_url, web_dir=page_dir) as url:
        query = urllib.parse.urlencode({"id": entity_id})
        return browser.text(f"{url}/?{query}", actions=[{"wait": wait}, *actions])


@browser.browser_test
@pytest.mark.parametrize("name", NAMES)
def test_the_page_shows_what_sql_says(sql, mcp, page_dir, name):
    want = sql("v3_header", name=name)[0]
    lines = _lines(page_dir, mcp, want["id"], name)
    text = " ".join(" ".join(lines).split())
    assert want["display_name"] in text
    subtitle = f"{want['domain']} · {want['object_type']} · {name} · extracted today"
    assert subtitle in text
    assert ("Incomplete" in lines) == want["incomplete"]
    assert "Curated" not in lines
    for field in sql("v3_fields", name=name):
        for cell in (field["name"], field["type"], field["description"]):
            assert cell in text, cell


@browser.browser_test
def test_a_curated_entity_shows_its_context(sql, erpl_binary, fixture_db, page_dir):
    entity_id = sql.id_of("0D_FC_PRICE")
    with mcp_client.serve_copy(erpl_binary, fixture_db) as server:
        server.tool("catalog_annotate", {"id": entity_id, **UC7})
        lines = _lines(page_dir, server, entity_id, "Sales Controlling")
    text = " ".join(" ".join(lines).split())
    assert "Curated" in lines
    assert "Confidentiality Internal" in text
    assert UC7["definition"] in text
    assert "Not curated yet" not in text


def test_a_curation_reaches_catalog_get(sql, erpl_binary, fixture_db):
    """On a copy: the pill's rule (`curated`) holds after catalog_annotate."""
    entity_id = sql.id_of("0D_FC_PRICE")
    with mcp_client.serve_copy(erpl_binary, fixture_db) as server:
        server.tool("catalog_annotate", {"id": entity_id, **UC7})
        got = server.tool("catalog_get", {"id": entity_id})
    assert got.get("biz_curated_by") or got.get("biz_curated_at")
    assert got["biz_confidentiality"].lower() == "internal"
