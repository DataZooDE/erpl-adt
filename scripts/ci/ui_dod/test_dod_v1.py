"""DoD of V1: what the sidebar shows equals SQL (L1 payload, L3 browser).

The browser test needs `make ui-dod-browser` and a built dist/web (`npm run build`).
"""

import os
from pathlib import Path

import browser
import devserve

DOMAINS = ("ABAP", "DDIC", "CDS", "BW")


def test_sidebar_tools_equal_sql(sql, mcp):
    types = mcp.tool("catalog_object_types", {})["types"]
    got = [(d, sum(t["count"] for t in types if t["domain"] == d)) for d in DOMAINS]
    assert got == [(r["domain"], r["n"]) for r in sql("v1_domain_counts")]

    [footer] = sql("v1_footer")
    stats = mcp.tool("catalog_stats", {})
    assert (stats["entity_count"], stats["schema_version"], stats["cache_synced_at"][11:16],
            stats["cache_last_run"]["status"]) == (
        footer["entity_count"], footer["schema_version"], footer["synced"], footer["last_status"])


@browser.browser_test
def test_sidebar_in_the_browser_equals_sql(sql, mcp):
    [footer] = sql("v1_footer")
    want = ["erpl-adt catalog", "NAVIGATE", "Discover", str(footer["entity_count"]),
            "Sync status", "Export", "DOMAINS"]
    for row in sql("v1_domain_counts"):
        want += [row["domain"], str(row["n"])]
    want.append(f"A4H · schema v{footer['schema_version']} · synced {footer['synced']} UTC")

    with devserve.serving(mcp.base_url) as url:
        lines = browser.text(browser.app_url(url), selector="erpl-sidebar",
                             actions=[{"wait": "schema v"}])
        shots = os.environ.get("UI_SHOTS_DIR")
        if shots:
            browser.screenshot(browser.app_url(url, "/?domain=BW"),
                               Path(shots) / "discover-empty.png",
                               actions=[{"wait": "schema v"}])
    assert lines == want
