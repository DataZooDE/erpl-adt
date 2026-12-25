"""The MCP apps as citizens of their host (L3): the arguments of the call, theme, silence,
cancellation, model context, ping, size. Built app, scripted host, real /mcp.

L2 is packages/erpl-adt-ui/test/mcp-apps/protocol.test.ts.
"""

import json
import os
from pathlib import Path
from urllib.parse import urlencode

import pytest

import browser
import devserve
import m34_apps

SHOTS = os.environ.get("UI_DOD_SHOTS")


@pytest.fixture(scope="module")
def base(mcp, tmp_path_factory):
    apps = m34_apps.build(tmp_path_factory.mktemp("apps"))
    for app in ("search", "entity", "lineage", "sync"):
        m34_apps.check_single_file(apps / f"{app}.html")
    with devserve.serving(mcp.base_url, apps_dir=apps) as url:
        yield url


def host(base, app, tool, args, **more):
    query = urlencode({"app": app, "tool": tool, "args": json.dumps(args), "log": 1, **more})
    return f"{base}/e2e/host.html?{query}"


def show(url, name, actions=None, viewport=(760, 900)):
    if SHOTS:
        browser.screenshot(url, Path(SHOTS) / f"{name}.png", viewport=viewport, actions=actions)
    return browser.read(url, actions=actions, viewport=viewport)


def logged(lines, method):
    """The payloads of the messages of `method` the app sent."""
    return [json.loads(line[len(method) + 1:]) for line in lines if line.startswith(f"{method} {{")]


def size(lines):
    width, height = next(line for line in lines if line.startswith("size ")).split()[1].split("x")
    return int(width), int(height)


@browser.browser_test
def test_the_search_app_shows_what_the_call_asked_for(mcp, base):
    args = {"query": "", "domain": "BW", "object_type": "IOBJ", "max_results": 3}
    want = mcp.tool("catalog_search", args)["hits"]
    lines = show(host(base, "search", "catalog_search", args), "search-filtered",
                 actions=[{"wait": want[0]["technical_name"]}])["texts"]
    badges = [line for line in lines if line.startswith("BW · ")]
    assert badges == [" · ".join(filter(None, (h["domain"], h["object_type"], h.get("object_subtype"))))
                      for h in want], lines
    for hit in want:
        assert hit["technical_name"] in lines
    assert "Filtered: BW · IOBJ · 3 per page" in lines
    assert "tool catalog_search" not in lines, "the result of the host, not a second search"


@browser.browser_test
def test_object_types_are_a_type_list(mcp, base):
    lines = show(host(base, "search", "catalog_object_types", {"query": "price"}), "search-types",
                 actions=[{"wait": "Object types matching"}])["texts"]
    for row in mcp.tool("catalog_object_types", {"query": "price"})["types"]:
        assert row["object_type"] in lines and str(row["count"]) in lines, lines
    assert not [line for line in lines if line.startswith("tool catalog_")], lines


@browser.browser_test
def test_a_click_is_told_to_the_chat_and_a_ping_is_answered(sql, base):
    hit = sql("v2_search_top", name="0D_FC_PRICE")[0]
    url = host(base, "search", "catalog_search", {"query": "price"})
    lines = show(url, "search-clicked", actions=[
        {"click": hit["technical_name"]}, {"wait": "ui/update-model-context"},
        {"tap": "#ping"}, {"wait": "answer host-ping"}])["texts"]
    assert logged(lines, "ui/update-model-context") == [
        {"technical_name": "0D_FC_PRICE", "object_type": "IOBJ", "id": hit["id"], "view": "entity"}]
    assert "answer host-ping {}" in lines


@browser.browser_test
def test_one_entity_is_asked_for_once_and_stays_compact(sql, base):
    for name in ("0D_FC_PRICE", "ZSDC01"):
        url = host(base, "entity", "catalog_get", {"id": sql.id_of(name)})
        lines = show(url, f"entity-{name}", actions=[{"wait": "DOWNSTREAM"}])["texts"]
        # catalog_edges once for each direction.
        for tool, times in (("catalog_get", 1), ("catalog_edges", 2), ("catalog_where_used", 0)):
            assert lines.count(f"tool {tool}") == times, (tool, lines)
    assert "Show lineage" in lines
    assert "Show 33 more" in lines, "43 mappings, 10 shown"
    whole = browser.text(url, actions=[{"click": "Show 33 more"}])
    assert "Show 33 more" not in whole and len(whole) > len(lines)


