"""D1: the desktop app shows what SQL says, and reaches the catalog only through Tauri.

L3 (`make ui-dod-browser`): the page of apps/erpl-adt-desktop/ui with the freshly built desktop
bundle, in chromium, under the app's own CSP. A mock `__TAURI__` answers its commands outside the
page and forwards mcp_call_cmd to a real /mcp. UI_DOD_SHOTS=<dir> writes screenshots.
"""

import contextlib
import json
import os
import shutil
import subprocess
import threading
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

import pytest

import browser
import export_fixtures
import mcp_apps
import mcp_client

APP = export_fixtures.REPO / "apps" / "erpl-adt-desktop"
SHOTS = os.environ.get("UI_DOD_SHOTS")
NODES = ("rect[data-node]", "data-node")
WINDOW = (1220, 780)


@pytest.fixture(scope="module")
def site(tmp_path_factory):
    """The app's frontendDist with a bundle of today's sources, served with the app's CSP."""
    built = mcp_apps.build(tmp_path_factory.mktemp("kit"))
    root = tmp_path_factory.mktemp("site")
    for name in ("index.html", "app.css", "boot.js"):
        shutil.copy(APP / "ui" / name, root / name)
    shutil.copytree(built / "dist" / "desktop", root / "vendor")
    csp = json.loads((APP / "tauri.conf.json").read_text())["app"]["security"]["csp"]

    class Handler(SimpleHTTPRequestHandler):
        def __init__(self, *args, **kwargs):
            super().__init__(*args, directory=str(root), **kwargs)

        def end_headers(self):
            self.send_header("Content-Security-Policy", csp)
            super().end_headers()

        def log_message(self, *args):
            pass

    httpd = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
    threading.Thread(target=httpd.serve_forever, daemon=True).start()
    yield f"http://127.0.0.1:{httpd.server_port}"
    httpd.shutdown()
    httpd.server_close()


@pytest.fixture(scope="module")
def other_db(fixture_db, tmp_path_factory) -> Path:
    """A second catalog, one object short."""
    db = tmp_path_factory.mktemp("other") / "other.duckdb"
    shutil.copy(fixture_db, db)
    subprocess.run(["duckdb", str(db), "-c",
                    "DELETE FROM entities WHERE technical_name = 'ZT133E1'"],
                   check=True, capture_output=True,
                   env={k: v for k, v in os.environ.items() if k != "AI_AGENT"})
    return db


@pytest.fixture(scope="module")
def servers(erpl_binary, fixture_db, other_db):
    with mcp_client.serve_copy(erpl_binary, fixture_db) as first, \
            mcp_client.serve_copy(erpl_binary, other_db) as second:
        yield {"/home/demo/fixture.duckdb": first.base_url,
               "/home/demo/other.duckdb": second.base_url}


def _app(site, servers, actions=(), shot=None, opened="/home/demo/fixture.duckdb", **options):
    page = browser.read(
        f"{site}/index.html", actions=list(actions), viewport=WINDOW,
        tauri={"catalogs": servers, "open": opened, "pick": "/home/demo/other.duckdb"},
        screenshot_to=Path(SHOTS) / f"{shot}.png" if SHOTS and shot else None, **options)
    # Only the app's own files are fetched: the catalog is reached through invoke alone.
    assert all(url.startswith(f"{site}/") for url in page["requests"]), page["requests"]
    assert not [url for url in page["requests"] if "/mcp" in url]
    assert page["violations"] == []
    return page


def _sidebar(sql, lines):
    [footer] = sql("v1_footer")
    assert lines[lines.index("Discover") + 1] == str(footer["entity_count"])
    for row in sql("v1_domain_counts"):
        assert lines[lines.index(row["domain"]) + 1] == str(row["n"]), row["domain"]
    assert f"A4H · schema v{footer['schema_version']} · synced {footer['synced']} UTC" in lines


