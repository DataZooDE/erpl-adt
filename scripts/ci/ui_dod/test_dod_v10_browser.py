"""V10: the L3 sweep. Every screen of V1-V9, the four MCP apps and the lineage graph, in one
browser and one page, against `catalog webui`, in the light and in the dark scheme. Expected
values come from SQL.

The page is the one the binary carries, when that is what today's sources build; a binary with
older assets is swept through devserve instead (UI_DOD_EMBEDDED=1 insists on its own).
UI_DOD_SHOTS=<dir> writes <dir>/{light,dark}/*.png and served.txt, which says what was swept.

The browser runs in Europe/Berlin: the server's times are UTC and the screen's are local.
"""

import contextlib
import os
import re
import urllib.request
from datetime import datetime, timezone
from pathlib import Path
from zoneinfo import ZoneInfo

import pytest

import browser
import devserve
import diagram_sample
import export_fixtures
import m34_apps
import mcp_apps
import mcp_client
import sqlq
from test_dod_v2 import EXPLORER, SELECTED, TO_SEARCH, UC1, follows
from test_dod_v5 import KINDS
from test_dod_v8 import FORMATS, _check_output, _run
from test_dod_v9 import CURATED, FILL, UC7

pytestmark = [pytest.mark.browser,
              pytest.mark.skipif(not os.environ.get("UI_DOD_BROWSER"),
                                 reason="browser test: run `make ui-dod-browser`")]

ZONE = "Europe/Berlin"
SHOTS = os.environ.get("UI_DOD_SHOTS")
APPS = ("search", "entity", "lineage", "sync")
NAMES = ["0D_FC_PRICE", "0D_FC_N_STK", "0CALDAY", "ZSDC01", "ZT133E1", "ZTRFN_COMPLEX"]
NODES = ("rect[data-node]", "data-node")
QUERIES = ["ZQ_SALES_OVERVIEW", "ZQ_SALES_BY_CUSTOMER", "ZQ_STOCK_BY_PERIOD"]


def typed(lines, code, count):
    """A type row of the tree: its code, or its name and code ("Query elements ELEM"), then its count."""
    return any((a == code or a.endswith(" " + code)) and b == count for a, b in zip(lines, lines[1:]))


def local(utc: str, pattern: str = "%Y-%m-%d %H:%M %Z") -> str:
    """A time of the server (UTC, no zone) as the screen writes it."""
    at = datetime.fromisoformat(utc[:19]).replace(tzinfo=timezone.utc)
    return at.astimezone(ZoneInfo(ZONE)).strftime(pattern)


# --- what is swept ---------------------------------------------------------------------------

def _get(url: str) -> bytes:
    opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))
    with opener.open(url, timeout=30) as response:
        return response.read()


@pytest.fixture(scope="module")
def built(tmp_path_factory):
    return mcp_apps.build(tmp_path_factory.mktemp("v10-kit"))


@pytest.fixture(scope="module")
def served(mcp, built, tmp_path_factory):
    """{"web": whether the binary's own page is swept, "apps": the directory of the app files}."""
    insist = os.environ.get("UI_DOD_EMBEDDED") == "1"
    web = insist or all(
        _get(f"{mcp.base_url}/{name}") == (built / "dist" / "web" / name).read_bytes()
        for name in ("erpl-adt-ui.js", "erpl-adt-ui.css"))

    embedded = tmp_path_factory.mktemp("v10-apps")
    for app in APPS:
        [content] = mcp.rpc("resources/read", {"uri": f"ui://erpl-adt/{app}"})["contents"]
        (embedded / f"{app}.html").write_text(content["text"], encoding="utf-8")
    same = all((embedded / f"{a}.html").read_bytes()
               == (built / "dist" / "mcp-apps" / f"{a}.html").read_bytes() for a in APPS)
    apps = embedded if insist or same else built / "dist" / "mcp-apps"

    said = (f"web UI: {'embedded in the binary' if web else 'devserve over the binary (its assets are stale)'}\n"
            f"MCP apps: {'the binary resources/read' if apps == embedded else 'built from the sources'}\n")
    print(said)
    if SHOTS:
        Path(SHOTS).mkdir(parents=True, exist_ok=True)
        (Path(SHOTS) / "served.txt").write_text(said, encoding="utf-8")
    return {"web": web, "apps": apps}


