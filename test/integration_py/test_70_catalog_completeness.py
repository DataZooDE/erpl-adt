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


def outcome(result):
    """(exit code, stdout, stderr). Assert on these: pytest prints the values of
    a failed assertion, and the CompletedProcess holds the password."""
    return result.returncode, result.stdout, result.stderr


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
            code, out, err = outcome(runner.run(
                "catalog", "sync", db, "--sid", SID, "--package", f"{PACKAGE},{OTHER}"))
        assert code == 0, err
        data = json.loads(out)
        assert entities(cli, db).keys() == before.keys()
        curated = catalog_tool(cli, db, "catalog_get", id=table["id"])
        assert curated["biz_definition"] == "curated by a person"
        assert data["removed"] == 0
        assert data["status"] == "partial"
        assert data["incomplete_scopes"] == [f"package:{PACKAGE}"]
        assert any(PACKAGE in warning and "500" in warning for warning in data["warnings"])

        # The cache must not look fresher than the last complete sync.
        runs = catalog_tool(cli, db, "catalog_sync_status")
        assert [run["status"] for run in runs["runs"]] == ["partial", "ok"]
        assert runs["runs"][0]["incomplete_scopes"] == [f"package:{PACKAGE}"]
        assert runs["cache_last_run"]["status"] == "partial"
        assert runs["cache_synced_at"] == runs["runs"][1]["finished_at"]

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
            code, out, err = outcome(runner.run_no_json(
                "catalog", "sync", db, "--sid", SID, "--package", PACKAGE))
        # The only requested scope could not be listed: the run failed (exit 1).
        assert code == 1
        assert "Sync failed" in out
        assert f"package:{PACKAGE}" in out
        assert "Warning:" in err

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
            code, out, err = outcome(runner.run("package", "list", empty_package))
        assert code == 99, out
        error = json.loads(err)["error"]
        assert "empty or does not exist" in error["message"]

    def test_verified_empty_is_still_empty(self, cli_740, empty_package):
        assert cli_740.run_ok("package", "list", empty_package) == []


class TestFunctionModuleParameters:
    """Every parameter of every function module, against the dictionary (FUPARAREF)."""

    # package -> why it is here
    PACKAGES = {
        "/AIF/IDOC": "namespaced types, a comment behind the final period",
        "/AIF/RFC": "namespaced types",
        "SBRF_EXAMPLES": "REF TO",
        "SEUN": "untyped parameters and tables",
        "SAI_ESI_BROWSER": "types of classes (cl=>ty)",
    }
    KINDS = {"I": "importing", "E": "exporting", "C": "changing", "T": "tables"}

    @staticmethod
    def used_type(text):
        """The type a parameter uses. ADT writes an untyped one as ANY or a table."""
        used = text.replace("REF TO ", "").split("=>")[0].split("-")[0]
        return "" if used in ("ANY", "TABLE", "STANDARD TABLE") else used

    @pytest.mark.parametrize("package", PACKAGES)
    def test_match_the_dictionary(self, cli, hana, package):
        rows = hana.query(
            "SELECT E.FUNCNAME, F.PARAMETER, F.PARAMTYPE, F.STRUCTURE "
            f"FROM {hana.table('TADIR')} D JOIN {hana.table('ENLFDIR')} E ON E.AREA = D.OBJ_NAME "
            f"LEFT JOIN {hana.table('FUPARAREF')} F ON F.FUNCNAME = E.FUNCNAME "
            "AND F.R3STATE = 'A' AND F.PARAMTYPE <> 'X' WHERE D.PGMID = 'R3TR' "
            f"AND D.OBJECT = 'FUGR' AND D.DELFLAG = '' AND D.DEVCLASS = '{package}'")
        assert rows, f"{package} has no function modules here: pick another package"
        want = {row[0]: set() for row in rows}
        for name, parameter, kind, structure in rows:
            if kind in self.KINDS:
                want[name].add((parameter, self.KINDS[kind], self.used_type(structure)))

        data = cli.run_ok("catalog", "build", "--sid", SID, "--package", package,
                          "--max-depth", "1")
        modules = {e["id"]: e["technical_name"] for e in data["entities"]
                   if e["object_type"] == "FUGR/FF"}
        got = {name: set() for name in modules.values()}
        for field in data["fields"]:
            if field["entity_id"] in modules:
                got[modules[field["entity_id"]]].add(
                    (field["name"], field["role"], self.used_type(field.get("data_type", ""))))
        assert got == want
        assert not [w for w in data["warnings"] if w.startswith("function ")]

    def test_a_built_in_type_is_no_catalog_entity(self, cli):
        data = cli.run_ok("catalog", "build", "--sid", SID, "--package", "SEUN",
                          "--max-depth", "1")
        names = {e["technical_name"] for e in data["entities"]}
        assert not names & {"ANY", "STANDARD", "TABLE", "REF", "I", "C", "STRING"}


