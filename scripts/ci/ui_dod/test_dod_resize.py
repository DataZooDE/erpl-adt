"""L3: the panels of the web UI can be resized, with real pointer and key events, and the sizes
survive a reload; the lineage graph keeps the current node in sight. Against the kit as today's
sources build it, served by devserve over `catalog webui`.

UI_DOD_SHOTS=<dir> writes screenshots.
"""

import os
from pathlib import Path

import pytest

import browser
import devserve
import mcp_apps

pytestmark = [pytest.mark.browser,
              pytest.mark.skipif(not os.environ.get("UI_DOD_BROWSER"),
                                 reason="browser test: run `make ui-dod-browser`")]

SHOTS = os.environ.get("UI_DOD_SHOTS")
RAIL = "erpl-discover aside"
RAIL_LINE = "erpl-discover [role=separator][aria-label='Resize details panel']"
EXPLORER_LINE = "erpl-discover [role=separator][aria-label='Resize catalog explorer']"
SIDEBAR_LINE = "erpl-app-shell [role=separator][aria-label='Resize navigation sidebar']"
HEIGHT_LINE = "erpl-lineage-graph [role=separator]"
CANVAS = "erpl-relationships erpl-lineage-graph .canvas"
CURRENT = "erpl-relationships rect.current"
THUMBNAIL = "erpl-entity-rail erpl-lineage-graph .canvas > svg"


@pytest.fixture(scope="module")
def web(mcp, tmp_path_factory):
    built = mcp_apps.build(tmp_path_factory.mktemp("resize-kit"))
    with devserve.serving(mcp.base_url, web_dir=built / "dist" / "web") as url:
        yield url


@pytest.fixture
def page():
    """A browser of its own, so that no stored size comes from another test."""
    with browser.session("UTC") as session:
        yield session


class Ui:
    def __init__(self, session, base):
        self.session, self.base = session, base
        self.scheme, self.viewport = "light", (1440, 900)

    def read(self, route=None, *actions, shot=None, **options):
        answer = self.session.read(
            self.base + route if route is not None else None, list(actions),
            color_scheme=self.scheme, viewport=self.viewport,
            screenshot=Path(SHOTS) / f"{shot}-{self.scheme}.png" if SHOTS and shot else None,
            **options)
        assert answer["errors"] == [], answer["errors"]
        return answer

    def box(self, selector, route=None, *actions, **options):
        [box] = self.read(route, *actions, attribute=(selector, "rect"), **options)["attributes"]
        return box

    def value(self, selector, *actions):
        [value] = self.read(None, *actions, attribute=(selector, "aria-valuenow"))["attributes"]
        return int(value)


@pytest.fixture
def ui(page, web):
    return Ui(page, web)


def test_drag_the_rail_and_it_stays_after_a_reload(sql, ui):
    route = f"/entity/{sql.id_of('ZSDR01')}"
    before = ui.box(RAIL, route, {"wait": "PROVENANCE"}, shot="rail-default")
    picture = ui.box(THUMBNAIL)
    assert before["width"] == 300

    wide = ui.box(RAIL, None, {"drag": RAIL_LINE, "by": [-200, 0]}, shot="rail-wide")
    assert wide["width"] == 500
    focused = ui.read(None)["focused"]
    assert not (focused and focused["ring"]), "a drag leaves no focus ring behind"
    # The lineage picture follows the rail and keeps its proportions.
    scaled = ui.box(THUMBNAIL)
    assert scaled["width"] - picture["width"] == pytest.approx(200, abs=1)
    assert scaled["height"] / scaled["width"] == pytest.approx(picture["height"] / picture["width"], rel=0.02)

    assert ui.box(RAIL, route, {"wait": "PROVENANCE"})["width"] == 500, "kept over a reload"
    narrow = ui.box(RAIL, None, {"drag": RAIL_LINE, "by": [900, 0]}, shot="rail-narrow")
    assert narrow["width"] == 220, "not below the minimum"
    assert ui.box(RAIL, None, {"dblclick": RAIL_LINE})["width"] == 300

    widest = ui.box(RAIL, None, {"drag": RAIL_LINE, "by": [-1400, 0]})["width"]
    assert 500 < widest <= 0.6 * 1440 and ui.box("erpl-discover main")["width"] >= 320


