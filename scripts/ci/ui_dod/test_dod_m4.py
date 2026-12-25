"""M4: the sync MCP app says what SQL says.

L1: the payloads of its tools. L3 (`make ui-dod-browser`): the built app in the scripted MCP Apps
host, against the real /mcp.
"""

import os
from pathlib import Path

import pytest

import browser
import devserve
import m34_apps

SHOTS = os.environ.get("UI_DOD_SHOTS")
STRIP = (("ENTITIES", "entity_count"), ("FIELDS", "field_count"), ("EDGES", "edge_count"),
         ("UNRESOLVED", "unresolved_edge_count"), ("CURATED", "curated_entity_count"))


@pytest.fixture(scope="module")
def apps(tmp_path_factory):
    return m34_apps.build(tmp_path_factory.mktemp("apps"))


def test_the_app_is_one_small_file(apps):
    m34_apps.check_single_file(apps / "sync.html")


def test_payloads_equal_sql(sql, mcp):
    stats = mcp.tool("catalog_stats", {})
    for key, value in sql("stats")[0].items():
        assert stats[key] == value, key
    runs = mcp.tool("catalog_sync_status", {})["runs"]
    assert [r["id"] for r in runs] == [r["id"] for r in sql("run_labels")]


@browser.browser_test
@pytest.mark.parametrize("tool", ["catalog_sync_status", "catalog_stats"])
def test_the_app_in_the_host_equals_sql(sql, mcp, apps, tool):
    labels = [r["label"] for r in sql("run_labels")]
    assert labels == ["2 changed · 57 unchanged", "59 unchanged", "59 added"]
    with devserve.serving(mcp.base_url, apps_dir=apps) as base:
        url = m34_apps.host_url(base, "sync", tool, {})
        if SHOTS:
            browser.screenshot(url, Path(SHOTS) / "app-sync.png", viewport=(760, 420))
        lines = browser.text(url, actions=[{"wait": labels[0]}])
    stats = sql("stats")[0]
    start = lines.index(STRIP[0][0])
    assert lines[start:start + 2 * len(STRIP)] == \
        [line for label, key in STRIP for line in (label, str(stats[key]))]
    assert [line for line in lines if line in labels] == labels