class TestBuildSaysWhatIsMissing:
    """The warning must not depend on the output format."""

    @pytest.mark.parametrize("output", ["table", "json", "openmetadata", "mermaid"])
    def test_every_format(self, cli_without_routes, output):
        with cli_without_routes(failing=[listing_of(PACKAGE)]) as runner:
            code, out, err = outcome(runner.run(
                "catalog", "build", "--sid", SID, "--package", PACKAGE, "--format", output))
        assert code == 0, err
        assert "HTTP 500" in out
        if output in ("openmetadata", "mermaid"):
            assert "Warning:" in err

    def test_mcp_export(self, cli_without_routes):
        with cli_without_routes(failing=[listing_of(PACKAGE)]) as runner:
            answers = mcp_call(runner, [
                ("catalog_export", {"sid": SID, "package": PACKAGE, "format": output})
                for output in ("json", "openmetadata", "mermaid")])
        for answer in answers:
            assert tool_error(answer) is None, answer
            assert answer["result"]["structuredContent"]["warnings"]

    def test_raw_source(self, cli, cli_without_routes):
        build = ("catalog", "build", "--sid", SID, "--package", PACKAGE, "--include-raw-source")
        data = cli.run_ok(*build)
        assert not [w for w in data["warnings"] if w.startswith("raw source")]
        table = next(e for e in data["entities"]
                     if e["object_type"].startswith("TABL") and e.get("raw_source"))
        # Only the read of the raw source uses the lower case path from the tree.
        path = f"GET /sap/bc/adt/ddic/tables/{table['technical_name'].lower()}/source/main"
        with cli_without_routes(failing=[path]) as runner:
            data = runner.run_ok(*build)
        assert [w for w in data["warnings"]
                if w.startswith("raw source") and table["technical_name"] in w]


class TestAnnotate:
    def test_a_value_that_is_not_written_fails(self, cli, tmp_path):
        db = tmp_path / "catalog.duckdb"
        cli.run_ok("catalog", "sync", db, "--sid", SID, "--package", PACKAGE)
        entity = next(iter(entities(cli, db)))
        # A Latin-1 argument, as an old terminal passes it.
        latin1 = b"Gr\xf6\xdfe".decode("utf-8", "surrogateescape")
        code, out, err = outcome(cli.run(
            "catalog", "annotate", db, "--id", entity, "--definition", latin1))
        assert code == 99
        assert len(json.loads(out)["write_errors"]) == 1


