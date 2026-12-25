"""Findings of the hands-on testers, in the browser: search, leave guard, export, narrow layout.

The component details are in packages/erpl-adt-ui/test/components.
"""

import os
from pathlib import Path

import pytest

import browser
import devserve
import mcp_apps

TO_SEARCH = ({"wait": "GLOSSARY"}, {"focus": "input[type=search]"})


@pytest.fixture(scope="module")
def web(mcp, tmp_path_factory):
    """The web UI of the sources (UI_DOD_WEB_DIR: of another build) over the binary."""
    other = os.environ.get("UI_DOD_WEB_DIR")
    built = Path(other) if other else mcp_apps.build(tmp_path_factory.mktemp("usability")) / "dist" / "web"
    with devserve.serving(mcp.base_url, web_dir=built) as url:
        yield url


@browser.browser_test
def test_the_start_page_explains_the_catalog(sql, web):
    [system] = [r["system_sid"] for r in sql("v8_systems")]
    lines = browser.text(browser.app_url(web), actions=[{"wait": "GLOSSARY"}])
    text = " ".join(lines)
    assert f"objects from {system}" in text and "InfoArea ZFIXTURES" in text, lines
    assert "DataStore object (advanced)" in text, lines


@browser.browser_test
def test_a_search_says_types_and_explains_no_match(sql, web):
    top = sql("v2_search_top", name="0D_FC_PRICE")[0]
    lines = browser.text(browser.app_url(web), actions=[
        *TO_SEARCH, {"type": "0D_FC_PRICE"}, {"wait": top["display_name"]}])
    assert "IOBJ KYF" in lines, lines
    none = browser.text(browser.app_url(web), actions=[
        *TO_SEARCH, {"type": "qqqqzzzz"}, {"wait": "Nothing matches"}])
    text = " ".join(none)
    assert "Only what was synced is here" in text and "ZFIXTURES" in text, none


@browser.browser_test
def test_unsaved_curation_is_not_dropped_unasked(sql, web):
    route = browser.app_url(web, f"/curate/{sql.id_of('0D_FC_PRICE')}")
    edit = [{"wait": "Line of business"}, {"focus": "textarea"}, {"type": "kept text"}]
    asked = browser.text(route, actions=[*edit, {"click": "Sync status"}, {"wait": "Discard changes"}])
    assert "Keep editing" in asked and "kept text" in asked, asked
    stayed = browser.text(route, actions=[
        *edit, {"click": "Sync status"}, {"click": "Keep editing"}])
    assert "kept text" in stayed and "Discard changes" not in stayed, stayed
    left = browser.text(route, actions=[
        *edit, {"click": "Sync status"}, {"click": "Discard changes"}, {"wait": "Last run"}])
    assert "kept text" not in left, left


@browser.browser_test
def test_export_downloads_or_says_that_it_cannot(mcp, web):
    can = any(t["name"] == "catalog_export" for t in mcp.rpc("tools/list")["tools"])
    said = "Saved " if can else "cannot export"
    browser.text(browser.app_url(web, "/admin/feed"), actions=[
        {"wait": "ZFIXTURES"}, {"click": "Download"}, {"wait": said}])


@browser.browser_test
def test_a_narrow_window_folds_the_tree_away(sql, web):
    route = browser.app_url(web, f"/entity/{sql.id_of('ZSDC01')}")
    lines = browser.text(route, viewport=(700, 800), actions=[{"wait": "UNION U1"}])
    assert "Browse catalog" in lines, lines
    wide = browser.text(route, actions=[{"wait": "UNION U1"}])
    assert "Browse catalog" not in wide, wide
