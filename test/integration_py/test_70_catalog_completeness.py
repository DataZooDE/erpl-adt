"""What the catalog and the DDIC readers could not read must not look absent.

Follow-up of GitHub issue #133: "could not tell" was reported as "gone", "empty"
or "done". The worst case was `catalog sync`, which deleted stored entities with
their curated values after a failed read and ended with "ok".

The truth is the live system. Failures are injected with a proxy in front of it
that answers HTTP 500 for one object and forwards everything else.
"""

import json

import pytest

from test_25_mcp_smoke import mcp_call, tool_error

pytestmark = pytest.mark.catalog

SID = "A4H"
# Two small delivered packages with tables, a CDS view and a function group.
PACKAGE = "S_CBE_CLG_COMMON"
OTHER = "SABP_UNIT_CORE_MISC"


def listing_of(package):
    return f"nodestructure?parent_type=DEVC/K&parent_name={package}&"


def entities(cli, db):
    """id -> search hit of every entity in the DuckDB file."""
    hits = cli.run_ok("catalog", "search", db, "*", "--max", "1000")
    return {hit["id"]: hit for hit in hits}


def catalog_tool(cli, db, tool, **arguments):
    answer, = mcp_call(cli, [(tool, arguments)], flags=("--catalog-db", str(db)))
    assert tool_error(answer) is None, answer
    return json.loads(answer["result"]["content"][0]["text"])


class TestSyncKeepsWhatItCouldNotRead:
    @pytest.fixture
    def synced(self, cli, tmp_path):
        """A DuckDB file with both packages, and one curated entity of PACKAGE."""
        db = tmp_path / "catalog.duckdb"
        data = cli.run_ok("catalog", "sync", db, "--sid", SID,
                          "--package", f"{PACKAGE},{OTHER}")
        assert data["status"] == "ok", data
        table = next(e for e in entities(cli, db).values()
                     if e["object_type"].startswith("TABL") and
                     catalog_tool(cli, db, "catalog_get", id=e["id"])
                     .get("package_or_infoarea") == PACKAGE)
        cli.run_ok("catalog", "annotate", db, "--id", table["id"],
                   "--definition", "curated by a person")
        return db, table

    def test_package_that_cannot_be_listed(self, cli, cli_without_routes, synced):
        db, table = synced
        before = entities(cli, db)
        with cli_without_routes(failing=[listing_of(PACKAGE)]) as runner:
            result = runner.run("catalog", "sync", db, "--sid", SID,
                                "--package", f"{PACKAGE},{OTHER}")
        assert result.returncode == 0, result.stderr
        data = json.loads(result.stdout)
        assert entities(cli, db).keys() == before.keys()
        curated = catalog_tool(cli, db, "catalog_get", id=table["id"])
        assert curated["biz_definition"] == "curated by a person"
        assert data["removed"] == 0
        assert data["status"] == "partial"
        assert data["incomplete_scopes"] == [f"package:{PACKAGE}"]
        assert any(PACKAGE in warning and "500" in warning for warning in data["warnings"])

        # The next good run repairs the state, without starting over.
        data = cli.run_ok("catalog", "sync", db, "--sid", SID, "--package",
                          f"{PACKAGE},{OTHER}", "--resume")
        assert data["status"] == "ok"
        assert entities(cli, db).keys() == before.keys()

    def test_table_that_cannot_be_read(self, cli, cli_without_routes, synced):
        db, table = synced
        before = catalog_tool(cli, db, "catalog_get", id=table["id"])
        assert before["fields"]
        with cli_without_routes(failing=[f"GET /sap/bc/adt/ddic/tables/{table['technical_name']}"
                                         ]) as runner:
            data = runner.run_ok("catalog", "sync", db, "--sid", SID, "--package", PACKAGE)
        after = catalog_tool(cli, db, "catalog_get", id=table["id"])
        assert after["fields"] == before["fields"]
        assert data["status"] == "partial"
        assert any(table["technical_name"] in warning for warning in data["warnings"])

    def test_human_output_says_so(self, cli, cli_without_routes, synced):
        db, _ = synced
        with cli_without_routes(failing=[listing_of(PACKAGE)]) as runner:
            result = runner.run_no_json("catalog", "sync", db, "--sid", SID, "--package", PACKAGE)
        assert "Sync partial" in result.stdout
        assert f"package:{PACKAGE}" in result.stdout
        assert "Warning:" in result.stderr

    def test_sub_package(self, cli, cli_without_routes, tmp_path):
        """The parent's own objects are read although one child fails."""
        parent = "S_APPL_OBJECT"
        tree = cli.run_ok("package", "tree", parent)
        child = next(e["package"] for e in tree if e["package"] != parent)
        db = tmp_path / "catalog.duckdb"
        with cli_without_routes(failing=[listing_of(child)]) as runner:
            data = runner.run_ok("catalog", "sync", db, "--sid", SID, "--package", parent)
        assert data["status"] == "partial"
        assert any(child in warning for warning in data["warnings"])
        names = {e["technical_name"] for e in entities(cli, db).values()}
        for entry in tree:
            if entry["package"] == parent:
                assert entry["object_name"] in names


class TestEmptyOrMissingPackage:
    """SAP sends the same empty answer for both, so a failed check proves neither."""

    def test_list(self, cli_without_routes, empty_package):
        # The proxy serves no package resource (7.40), so the search decides.
        with cli_without_routes(failing=["informationsystem/search"]) as runner:
            result = runner.run("package", "list", empty_package)
        assert result.returncode == 99, result.stdout
        error = json.loads(result.stderr)["error"]
        assert "empty or does not exist" in error["message"]

    def test_verified_empty_is_still_empty(self, cli_740, empty_package):
        assert cli_740.run_ok("package", "list", empty_package) == []