class TestCdsStructure:
    """Elements and associations of CDS definitions, against the dictionary."""

    # package -> why it is here
    PACKAGES = {
        "/AIF/MONITORING_CDS": "namespaced targets, table functions",
        "S_CLG_MODEL": "abstract and custom entities",
        "S_EAI_MODEL": "projections with redirected associations",
        "/DMO/FLIGHT_HIERARCHY_RO": "a hierarchy",
    }

    @pytest.mark.parametrize("package", PACKAGES)
    def test_matches_the_dictionary(self, cli, hana, package):
        definitions = dict(hana.query(
            f"SELECT P.DDLNAME, P.OBJECTNAME FROM {hana.table('TADIR')} D "
            f"JOIN {hana.table('DDLDEPENDENCY')} P ON P.DDLNAME = D.OBJ_NAME AND P.STATE = 'A' "
            f"AND P.OBJECTTYPE = 'STOB' JOIN {hana.table('DDDDLSRC')} S ON S.DDLNAME = P.DDLNAME "
            # E and X extend another definition, which lists their elements too.
            "AND S.AS4LOCAL = 'A' AND S.SOURCE_TYPE NOT IN ('E', 'X') "
            f"WHERE D.OBJECT = 'DDLS' AND D.DELFLAG = '' AND D.DEVCLASS = '{package}'"))
        assert definitions, f"{package} has no CDS here: pick another package"
        names = ", ".join(f"'{name}'" for name in definitions.values())
        elements, associations = {}, {}
        for entity, name in hana.query(
                f"SELECT STRUCOBJN, FIELDNAME FROM {hana.table('DD03ND')} "
                f"WHERE AS4LOCAL = 'A' AND STRUCOBJN IN ({names})"):
            elements.setdefault(entity, set()).add(name)
        for entity, alias, target in hana.query(
                "SELECT ENTITY_NAME, ASSOC_NAME, ASSOC_TARGET "
                f"FROM {hana.table('DDCDS_ASSOC_DEF')} "
                f"WHERE AS4LOCAL = 'A' AND UNION_NUMBER <= 1 AND ENTITY_NAME IN ({names})"):
            associations.setdefault(entity, set()).add((alias, target))

        data = cli.run_ok("catalog", "build", "--sid", SID, "--package", package,
                          "--max-depth", "1")
        assert not [w for w in data["warnings"] if w.startswith("cds ")]
        by_id = {e["id"]: e["technical_name"].upper() for e in data["entities"]}
        ids = {e["technical_name"]: e["id"] for e in data["entities"]
               if e["object_type"] == "DDLS/DF"}
        wrong = {}
        for ddl, entity in definitions.items():
            fields = {f["name"].upper() for f in data["fields"] if f["entity_id"] == ids[ddl]}
            targets = {by_id[e["to_id"]] for e in data["edges"]
                       if e["from_id"] == ids[ddl] and e["kind"] == "association"}
            # The dictionary hides the client element of a table function.
            invented = fields - elements.get(entity, set()) - {"CLIENT", "MANDT", "CLNT"}
            missing = elements.get(entity, set()) - fields
            lost = {t for _, t in associations.get(entity, set())} - targets
            if invented or missing or lost:
                wrong[ddl] = (invented, missing, lost)
        assert not wrong


class TestFixedValues:
    def test_ddic_table_and_mcp_list_the_allowed_values(self, cli, hana):
        want = {row[0] for row in hana.query(
            f"SELECT V.DOMVALUE_L FROM {hana.table('DD04L')} E JOIN {hana.table('DD07L')} V "
            "ON V.DOMNAME = E.DOMNAME AND V.AS4LOCAL = 'A' "
            "WHERE E.ROLLNAME = 'TABCLASS' AND E.AS4LOCAL = 'A'")}
        assert want
        table = cli.run_ok("ddic", "table", "DD02L")
        answer, = mcp_call(cli, [("adt_read_table", {"table_name": "DD02L"})])
        for data in (table, answer["result"]["structuredContent"]):
            field = next(f for f in data["fields"] if f["name"].upper() == "TABCLASS")
            assert {value["low"] for value in field["fixed_values"]} == want