@browser.browser_test
def test_the_shell_and_the_status_footer_equal_sql(sql, site, servers):
    page = _app(site, servers, [{"wait": "schema v"}], shot="discover")
    _sidebar(sql, page["texts"])
    [footer] = sql("v1_footer")
    bar = page["texts"][-5:]
    assert "Running" in bar and "fixture.duckdb" in bar, bar
    assert f"{footer['entity_count']} objects" in bar
    assert "mcp_call_cmd" in page["calls"]


@browser.browser_test
def test_the_entity_page_equals_sql(sql, site, servers):
    want = sql("v3_header", name="0D_FC_PRICE")[0]
    page = _app(site, servers, [{"wait": "schema v"}, {"route": f"/entity/{want['id']}"},
                                {"wait": "extracted"}], shot="entity-0D_FC_PRICE")
    text = " ".join(" ".join(page["texts"]).split())
    assert want["display_name"] in text
    assert f"{want['domain']} · {want['object_type']} · 0D_FC_PRICE · extracted today" in text
    for field in sql("v3_fields", name="0D_FC_PRICE"):
        for cell in (field["name"], field["type"], field["description"]):
            assert cell in text, cell
    for row in sql("v4_iobj", name="0D_FC_PRICE"):
        assert str(row.get("aggregation") or "") in text


@browser.browser_test
def test_the_lineage_graph_is_drawn_for_zsdc01(sql, site, servers):
    start = sql.id_of("ZSDC01")
    page = _app(site, servers, [{"wait": "schema v"},
                                {"route": f"/entity/{start}/relate?lens=lineage"}],
                shot="lineage-ZSDC01", attribute=NODES)
    walk = sql("x_graph_walk", id=start, direction="both", max_depth=5)
    assert sorted(page["attributes"]) == sorted(r["id"] for r in walk)


@browser.browser_test
@pytest.mark.parametrize("route,wait,shot", [
    ("/admin/sync", "ZFIXTURES", "sync"),
    ("/admin/feed", "catalog build --sid", "export-ZFIXTURES"),
    ("/entity/{id}", "Sales: orders and billing", "entity-ZSDC01"),
    ("/entity/{id}/relate?lens=used-by", "ZQ_SALES_OVERVIEW", "used-by-ZSDC01"),
    ("/curate/{id}", "Sales: orders and billing", "curate-ZSDC01"),
])
def test_every_view_works_through_the_transport(sql, site, servers, route, wait, shot):
    path = route.format(id=sql.id_of("ZSDC01"))
    _app(site, servers, [{"wait": "schema v"}, {"route": path}, {"wait": wait}], shot=shot)


@browser.browser_test
def test_open_catalog_switches_to_the_chosen_file(sql, site, servers):
    [footer] = sql("v1_footer")
    less = footer["entity_count"] - 1
    start = sql.id_of("ZSDC01")
    page = _app(site, servers, [{"wait": "schema v"}, {"route": f"/entity/{start}"},
                                {"click": "Open catalog…"}, {"wait": f"{less} objects"},
                                {"wait": "schema v"}], shot="switched")
    lines = page["texts"]
    assert "other.duckdb" in lines and "fixture.duckdb" not in lines
    assert lines[lines.index("Discover") + 1] == str(less)
    assert page["url"].endswith("/"), "an entity of the old catalog is not carried over"
    assert [c for c in page["calls"] if c.endswith("catalog_cmd")] == [
        "pick_catalog_cmd", "open_catalog_cmd"]


@browser.browser_test
def test_without_a_catalog_the_app_offers_to_open_one(sql, site, servers):
    page = _app(site, servers, opened=None, shot="no-catalog")
    assert "No catalog open" in page["texts"] and "Stopped" in page["texts"]
    assert "Discover" not in page["texts"]
    after = _app(site, servers, [{"click": "Open catalog…"}, {"wait": "schema v"}], opened=None)
    assert "other.duckdb" in after["texts"] and "Discover" in after["texts"]


@browser.browser_test
def test_the_claude_config_is_copied_by_the_app(site, servers):
    page = _app(site, servers, [{"wait": "schema v"}, {"click": "Copy Claude config"},
                                {"wait": "Copied"}])
    assert "copy_claude_config_cmd" in page["calls"]