@pytest.fixture(scope="module")
def one_browser():
    with browser.session(ZONE) as session:
        yield session


@pytest.fixture(scope="module", params=["light", "dark"])
def scheme(request):
    return request.param


class Ui:
    def __init__(self, session, scheme, base, host):
        self.session, self.scheme, self.base, self.host = session, scheme, base, host

    def read(self, route=None, *actions, url=None, shot=None, **options):
        """Goes to a route (none: stays), acts, and reads. No page may log an error."""
        if route is not None:
            url = self.base + route
        answer = self.session.read(
            url, list(actions), color_scheme=self.scheme,
            screenshot=Path(SHOTS) / self.scheme / f"{shot}.png" if SHOTS and shot else None,
            **options)
        assert answer["errors"] == [], answer["errors"]
        return answer

    def lines(self, route=None, *actions, **options):
        return self.read(route, *actions, **options)["texts"]

    def app(self, app, tool, arguments):
        return f"{m34_apps.host_url(self.host, app, tool, arguments)}&theme={self.scheme}"


@contextlib.contextmanager
def _web(server, served, built):
    if served["web"]:
        yield server.base_url
    else:
        with devserve.serving(server.base_url, web_dir=built / "dist" / "web") as url:
            yield url


@pytest.fixture(scope="module")
def ui(one_browser, scheme, mcp, served, built):
    with _web(mcp, served, built) as base, \
            devserve.serving(mcp.base_url, web_dir=built / "dist" / "web",
                             apps_dir=served["apps"]) as host:
        yield Ui(one_browser, scheme, base, host)


def entity(sql, name, tail=""):
    return f"/entity/{sql.id_of(name)}{tail}"


def token(scheme: str, name: str) -> str:
    """A colour of the generated token sheet, as getComputedStyle writes it."""
    css = (export_fixtures.REPO / "packages/erpl-adt-ui/src/theme/tokens.css").read_text()
    start = css.index(":root {" if scheme == "light" else ':root[data-theme="dark"] {')
    value = re.search(rf"--{name}: #([0-9A-F]{{6}});", css[start:]).group(1)
    return "rgb({}, {}, {})".format(*(int(value[i:i + 2], 16) for i in (0, 2, 4)))


# --- V1: shell and sidebar -------------------------------------------------------------------

def test_sidebar(sql, ui):
    [footer] = sql("v1_footer")
    [synced] = sqlq.query(sql.db, "SELECT finished_at FROM sync_runs ORDER BY started_at DESC, id DESC LIMIT 1")
    want = ["erpl-adt catalog", "NAVIGATE", "Discover", str(footer["entity_count"]),
            "Sync status", "Export", "DOMAINS"]
    for row in sql("v1_domain_counts"):
        want += [row["domain"], str(row["n"])]
    want.append(f"A4H · schema v{footer['schema_version']} · "
                f"synced {local(str(synced['finished_at']), '%H:%M %Z')}")
    answer = ui.read("/", {"wait": "schema v"}, selector="erpl-sidebar", shot="discover-empty")
    assert answer["texts"] == want
    assert token(ui.scheme, "canvas-bg") in answer["backgrounds"]


# --- V2: the explorer ------------------------------------------------------------------------

def test_browse_to_the_composite_provider(sql, ui):
    row = sql("v2_rows_by_type", domain="BW", type="HCPR")[0]
    lines = ui.lines("/", {"click": "HCPR"}, {"wait": row["technical_name"]}, selector=EXPLORER)
    for t in sql("v2_type_tree"):
        assert typed(lines, t["object_type"], str(t["n"])), lines
    assert follows(lines, row["technical_name"], row["display_name"]), lines
    opened = ui.lines(None, {"click": row["technical_name"]}, selector=SELECTED,
                      shot="discover-bw-hcpr")
    assert opened == [row["technical_name"], row["display_name"]]