class TestSyncRemovesOnlyWhatIsGone:
    """What one sync does not read must survive what another one stored."""

    INFOAREA = "0BW"  # delivered, small, its InfoProviders lie two levels below

    @staticmethod
    def fields(cli, db):
        """(entity id, field name) -> its details, of every entity in the file."""
        ids = list(entities(cli, db))
        answers = mcp_call(cli, [("catalog_get", {"id": i}) for i in ids],
                           flags=("--catalog-db", str(db)))
        found = {}
        for answer in answers:
            assert tool_error(answer) is None
            entity = answer["result"]["structuredContent"]
            for field in entity["fields"]:
                found[entity["id"], field["name"]] = field
        return found

    @pytest.fixture
    def packages(self, cli):
        """An own local package with a sub-package that holds two programs."""
        parent, child = "$ZT133F", "$ZT133F_SUB"
        programs = ("ZT133F_KEPT", "ZT133F_GONE")
        uris = [f"/sap/bc/adt/programs/programs/{p.lower()}" for p in programs]
        uris += [f"/sap/bc/adt/packages/{p.lower()}" for p in (child, parent)]

        def create(kind, name, package):
            cli.run_ok("object", "create", "--type", kind, "--name", name, "--package", package,
                       "--description", "erpl-adt test 133", "--responsible", cli.user)
        try:
            create("DEVC/K", parent, "$TMP")
            create("DEVC/K", child, parent)
            for program in programs:
                create("PROG/P", program, child)
            yield parent, uris[1]
        finally:
            for uri in uris:
                cli.run("object", "delete", uri)

    def test_object_deleted_from_a_sub_package(self, cli, packages, tmp_path):
        parent, uri = packages
        db = tmp_path / "catalog.duckdb"

        def sync(*flags):
            return cli.run_ok("catalog", "sync", db, "--sid", SID, "--package", parent, *flags)

        def names():
            return {e["technical_name"] for e in entities(cli, db).values()}

        assert sync()["added"] == 2
        data = sync("--max-depth", "1")
        assert (data["status"], data["removed"]) == ("ok", 0)
        assert names() == {"ZT133F_KEPT", "ZT133F_GONE"}

        cli.run_ok("object", "delete", uri)
        data = sync()
        assert (data["added"], data["changed"], data["unchanged"], data["removed"]) == (0, 0, 1, 1)
        assert names() == {"ZT133F_KEPT"}

    def test_without_resolve_ddic_types_after_with(self, cli, tmp_path):
        db = tmp_path / "catalog.duckdb"
        sync = ("catalog", "sync", db, "--sid", SID, "--package", OTHER)
        assert cli.run_ok(*sync, "--resolve-ddic-types")["status"] == "ok"
        before = self.fields(cli, db)
        assert [f for f in before.values() if f.get("length")]
        data = cli.run_ok(*sync)
        assert (data["status"], data["removed"], data["added"]) == ("ok", 0, 0)
        assert self.fields(cli, db) == before

    def test_infoarea(self, cli, tmp_path):
        db = tmp_path / "catalog.duckdb"
        sync = ("catalog", "sync", db, "--sid", SID, "--infoarea", self.INFOAREA)
        first = outcome(cli.run(*sync))
        if first[0] != 0:
            pytest.skip("BW is not active on this system: " + first[2][:200])
        stored = entities(cli, db).keys()
        before = self.fields(cli, db)
        assert stored and before

        for flags in ((), ("--max-depth", "1"), ()):
            data = cli.run_ok(*sync, *flags)
            assert (data["status"], data["removed"], data["added"]) == ("ok", 0, 0), flags
            assert entities(cli, db).keys() == stored, flags
            assert self.fields(cli, db) == before, flags

    def test_resume_after_a_complete_run_reads_again(self, cli, cli_without_routes, tmp_path):
        db = tmp_path / "catalog.duckdb"
        sync = ("catalog", "sync", db, "--sid", SID, "--package", PACKAGE)
        cli.run_ok(*sync)
        with cli_without_routes() as runner:
            code, out, err = outcome(runner.run(*sync, "--resume"))
            requests = list(runner.proxied)
        assert code == 0, err
        assert "Nothing to resume" in err
        assert json.loads(out)["unchanged"] > 0
        assert any("nodestructure" in path for _, path in requests)

        # An open scope is only continued with the same options.
        with cli_without_routes(failing=[listing_of(PACKAGE)]) as runner:
            # Nothing at all was read, so the run failed; its scope stays open.
            assert runner.run_exit(*sync, exit_code=1)["status"] == "failed"
        code, out, err = outcome(cli.run(*sync, "--resume", "--max-depth", "1"))
        assert code == 2, out
        assert "--max-depth" in json.loads(err)["error"]["message"]