@browser.browser_test
def test_the_entity_app_switches_to_lineage_and_back(sql, base):
    url = host(base, "entity", "catalog_get", {"id": sql.id_of("ZSDC01")})
    there = show(url, "entity-lineage", actions=[{"click": "Show lineage"}, {"wait": "Graph"}])["texts"]
    assert logged(there, "ui/update-model-context")[-1]["view"] == "lineage"
    back = browser.text(url, actions=[{"click": "Show lineage"}, {"click": "← Back"}])
    assert "Show lineage" in back and "Graph" not in back


@browser.browser_test
@pytest.mark.parametrize("app,tool,entity", [
    ("search", "catalog_search", None), ("entity", "catalog_get", "ZSDC01"),
    ("lineage", "catalog_lineage_diagram", "ZSDC01"), ("sync", "catalog_stats", None)])
def test_every_app_follows_a_change_of_theme(sql, base, app, tool, entity):
    args = {"id": sql.id_of(entity)} if entity else {"query": "price"} if app == "search" else {}
    url = host(base, app, tool, args)
    before = browser.read(url)["backgrounds"]
    after = show(url, f"{app}-dark", actions=[{"tap": "#dark"}])
    assert after["backgrounds"][1] != before[1], (before, after["backgrounds"])
    if app == "lineage":
        assert after["texts"].count("tool catalog_lineage_diagram") == 2, "asked again, in dark"


@browser.browser_test
@pytest.mark.parametrize("app,tool,entity", [
    ("search", "catalog_search", None), ("entity", "catalog_get", "ZSDC01"),
    ("lineage", "catalog_where_used", "0CURRENCY"), ("sync", "catalog_stats", None)])
def test_a_cancelled_call_says_so(sql, base, app, tool, entity):
    args = {"id": sql.id_of(entity)} if entity else {"query": "price"} if app == "search" else {}
    url = host(base, app, tool, args, mode="cancel")
    lines = show(url, f"{app}-cancelled", actions=[{"wait": "The tool call was cancelled."}])["texts"]
    assert "Load anyway" in lines, lines


@browser.browser_test
@pytest.mark.parametrize("app,tool,mode,message", [
    ("sync", "catalog_stats", "noinit", "The host did not answer within 15 s"),
    ("sync", "catalog_stats", "hang", "Could not load this: The host did not answer within 15 s"),
    ("search", "catalog_search", "noresult", "No result came from the host."),
    ("lineage", "catalog_where_used", "noresult", "No result came from the host.")])
def test_silence_ends_in_a_message_with_retry(sql, base, app, tool, mode, message):
    args = {"id": sql.id_of("0CURRENCY")} if app == "lineage" else {"query": "price"}
    url = host(base, app, tool, args, mode=mode)
    lines = show(url, f"{app}-{mode}", actions=[{"wait": message}])["texts"]
    assert lines.count(message) == 1 and "Retry" in lines, lines


@browser.browser_test
@pytest.mark.parametrize("app,tool", [("entity", "catalog_get"), ("lineage", "catalog_where_used")])
def test_an_unknown_id_is_one_message(base, app, tool):
    message = "nope" if app == "entity" else "not in the catalog"
    lines = show(host(base, app, tool, {"id": "nope"}), f"{app}-unknown",
                 actions=[{"wait": message}])["texts"]
    assert not {"DEPENDS ON", "PROVENANCE", "Show lineage"} & set(lines), lines
    assert len([line for line in lines if "in the catalog" in line or "Could not" in line]) == 1, lines


@browser.browser_test
def test_nothing_is_wider_than_a_narrow_frame(sql, base):
    for app, tool, args in (("sync", "catalog_stats", {}),
                            ("entity", "catalog_get", {"id": sql.id_of("ZSDC01")}),
                            ("lineage", "catalog_where_used", {"id": sql.id_of("0CURRENCY")}),
                            ("search", "catalog_search", {"query": "price"})):
        lines = show(host(base, app, tool, args), f"{app}-360", viewport=(360, 800))["texts"]
        assert size(lines)[0] <= 360, (app, size(lines))


@browser.browser_test
def test_the_height_given_by_the_host_is_respected(sql, base):
    url = host(base, "entity", "catalog_get", {"id": sql.id_of("ZSDC01")}, maxHeight=400)
    lines = show(url, "entity-max-height")["texts"]
    assert size(lines)[1] <= 400, size(lines)