def test_search_and_open_with_the_keyboard(sql, ui):
    top = sql("v2_search_top", name=UC1)[0]
    lines = ui.lines("/", *TO_SEARCH, {"type": UC1}, {"wait": top["display_name"]},
                     selector=EXPLORER)
    # The type badge stands between the name and the description.
    assert lines[:2] == [UC1, top["technical_name"]] and top["display_name"] in lines[2:4], lines
    opened = ui.lines(None, {"press": "Enter"}, {"wait": "INFOOBJECT"}, selector=SELECTED,
                      shot="discover-search-0D_FC_PRICE")
    assert opened == [top["technical_name"], "IOBJ KYF", top["display_name"]]


def test_domain_filter(sql, ui):
    bw = sum(r["n"] for r in sql("v2_type_tree") if r["domain"] == "BW")
    lines = ui.lines("/", {"click": "BW"}, {"wait": "All domains"}, selector=EXPLORER)
    assert follows(lines, "BW", str(bw)) and "All domains" in lines, lines
    assert "No ABAP objects" in ui.lines(None, {"click": "ABAP"}, selector=EXPLORER)


# --- V3: the entity page ---------------------------------------------------------------------

@pytest.mark.parametrize("name", NAMES)
def test_entity_page(sql, ui, name):
    want = sql("v3_header", name=name)[0]
    kind = {"ZSDC01": "hcpr", "ZT133E1": "adso", "ZTRFN_COMPLEX": "trfn"}.get(name, "iobj")
    lines = ui.lines(entity(sql, name), {"wait": "USED BY"}, selector="erpl-entity-page",
                     shot=f"entity-{kind}-{name}")
    text = " ".join(" ".join(lines).split())
    assert want["display_name"] in text
    assert f"{want['domain']} · {want['object_type']} · {name} · extracted today" in text
    assert ("Incomplete" in lines) == want["incomplete"]
    assert "Curated" not in lines
    for field in sql("v3_fields", name=name):
        for cell in (field["name"], field["type"], field["description"]):
            assert cell in text, cell


# --- V4: the BW section ----------------------------------------------------------------------

def test_key_figure(sql, ui):
    row = sql("v4_iobj", name="0D_FC_PRICE")[0]
    lines = ui.lines(entity(sql, "0D_FC_PRICE"), {"wait": "INFOOBJECT"},
                     selector='[data-block="iobj"]')
    facts = dict(zip(lines, lines[1:]))
    assert facts["Aggregation"] == row["aggregation"]
    assert facts["Unit"] == row["unit_iobj"]
    assert facts["Exception aggregation"] == \
        f"{row['exception_aggregation']} by {row['exception_ref_iobj']}"


def test_composite_provider_mappings(sql, ui):
    lines = ui.lines(entity(sql, "ZSDC01"), {"wait": "UNION U1"}, selector='[data-block="node-U1"]')
    for row in sql("v4_hcpr_mapping_counts", name="ZSDC01"):
        at = lines.index(row["input"])
        assert str(row["n"]) in lines[at + 1:at + 4], row


def test_unread_parts(sql, ui):
    want = sql("v4_unknown", name="ZTRFN_COMPLEX")
    count = f"{want[0]['total']} parts not read"
    lines = ui.lines(entity(sql, "ZTRFN_COMPLEX"), {"wait": count},
                     {"click": count, "exact": False}, {"wait": want[-1]["path"]})
    for row in want:  # in words, with the path as the server wrote it behind them
        assert any(line.endswith(row["path"]) for line in lines), (row, lines)


def test_a_reference_leads_to_its_entity(sql, ui):
    ref = sql("v4_iobj", name="0D_FC_PRICE")[0]["exception_ref_iobj"]
    answer = ui.read(entity(sql, "0D_FC_PRICE"), {"wait": "INFOOBJECT"}, {"tap": f"erpl-bw-section a:text-is('{ref}')"},
                     {"wait": f"BW · IOBJ · {ref}"})
    assert answer["url"].endswith(entity(sql, ref))


