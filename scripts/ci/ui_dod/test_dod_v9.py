"""V9, UC7: a steward curates 0D_FC_PRICE; SQL on the written catalog shows the annotation.

Every test writes to a copy of its own. The browser test needs `make ui-dod-browser`
and a built dist/web (`npm run build`).
"""

import os
from pathlib import Path

import browser
import devserve
import mcp_client
import sqlq

NAME = "0D_FC_PRICE"
UC7 = {"definition": "Price per base unit, averaged per calendar day (AV0)",
       "owner": "Sales Controlling", "lob": "Sales", "confidentiality": "Internal"}
CURATED = {"biz_definition": UC7["definition"], "biz_owner": UC7["owner"],
           "biz_lob": UC7["lob"], "biz_confidentiality": UC7["confidentiality"],
           "curated": True}


def test_annotate_writes_what_sql_reads_back(erpl_binary, fixture_db, sql):
    assert sql("v9_curated", name=NAME)[0]["curated"] is False
    with mcp_client.serve_copy(erpl_binary, fixture_db) as server:
        server.tool("catalog_annotate", {"id": sql.id_of(NAME), **UC7})
        counted = server.tool("catalog_stats", {})["curated_entity_count"]
        got = server.tool("catalog_get", {"id": sql.id_of(NAME)})
        server.stop()  # releases the file
        after = sqlq.Sql(server.db)
        assert after("v9_curated", name=NAME) == [CURATED]
        assert counted == after("v9_curated_count")[0]["n"] == 1
    assert {key: got[key] for key in CURATED if key != "curated"} == \
        {key: value for key, value in CURATED.items() if key != "curated"}


# Labels focus their control, so the form is filled as a user would.
FILL = [{"wait": "Line of business"},
        {"click": "Definition"}, {"type": UC7["definition"]},
        {"click": "Owner"}, {"type": UC7["owner"]},
        {"click": "Line of business"}, {"type": UC7["lob"]},
        {"click": "Confidentiality"}, {"type": UC7["confidentiality"]}, {"press": "Tab"},
        {"wait": "Unsaved changes"}]


@browser.browser_test
def test_curate_in_the_browser_shows_up_in_sql(erpl_binary, fixture_db, sql):
    route = f"/curate/{sql.id_of(NAME)}"
    with mcp_client.serve_copy(erpl_binary, fixture_db) as server:
        with devserve.serving(server.base_url) as url:
            page = browser.app_url(url, route)
            shots = os.environ.get("UI_SHOTS_DIR")
            if shots:  # before the save: the form holds unsaved input
                browser.screenshot(page, Path(shots) / "curate-0D_FC_PRICE-dirty.png", actions=FILL)
            # Saving leaves the form for the entity, so nothing of it is left on the page.
            assert browser.text(page, selector="erpl-curate",
                                actions=[*FILL, {"click": "Save"}]) == []
            # Opened again, the form says what was saved.
            lines = browser.text(page, selector="erpl-curate",
                                 actions=[{"wait": "Line of business"}])
        server.stop()
        [row] = sqlq.Sql(server.db)("v9_curated", name=NAME)
    assert row == CURATED
    assert [line for line in lines if line in UC7.values()] == list(UC7.values())
    assert "Unsaved changes" not in lines
