"""`ddic table` must return every column, on every release.

Regression tests for GitHub issue #133.

Old ECC systems have no `/sap/bc/adt/ddic/tables`; they serve transparent tables
under `/sap/bc/adt/ddic/structures`. The 404 of the missing route was reported as
"Table not found". Reproducing that showed a second fault on *every* release: the
DDL parser dropped columns with exit code 0 (fields of `include x;`, and types in
a `/NAMESPACE/`).

The truth is DD03L, read straight from the database. Each table is read directly
and through `cli_ecc`, a proxy in front of the live system that does not serve the
routes an old ECC lacks.
"""

import json

import pytest

from test_25_mcp_smoke import mcp_call, tool_error

pytestmark = pytest.mark.ddic

# name -> why it is here
TABLES = {
    "SFLIGHT": "plain fields, foreign keys",
    "TADIR": "plain fields, many foreign keys",
    "BUT000": "four includes, one with an `extend` clause",
    "SEOCLASSDF": "`key include`, includes between fields",
    "ADRC": "an include behind many fields",
    "WDR_ADP_CONST_MP": "`key group : include`",
    "SNWD_PD": "named and unnamed includes, value helps",
    "/BI0/ATCT_O4100": "every type in a namespace",
    "/AIF/CFUNC_RECI": "namespaced include",
    "SEPA_MANDATE": "two append structures, one of them made of includes",
    "/IWBEP/I_SBO_PR": "named includes `with suffix`",
}
GAPS = ("unresolved_includes", "unchecked_appends", "unparsed_statements")
STRUCTURE = "BAPIRET2"
BOGUS = "ZNONEXISTENT_TAB_99"


def ddic_columns(hana, name):
    """(column, is_key) in table order from DD03L.

    Without include markers, and without the subfields of a structured component
    (DEPTH), which are not columns.
    """
    rows = hana.query(
        f"SELECT FIELDNAME, KEYFLAG FROM {hana.table('DD03L')} "
        f"WHERE TABNAME = '{name}' AND AS4LOCAL = 'A' "
        "AND FIELDNAME NOT LIKE '.%' AND DEPTH = '00' ORDER BY POSITION")
    assert rows, f"{name} is not on this system: pick another table"
    return [(column, key == "X") for column, key in rows]


def columns(data):
    return [(f["name"].upper(), f["key_field"]) for f in data["fields"]]


class TestEveryColumn:
    @pytest.mark.parametrize("name", TABLES)
    def test_direct(self, cli, hana, name):
        data = cli.run_ok("ddic", "table", name)
        assert columns(data) == ddic_columns(hana, name), TABLES[name]
        assert data["resolved_via"] == "table_resource"
        assert not [gap for gap in GAPS if gap in data]

    @pytest.mark.parametrize("name", TABLES)
    def test_old_ecc(self, cli_ecc, hana, name):
        data = cli_ecc.run_ok("ddic", "table", name)
        assert columns(data) == ddic_columns(hana, name), TABLES[name]
        assert data["resolved_via"] == "structure_resource"
        assert data["name"] == name
        assert data["description"], "the DDL label is the description here"

    def test_old_ecc_answers_like_a_new_release(self, cli, cli_ecc):
        new = cli.run_ok("ddic", "table", "SFLIGHT")
        old = cli_ecc.run_ok("ddic", "table", "SFLIGHT")
        for field in new["fields"] + old["fields"]:
            assert field["abap_type"], field
        # It serves no domains: the allowed values are missing, and that is said.
        assert old["unresolved_domains"] and "unresolved_domains" not in new
        for field in new["fields"]:
            field.pop("fixed_values", None)
        assert old["fields"] == new["fields"]

    def test_structure(self, cli, hana):
        data = cli.run_ok("ddic", "table", STRUCTURE)
        assert columns(data) == ddic_columns(hana, STRUCTURE)
        assert data["resolved_via"] == "structure_resource"