@pytest.mark.parametrize("name", QUERIES)
def test_query_block(sql, ui, name):
    lines = ui.lines(entity(sql, name), {"wait": "ROWS, COLUMNS, FREE CHARACTERISTICS"},
                     shot=f"entity-query-{name}")
    for row in sql("x_query_axes", name=name):
        assert row["name"] in lines, row
    for row in sql("x_query_filters", name=name):
        assert row["formula"] in lines, row
    for row in sql("x_query_keyfigures", name=name):
        assert row["name"] in lines and row["formula"] in lines, row
    for row in sql("x_query_variables", name=name):
        assert row["name"] in lines, row


# --- V5: the rail ----------------------------------------------------------------------------

def _rail(sql, ui, name, section):
    return ui.lines(entity(sql, name), {"wait": "PROVENANCE"}, {"wait": "USED BY"},
                    selector=f'erpl-entity-rail [data-section="{section}"]')


def _pairs(lines, rows):
    names = mcp_apps.unbadged(lines)
    pairs = set(zip(names, names[1:]))
    for row in rows:
        assert (row["technical_name"], KINDS[row["kind"]]) in pairs, (row, lines)


@pytest.mark.parametrize("name,section,query", [
    ("0CALDAY", "used-by", "v5_used_by"), ("0D_FC_PRICE", "depends-on", "v5_depends_on"),
    ("ZSDR01", "used-by", "v5_used_by")])
def test_rail_edges(sql, ui, name, section, query):
    _pairs(_rail(sql, ui, name, section), sql(query, name=name))


def test_rail_inputs_of_the_composite_provider(sql, ui):
    inputs = [r for r in sql("v5_depends_on", name="ZSDC01") if r["kind"] == "hcpr_input"]
    _pairs(_rail(sql, ui, "ZSDC01", "depends-on"), inputs)


def test_rail_provenance(sql, ui):
    row = sql("v5_provenance", name="0D_FC_PRICE")[0]
    lines = _rail(sql, ui, "0D_FC_PRICE", "provenance")
    for value in (row["system_sid"], row["package_or_infoarea"], local(str(row["changed_at"])),
                  local(str(row["extracted_at"]))):
        assert value in lines, (value, lines)


def test_rail_downstream_and_no_drivers(sql, ui):
    lines = _rail(sql, ui, "ZSDR01", "downstream")
    for row in sql("downstream", id=sql.id_of("ZSDR01"), max_depth=3):
        hops = f"{row['depth']} hop{'s' if row['depth'] > 1 else ''}"
        names = mcp_apps.unbadged(lines)
        assert (row["technical_name"], hops) in set(zip(names, names[1:]))
    assert sql("v5_drivers", name="ZSDR01") == []
    assert _rail(sql, ui, "ZSDR01", "drivers") == []


# --- V6: sync status -------------------------------------------------------------------------

def test_sync_status(sql, ui):
    labels = [r["label"] for r in sql("run_labels")]
    lines = ui.lines("/admin/sync", {"wait": labels[0]}, shot="sync-status")
    [stats] = sql("stats")
    start = lines.index("ENTITIES")
    strip = (("ENTITIES", "entity_count"), ("FIELDS", "field_count"), ("EDGES", "edge_count"),
             ("UNRESOLVED", "unresolved_edge_count"), ("CURATED", "curated_entity_count"))
    assert lines[start:start + 10] == [v for label, key in strip for v in (label, str(stats[key]))]
    assert [line for line in lines if line in labels] == labels
    for run in sql("v6_runs"):
        assert local(run["finished"]) in lines, lines


# --- V7: relationships -----------------------------------------------------------------------

