"""Self-test of the SQL DoD harness. Every expected value comes from SQL."""

import filecmp
import json
import urllib.error
import urllib.request

import pytest

import export_fixtures
import fake_bw_sap
import sqlq


def test_three_sync_runs(sql):
    runs = sql("sync_runs")  # newest first
    # The fake BW answers 404 for most InfoObject definitions.
    assert [r["status"] for r in runs] == ["partial", "partial", "partial"]
    first, second, third = reversed(runs)
    assert first["added"] > 0 and first["changed"] == 0 and first["unchanged"] == 0
    assert second["added"] == 0 and second["changed"] == 0 and second["unchanged"] > 0
    assert third["changed"] == 2
    assert third["unchanged"] == second["unchanged"] - third["changed"]
    assert [r["removed"] for r in runs] == [0, 0, 0]


def test_tool_matches_sql_entity_count(sql, mcp):
    assert mcp.tool("catalog_stats", {})["entity_count"] == sql("stats")[0]["entity_count"]


def test_stats_query_matches_tool(sql, mcp):
    got = mcp.tool("catalog_stats", {})
    for key, value in sql("stats")[0].items():
        assert got[key] == value, key


def test_id_of_and_name_of(sql, mcp):
    entity_id = sql.id_of("0D_FC_PRICE")
    assert mcp.tool("catalog_get", {"id": entity_id})["technical_name"] == "0D_FC_PRICE"
    assert sql.name_of(entity_id) == "0D_FC_PRICE"
    with pytest.raises(LookupError):
        sql.id_of("NO_SUCH_OBJECT")


def test_rpc_returns_the_result_object(mcp):
    names = [t["name"] for t in mcp.rpc("tools/list")["tools"]]
    assert "catalog_stats" in names


def test_parameters_are_quoted_literals():
    text = sqlq.render("SELECT $name AS a, $kinds AS b, $n AS c, $names AS d",
                       {"name": "x' OR '1'='1", "kinds": ["a", "b'"], "n": 5, "names": None})
    assert text == ("SELECT 'x'' OR ''1''=''1' AS a, ['a', 'b'''] AS b, 5 AS c, "
                    "NULL AS d")
    with pytest.raises(KeyError):
        sqlq.render("SELECT $missing", {})


def test_query_without_rows_is_empty(fixture_db):
    assert sqlq.run(fixture_db, "SELECT 1 AS x WHERE false") == []


def test_overrides_replace_and_remove_routes():
    path = "/modeling/iobj/0currency/"

    def fetch(overrides):
        server = fake_bw_sap.serve(overrides)
        try:
            url = f"http://127.0.0.1:{server.server_port}/sap/bw{path}a"
            with urllib.request.urlopen(url, timeout=10) as resp:
                return resp.read()
        except urllib.error.HTTPError as e:
            return e.code
        finally:
            server.shutdown()

    original = (fake_bw_sap.FIXTURES / "live_iobj_0CURRENCY.xml").read_bytes()
    assert fetch(None) == original
    assert fetch({path: b"<x/>"}) == b"<x/>"
    assert fetch({path: None}) == 404


def test_export_is_deterministic(pinned_db, erpl_binary, tmp_path):
    a, b = tmp_path / "a", tmp_path / "b"
    export_fixtures.export(erpl_binary, pinned_db, a)
    export_fixtures.export(erpl_binary, pinned_db, b)
    files = sorted(p.name for p in a.iterdir())
    assert files and files == sorted(p.name for p in b.iterdir())
    _, mismatch, errors = filecmp.cmpfiles(a, b, files, shallow=False)
    assert mismatch == [] and errors == []


def _without_picture(path):
    """A payload without what depends on the anofox_visualization version at hand."""
    data = json.loads(path.read_text())
    for call in data.get("calls", []):
        if call["tool"] in ("catalog_lineage_diagram", "catalog_field_lineage_diagram"):
            for key in ("svg", "renderer", "reason"):
                call.get("structuredContent", {}).pop(key, None)
    return data


def test_checked_in_fixtures_are_current(pinned_db, erpl_binary, tmp_path):
    export_fixtures.export(erpl_binary, pinned_db, tmp_path)
    for path in tmp_path.iterdir():
        checked_in = export_fixtures.FIXTURES_DIR / path.name
        assert checked_in.is_file() and _without_picture(checked_in) == _without_picture(path), (
            f"{checked_in} is stale: run `make ui-dod-fixtures`")


def test_payload_is_what_the_server_answers(sql, mcp, pinned_db, erpl_binary, tmp_path):
    """L1: the recorded catalog_stats equals both SQL and the recorded answers."""
    export_fixtures.export(erpl_binary, pinned_db, tmp_path, only=["stats"])
    payload = json.loads((tmp_path / "stats.payload.json").read_text())
    expected = json.loads((tmp_path / "stats.expected.json").read_text())
    stats = next(c for c in payload["calls"] if c["tool"] == "catalog_stats")["structuredContent"]
    for key, value in expected["stats"][0].items():
        assert stats[key] == value, key