class TestCorpus:
    """Tables picked by what makes them hard, not by name: whatever is installed."""

    KINDS = {
        "includes": "D.FIELDNAME = '.INCLUDE'",
        "suffixes": "D.FIELDNAME LIKE '.INCLU-_%' AND D.FIELDNAME NOT LIKE '.INCLU--%'",
        "appends": "D.FIELDNAME = '.INCLU--AP'",
        "namespaced fields": "D.FIELDNAME LIKE '/%'",
        "namespaced types": "D.ROLLNAME LIKE '/%'",
    }

    @pytest.mark.parametrize("kind", KINDS)
    @pytest.mark.parametrize("table_class", ["TRANSP", "INTTAB"])
    def test_columns_match_the_dictionary(self, cli, hana, kind, table_class):
        fields, header = hana.table("DD03L"), hana.table("DD02L")
        names = [row[0] for row in hana.query(
            f"SELECT DISTINCT D.TABNAME FROM {fields} D JOIN {header} H "
            "ON H.TABNAME = D.TABNAME AND H.AS4LOCAL = 'A' "
            f"WHERE D.AS4LOCAL = 'A' AND H.TABCLASS = '{table_class}' AND {self.KINDS[kind]} "
            "ORDER BY D.TABNAME DESC LIMIT 8")]
        assert names
        wrong = {}
        for name in names:
            data = cli.run_ok("ddic", "table", name)
            want = ddic_columns(hana, name)
            gaps = {gap: data[gap] for gap in GAPS if gap in data}
            if columns(data) != want or gaps:
                wrong[name] = (sorted(set(want) ^ set(columns(data)))[:6], gaps)
        assert not wrong


class TestWithoutTypeResolution:
    """--no-resolve-types sends no extra requests, and says what is missing."""

    def test_includes_are_named(self, cli):
        data = cli.run_ok("ddic", "table", "BUT000", "--no-resolve-types")
        assert data["unresolved_includes"] == [
            "BUS000_DAT", "BUS000_INT", "BUS000_DATA_CTRLR", "BUS000_SCR"]
        assert data["unchecked_appends"] == ["BUT000"]

    def test_human_output_says_so(self, cli):
        result = cli.run_no_json("ddic", "table", "BUT000", "--no-resolve-types")
        assert result.returncode == 0
        assert "BUS000_DAT" in result.stderr

    def test_no_extra_requests(self, cli_without_routes):
        with cli_without_routes() as runner:
            runner.run_ok("ddic", "table", "BUT000", "--no-resolve-types")
            reads = [path for _, path in runner.proxied if "/ddic/" in path]
        assert len(reads) == 2, reads


class TestNotFound:
    def test_direct(self, cli):
        result = cli.run("ddic", "table", BOGUS)
        assert result.returncode == 2
        assert BOGUS in result.stderr + result.stdout

    def test_old_ecc(self, cli_ecc):
        result = cli_ecc.run("ddic", "table", BOGUS)
        assert result.returncode == 2
        assert "not found" in (result.stderr + result.stdout).lower()

    def test_neither_route_is_not_a_missing_table(self, cli_without_routes):
        """SFLIGHT exists; a system that serves no DDIC route must not deny it."""
        with cli_without_routes("/sap/bc/adt/ddic/tables",
                                "/sap/bc/adt/ddic/structures") as runner:
            result = runner.run("ddic", "table", "SFLIGHT")
        assert result.returncode == 2
        error = json.loads(result.stderr or result.stdout)["error"]
        assert "does not offer" in error["message"], error
        assert "/sap/bc/adt/ddic/" in error["message"], error


class TestRaw:
    def test_namespaced_name(self, cli):
        result = cli.run("ddic", "table", "/BI0/ATCT_O4100", "--raw")
        assert result.returncode == 0, result.stderr
        assert "ATCT_O4100" in result.stdout

    def test_old_ecc(self, cli_ecc):
        result = cli_ecc.run("ddic", "table", "SFLIGHT", "--raw")
        assert result.returncode == 0, result.stderr
        assert "SFLIGHT" in result.stdout


class TestMcp:
    def test_direct_and_old_ecc(self, cli, cli_ecc, hana):
        for runner in (cli, cli_ecc):
            answers = mcp_call(runner, [
                ("adt_read_table", {"table_name": "BUT000"}),
                ("adt_read_table", {"table_name": STRUCTURE}),
            ])
            for name, answer in zip(("BUT000", STRUCTURE), answers):
                assert tool_error(answer) is None
                data = json.loads(answer["result"]["content"][0]["text"])
                assert columns(data) == ddic_columns(hana, name)