def test_relationship_lenses(sql, ui):
    used_by = ui.lines(entity(sql, "0CALDAY", "/relate"), {"wait": "ZT133E1"},
                       shot="relationships-0CALDAY")
    for row in sql("v7_used_by", name="0CALDAY"):
        assert row["other_technical_name"] in used_by
        assert row["other_display_name"] in used_by
    downstream = ui.lines(entity(sql, "ZSDR01", "/relate?lens=used-by"), {"wait": "Downstream"},
                          {"click": "Downstream"}, {"click": "Table"}, {"wait": "ZSDC01"},
                          shot="relationships-ZSDR01-downstream")
    for row in sql("downstream", id=sql.id_of("ZSDR01"), max_depth=5):
        assert row["technical_name"] in downstream
    inputs = ui.lines(entity(sql, "ZSDC01", "/relate?lens=depends-on"), {"wait": "ZSDR02"})
    assert "ZSDR01" in inputs and "ZSDR02" in inputs


# --- V8: feed export -------------------------------------------------------------------------

def test_export(erpl_binary, sql, ui, tmp_path):
    [system] = [r["system_sid"] for r in sql("v8_systems")]
    scopes = sql("v8_scopes")
    for fmt, title in FORMATS:
        lines = ui.lines("/admin/feed", {"wait": scopes[0]["scope"]}, {"click": title},
                         shot="export-ZFIXTURES" if fmt == "openmetadata" else None)
        # The export brings more than the InfoArea holds: the page says both.
        assert f"objects, {scopes[0]['n']} listed in it" in " ".join(lines)
        [command] = [line for line in lines if line.startswith("erpl-adt catalog build")]
        assert command == (f"erpl-adt catalog build --sid {system} --infoarea ZFIXTURES "
                           f"--format {fmt}")
    _check_output(sql, fmt, _run(erpl_binary, command, tmp_path))


# --- V9: curate ------------------------------------------------------------------------------

def test_curate(erpl_binary, fixture_db, sql, ui, served, built):
    """On a copy of the catalog of its own: it is written to."""
    route = f"/curate/{sql.id_of('0D_FC_PRICE')}"
    with mcp_client.serve_copy(erpl_binary, fixture_db) as server, \
            _web(server, served, built) as base:
        copy = Ui(ui.session, ui.scheme, base, ui.host)
        copy.read(route, *FILL, shot="curate-0D_FC_PRICE-dirty")
        assert copy.lines(None, {"click": "Save"}, selector="erpl-curate") == []
        curated_at = server.tool("catalog_get", {"id": sql.id_of("0D_FC_PRICE")})["biz_curated_at"]
        page = copy.lines(None, {"wait": "Curated at"}, selector="erpl-entity-page",
                          shot="entity-curated-0D_FC_PRICE")
        assert "Curated" in page and local(curated_at) in page, page
        form = copy.lines(route, {"wait": "Line of business"}, selector="erpl-curate")
        server.stop()
        [row] = sqlq.Sql(server.db)("v9_curated", name="0D_FC_PRICE")
    assert row == CURATED
    assert [line for line in form if line in UC7.values()] == list(UC7.values())
    assert "Unsaved changes" not in form


# --- M1-M4: the MCP apps ---------------------------------------------------------------------

def _app(ui, app, tool, arguments, *actions, **options):
    return ui.read(None, *actions, url=ui.app(app, tool, arguments), **options)


def test_app_search(sql, ui):
    want = sql("m1_search_text", text="price")
    answer = _app(ui, "search", "catalog_search", {"query": "price"},
                  {"wait": want[0]["display_name"]}, shot="app-search-price", viewport=(640, 700))
    for row in want:
        assert follows(answer["texts"], row["technical_name"], row["display_name"])
    assert token(ui.scheme, "canvas-bg") in answer["backgrounds"][1:]

    row = sql("v2_rows_by_type", domain="BW", type="HCPR")[0]
    tree = _app(ui, "search", "catalog_object_types", {}, {"click": "HCPR"},
                {"wait": row["technical_name"]}, shot="app-search-hcpr")["texts"]
    assert follows(tree, row["technical_name"], row["display_name"]), tree


@pytest.mark.parametrize("name", ["0D_FC_PRICE", "0D_FC_N_STK", "ZSDC01", "ZTRFN_COMPLEX",
                                  "0CALDAY"])