def test_keyboard(sql, ui):
    ui.read(f"/entity/{sql.id_of('ZSDR01')}", {"wait": "PROVENANCE"})
    assert ui.value(RAIL_LINE, {"focus": RAIL_LINE}, {"press": "ArrowLeft"}) == 310
    assert ui.value(RAIL_LINE, {"press": "Shift+ArrowLeft"}) == 360
    assert ui.value(RAIL_LINE, {"press": "Home"}) == 220
    assert ui.value(RAIL_LINE, {"press": "Enter"}) == 300
    focused = ui.read(None, {"press": "ArrowLeft"})["focused"]
    assert focused["ring"] and focused["keyboard"], focused
    assert ui.value(EXPLORER_LINE, {"focus": EXPLORER_LINE}, {"press": "ArrowRight"}) == 286
    assert ui.value(SIDEBAR_LINE, {"focus": SIDEBAR_LINE}, {"press": "ArrowRight"}) == 230
    assert ui.box("erpl-sidebar")["width"] == 230


def test_collapse(sql, ui):
    route = f"/entity/{sql.id_of('ZSDR01')}"
    ui.read(route, {"wait": "PROVENANCE"})
    ui.read(None, {"tap": "erpl-discover button[aria-label='Collapse details panel']"},
            {"tap": "erpl-discover button[aria-label='Collapse catalog explorer']"}, shot="collapsed")
    assert ui.box(RAIL, route)["width"] == 0, "kept over a reload"
    assert ui.box("erpl-catalog-explorer")["width"] == 0
    ui.read(None, {"tap": "erpl-discover button[aria-label='Expand details panel']"},
            {"tap": "erpl-discover button[aria-label='Expand catalog explorer']"})
    assert ui.box(RAIL)["width"] == 300 and ui.box("erpl-catalog-explorer")["width"] == 276


def test_the_window_clamps_and_the_narrow_layout_has_no_splitters(sql, ui):
    route = f"/entity/{sql.id_of('ZSDR01')}"
    ui.read(route, {"wait": "PROVENANCE"}, {"drag": RAIL_LINE, "by": [-250, 0]})
    ui.viewport = (1150, 900)
    assert ui.box(RAIL)["width"] < 550 and ui.box("erpl-discover main")["width"] >= 320
    ui.viewport = (1440, 900)
    assert ui.box(RAIL)["width"] == 550, "the wanted width comes back with the room"
    ui.viewport = (800, 900)
    for selector in (RAIL_LINE, EXPLORER_LINE, SIDEBAR_LINE):
        assert ui.box(selector, shot="narrow")["width"] == 0, selector
    assert ui.box("erpl-discover main")["width"] > 700


def _inside(node, box):
    return node["top"] >= box["top"] and node["bottom"] <= min(box["bottom"], 900)


def test_lineage_height_and_the_current_node(sql, ui):
    route = f"/entity/{sql.id_of('ZQ_SALES_OVERVIEW')}/relate?lens=lineage"
    ui.read(route, {"wait": "Fit"})
    assert _inside(ui.box(CURRENT), ui.box(CANVAS))

    start = ui.box(CANVAS)["height"]
    taller = ui.box(CANVAS, None, {"drag": HEIGHT_LINE, "by": [0, 120]})["height"]
    assert taller == pytest.approx(start + 120, abs=2)
    ui.read(route, {"wait": "Fit"}, shot="lineage-tall")
    assert ui.box(CANVAS)["height"] == taller, "kept over a reload"
    assert _inside(ui.box(CURRENT), ui.box(CANVAS)), "in sight in a canvas taller than the window"

    ui.read(None, {"focus": HEIGHT_LINE}, {"press": "Home"})
    assert ui.box(CANVAS)["height"] == 200
    assert _inside(ui.box(CURRENT, route), ui.box(CANVAS)), "in sight in a low canvas"
    # A change of the room fits again and keeps it in sight.
    ui.viewport = (1000, 900)
    ui.read(None)
    ui.viewport = (1440, 900)
    assert _inside(ui.box(CURRENT), ui.box(CANVAS))


def test_dark(sql, ui):
    ui.scheme = "dark"
    route = f"/entity/{sql.id_of('ZSDR01')}"
    ui.read(route, {"wait": "PROVENANCE"}, shot="rail-default")
    ui.read(None, {"drag": RAIL_LINE, "by": [-200, 0]}, {"hover": RAIL_LINE}, shot="rail-wide")
    ui.read(None, {"drag": RAIL_LINE, "by": [900, 0]}, shot="rail-narrow")
    ui.read(f"/entity/{sql.id_of('ZQ_SALES_OVERVIEW')}/relate?lens=lineage", {"wait": "Fit"},
            {"drag": HEIGHT_LINE, "by": [0, 120]}, shot="lineage-tall")