def test_app_entity(sql, ui, name):
    want = sql("v3_header", name=name)[0]
    lines = _app(ui, "entity", "catalog_get", {"id": sql.id_of(name)}, {"wait": "USED BY"},
                 {"wait": "DOWNSTREAM"}, shot=f"app-entity-{name}")["texts"]
    text = " ".join(" ".join(lines).split())
    assert want["display_name"] in text
    assert f"{want['domain']} · {want['object_type']} · {name} · extracted today" in text
    assert ("Incomplete" in lines) == want["incomplete"]
    assert "Curate" not in lines
    used_by = mcp_apps.section(lines, "USED BY", "DOWNSTREAM")
    for row in sql("v5_used_by", name=name)[:20]:
        assert row["technical_name"] in mcp_apps.unbadged(used_by) or any(u.startswith("Show all") for u in used_by)


def test_app_entity_follows_a_link_and_goes_back(sql, ui):
    lines = _app(ui, "entity", "catalog_get", {"id": sql.id_of("0CALDAY")},
                 {"click": "0D_FC_PRICE"}, {"wait": "BW · IOBJ · 0D_FC_PRICE"}, {"wait": "AV0"})["texts"]
    for row in sql("v5_depends_on", name="0D_FC_PRICE"):
        assert row["technical_name"] in mcp_apps.unbadged(
            mcp_apps.section(lines, "DEPENDS ON", "USED BY"))
    back = ui.lines(None, {"click": "← Back"})
    assert any(line.startswith("BW · IOBJ · 0CALDAY") for line in back), back


def test_app_lineage(sql, ui):
    lines = _app(ui, "lineage", "catalog_where_used", {"id": sql.id_of("0CURRENCY")},
                 {"wait": "ZSDC01"}, shot="app-lineage-0CURRENCY")["texts"]
    for row in sql("c3_used_by", name="0CURRENCY"):
        assert row["from_technical_name"] in lines and row["from_display_name"] in lines
    down = _app(ui, "lineage", "catalog_lineage", {"id": sql.id_of("ZSDR01")},
                {"click": "Table"})["texts"]
    assert "HOPS" in down, down
    for row in sql("downstream", id=sql.id_of("ZSDR01"), max_depth=5):
        assert row["technical_name"] in down


@pytest.mark.parametrize("tool", ["catalog_sync_status", "catalog_stats"])
def test_app_sync(sql, ui, tool):
    labels = [r["label"] for r in sql("run_labels")]
    lines = _app(ui, "sync", tool, {}, {"wait": labels[0]}, shot="app-sync",
                 viewport=(760, 420))["texts"]
    assert [line for line in lines if line in labels] == labels
    for run in sql("v6_runs"):
        assert local(run["finished"]) in lines, lines


# --- the lineage graph -----------------------------------------------------------------------

def _ids(sql, name, direction, depth=5):
    return sorted(r["id"] for r in
                  sql("x_graph_walk", id=sql.id_of(name), direction=direction, max_depth=depth))


@pytest.mark.parametrize("name,lens,direction", [("ZSDR01", "downstream", "down"),
                                                 ("ZSDC01", "lineage", "both"),
                                                 ("ZSDR01", "lineage", "both")])
def test_graph_nodes(sql, ui, name, lens, direction):
    answer = ui.read(entity(sql, name, f"/relate?lens={lens}"), attribute=NODES,
                     shot=f"lineage-{lens}-{name}")
    assert sorted(answer["attributes"]) == _ids(sql, name, direction)


@pytest.mark.parametrize("by_keyboard", [False, True])
def test_graph_node_opens_its_entity(sql, ui, by_keyboard):
    target = sql.id_of("ZSDC01")
    node = f'rect[data-node="{target}"]'
    actions = [{"focus": node}, {"press": "Enter"}] if by_keyboard else [{"tap": node}]
    answer = ui.read(entity(sql, "ZSDR01", "/relate?lens=downstream"), *actions)
    assert answer["url"].endswith(f"/entity/{target}"), answer["url"]
    assert "Sales: orders and billing" in answer["texts"]


def test_graph_in_the_rail(sql, ui):
    start = entity(sql, "ZSDR01")
    answer = ui.read(start, {"wait": "PROVENANCE"}, attribute=NODES, viewport=(1440, 1100),
                     shot="entity-rail-ZSDR01")
    assert sorted(answer["attributes"]) == _ids(sql, "ZSDR01", "both", 2)
    after = ui.read(None, {"tap": "a[aria-label='Open the lineage graph']"})
    assert after["url"].endswith(f"{start}/relate?lens=lineage&view=graph")


def test_graph_in_the_app(sql, ui):
    answer = _app(ui, "lineage", diagram_sample.TOOL,
                  {"id": sql.id_of("ZSDC01"), "direction": "up", "max_depth": 5},
                  attribute=NODES, viewport=(900, 560), shot="app-lineage-ZSDC01")
    assert sorted(answer["attributes"]) == _ids(sql, "ZSDC01", "up")


def test_graph_fallback(sql, ui, mcp, built):
    """A server without the diagram extension: the table stands in."""
    start = sql.id_of("ZSDR01")
    with diagram_sample.standing_in(mcp.base_url, sql, renderer="none") as base, \
            devserve.serving(base, web_dir=built / "dist" / "web") as web:
        answer = ui.read(None, url=f"{web}/entity/{start}/relate?lens=downstream",
                         attribute=NODES)
    assert "No graph: extension not available" in answer["texts"]
    assert answer["attributes"] == []
    for row in sql("downstream", id=start, max_depth=5):
        assert row["technical_name"] in answer["texts"]


# --- V10: keyboard focus, hover and selection ------------------------------------------------

FOCUS_ROUTES = [("/", None), ("/?domain=BW", None), ("0D_FC_PRICE", ""), ("ZTRFN_COMPLEX", ""),
                ("0CALDAY", "/relate"), ("ZSDR01", "/relate?lens=lineage"), ("/admin/sync", None),
                ("/admin/feed", None), ("0D_FC_PRICE", "curate")]


@pytest.mark.parametrize("where,tail", FOCUS_ROUTES)
def test_every_keyboard_stop_shows_a_ring(sql, ui, where, tail):
    if tail is None:
        route, typed = where, []
    elif tail == "curate":  # with unsaved input, so that Save can be reached
        route, typed = f"/curate/{sql.id_of(where)}", [{"wait": "Line of business"},
                                                       {"click": "Owner"}, {"type": "x"}]
    else:
        route, typed = entity(sql, where, tail), []
    stops = ui.read(route, *typed, {"tabThrough": 80})["stops"]
    assert len(stops) > 3, stops
    assert [s["what"] for s in stops if not (s["keyboard"] and s["ring"])] == []


def test_the_mouse_leaves_no_ring(sql, ui):
    clicked = ui.read("/", {"click": "Sync status"})["focused"]
    assert clicked and not clicked["keyboard"], clicked
    clicked = ui.read(entity(sql, "0CALDAY", "/relate"), {"click": "Depends on"})["focused"]
    assert clicked and not clicked["keyboard"], clicked


def _background(ui, route, selector, *actions):
    return ui.read(route, *actions, attribute=(selector, "style:backgroundColor"))["attributes"]


def test_hover_and_selection(sql, ui):
    """A button answers the pointer; a selected row stays marked under it."""
    plain = "rgba(0, 0, 0, 0)"
    curate = f"/curate/{sql.id_of('0D_FC_PRICE')}"
    cancel = "erpl-curate button[type=button]"
    before = _background(ui, curate, cancel, {"wait": "Line of business"})
    assert _background(ui, None, cancel, {"hover": cancel}) != before

    scope = "erpl-feed-export .scope"
    before = _background(ui, "/admin/feed", scope, {"wait": "ZFIXTURES"})
    assert before[0] != plain, "the chosen scope is marked"
    assert _background(ui, None, scope, {"hover": scope}) == before

    row = "erpl-catalog-explorer [aria-current='page']"
    before = _background(ui, "/", row, {"click": "HCPR"}, {"click": "ZSDC01"}, {"wait": "USED BY"})
    assert before and before[0] != plain, before
    assert _background(ui, None, row, {"hover": row}) == before
