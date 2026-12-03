"""BW readers, exports and query lineage tell what SAP really has.

Regression tests for GitHub issue #133 (follow-up audit, package E). Before:
an active ADSO read as an object without fields, every InfoProvider that is no
ADSO was exported as a CUBE, an infoarea export held the first 500 objects of
the whole system, "greater than 60" in a query became "= 60", and the warnings
about all of it were missing from diagrams and tables.

TRFN and DTPA have no test here: a NetWeaver based BW (SAP_BW 7.5x, the trial)
serves neither document, whatever the name.
"""

import json
import os
import uuid

import pytest

from test_25_mcp_smoke import mcp_call

pytestmark = pytest.mark.bw

# The shape Eclipse sends: an InfoObject based key, a plain key and a key figure.
ADSO_XML = """<?xml version="1.0" encoding="utf-8"?>
<adso:dataStore schemaVersion="" name="{name}" activateData="true" writeChangelog="true"
 xmlns:adso="http://www.sap.com/bw/modeling/adso.ecore"
 xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance"
 xmlns:BwCore="http://www.sap.com/bw/modeling/BwCore.ecore"
 xmlns:adtcore="http://www.sap.com/adt/core"><endUserTexts label="erpl-adt field test"/>
<tlogoProperties adtcore:name="{name}" adtcore:type="ADSO" adtcore:masterLanguage="EN"
 adtcore:responsible="DEVELOPER"><adtcore:packageRef adtcore:name="$TMP"/>
<infoArea>NODESNOTCONNECTED</infoArea></tlogoProperties>
<element xsi:type="adso:AdsoElement" name="0CALDAY" infoObjectName="0CALDAY"
 sidDeterminationMode="S" dimension="#///GROUP1">
<inlineType globalElementName="/BI0/OICALDAY"/></element>
<element xsi:type="adso:AdsoElement" name="DOCNO" dimension="#///GROUP1"
 aggregationBehavior="NONE"><inlineType name="CHAR" length="10"/>
<localProperties xsi:type="BwCore:LocalCharacteristicProperties">
<descriptions label="Document number"/></localProperties></element>
<element xsi:type="adso:AdsoElement" name="QTY" dimension="#///GROUP1"
 aggregationBehavior="SUM"><inlineType name="DEC" precision="13" scale="3"/>
<localProperties xsi:type="BwCore:LocalKeyfigureProperties">
<descriptions label="Quantity pieces"/></localProperties></element>
<keyElement>#///0CALDAY</keyElement><keyElement>#///DOCNO</keyElement>
<dimension name="GROUP1"><descriptions label="Group 1"/></dimension></adso:dataStore>"""

QUERY = "0TCT_MC01_Q0201"       # delivered; restricted key figures with ranges
PROVIDER = "0TCT_MC01"          # its MultiProvider


def expect_exit(result, expected=0):
    """Check the exit code without a traceback: it would print the command line
    with the password."""
    if result.returncode != expected:
        pytest.fail(f"exit {result.returncode}, expected {expected}: "
                    f"{result.stdout[-500:]}{result.stderr[-1500:]}", pytrace=False)


@pytest.fixture(scope="module")
def active_adso(cli, bw_has_adso, tmp_path_factory):
    """A new ADSO with three fields, activated; deleted afterwards."""
    name = "ZT133" + uuid.uuid4().hex[:4].upper()
    folder = tmp_path_factory.mktemp("adso")
    payload = folder / "adso.xml"
    payload.write_text(ADSO_XML.format(name=name), encoding="utf-8")
    created = cli.run("bw", "create", "ADSO", name, "--package", "$TMP",
                      "--file", payload)
    expect_exit(created)
    try:
        activated = cli.run("bw", "activate", "ADSO", name)
        expect_exit(activated)
        yield name
    finally:
        session = str(folder / "session.json")
        lock = cli.run("bw", "lock", "ADSO", name, session_file=session)
        expect_exit(lock)
        deleted = cli.run("bw", "delete", "ADSO", name, "--lock-handle",
                          json.loads(lock.stdout)["lock_handle"], session_file=session)
        expect_exit(deleted)


class TestAdsoFields:

    FIELDS = [
        ("0CALDAY", "0CALDAY", "Calendar Day", "DATS", 8, 0, True),
        ("DOCNO", "", "Document number", "CHAR", 10, 0, True),
        ("QTY", "", "Quantity pieces", "DEC", 13, 3, False),
    ]

    def check(self, data, name):
        assert (data["name"], data["description"], data["package"]) == (
            name, "erpl-adt field test", "$TMP")
        assert [(f["name"], f["info_object"], f["description"], f["data_type"],
                 f["length"], f["decimals"], f["key"])
                for f in data["fields"]] == self.FIELDS
        assert data["warnings"] == []

    def test_cli(self, cli, active_adso):
        self.check(cli.run_ok("bw", "read-adso", active_adso), active_adso)

    def test_mcp(self, cli, active_adso):
        [answer] = mcp_call(cli, [("bw_read_adso", {"name": active_adso})])
        self.check(json.loads(answer["result"]["content"][0]["text"]), active_adso)

    def test_export(self, cli, active_adso):
        data = cli.run_ok("bw", "export-cube", active_adso)
        provider = data["objects"][0]
        assert provider["type"] == "ADSO"
        assert [f["name"] for f in provider["fields"]] == [f[0] for f in self.FIELDS]


class TestQueryRestrictions:

    @pytest.fixture(scope="class")
    def formulas(self, cli, bw_available):
        data = cli.run_ok("bw", "read-query", QUERY)
        return {r["name"]: r["attributes"].get("formula") for r in data["references"]}

    @pytest.mark.parametrize("name, condition", [
        ("0TCT_MC01_RK210", "0TCTRTIMEC <= 5"),
        ("0TCT_MC01_RK212", "0TCTRTIMEC BETWEEN 11 AND 60"),
        ("0TCT_MC01_RK213", "0TCTRTIMEC > 60"),
    ])
    def test_operator_survives(self, formulas, name, condition):
        assert formulas[name].endswith(" WHERE " + condition)


class TestExportTruth:

    def test_provider_has_its_real_type_and_fields(self, cli, bw_available):
        data = cli.run_ok("bw", "export-cube", PROVIDER, "--no-elem-edges")
        provider = data["objects"][0]
        assert (provider["name"], provider["type"]) == (PROVIDER, "MPRO")
        assert provider["fields"]
        assert len(data["objects"]) > 1, "consuming queries are missing"

    def test_provider_that_does_not_exist(self, cli, bw_available):
        result = cli.run("bw", "export-cube", "ZNONSENSE9")
        expect_exit(result, 2)

    def test_infoarea_holds_only_its_own_queries(self, cli, bw_available):
        data = cli.run_ok("bw", "export-area", "0D_NW_DEMO")
        providers = {o["name"] for o in data["objects"] if o["type"] in ("CUBE", "MPRO")}
        queries = {o["name"] for o in data["objects"] if o["type"] == "ELEM"}
        assert "0D_NW_C01" in providers
        assert queries
        linked = {e["to"] for e in data["dataflow"]["edges"] if e["from"] in providers}
        assert queries <= linked

    def test_infoarea_without_content_says_what_that_means(self, cli, bw_available):
        data = cli.run_ok("bw", "export-area", "ZNONSENSE9")
        assert data["objects"] == []
        assert "does not exist" in data["warnings"][0]


class TestWarningsInEveryFormat:
    """One failed read (where-used list, variables) must show in all formats."""

    @pytest.mark.parametrize("flags", [("--mermaid",), (), ("--shape", "openmetadata")])
    def test_export(self, cli_without_routes, bw_available, flags):
        with cli_without_routes("/sap/bw/modeling/repo/is/xref") as partial:
            args = ("bw", "export-cube", PROVIDER, "--no-elem-edges", *flags)
            text = partial.run_no_json(*args)
            data = partial.run(*args)
        for result in (text, data):
            expect_exit(result)
            messages = result.stderr
            assert f"Warning: xref MPRO {PROVIDER}" in messages
        diagram = text.stdout
        if "--mermaid" in flags:
            assert f"\n%% warning: xref MPRO {PROVIDER}" in diagram
        else:
            answer = json.loads(data.stdout)
            assert answer["warnings"]

    @pytest.mark.parametrize("fmt", ["mermaid", "table"])
    def test_query(self, cli_without_routes, bw_available, fmt):
        with cli_without_routes("/sap/bw/modeling/variable") as partial:
            result = partial.run_no_json("bw", "read-query", "0D_FC_NW_C01_Q0007",
                                         "--format", fmt)
        expect_exit(result)
        output, messages = result.stdout, result.stderr
        assert "Warning: Failed to resolve VARIABLE" in messages
        assert ("%% warning: Failed to resolve VARIABLE" in output) == (fmt == "mermaid")

    def test_upstream_search_that_fails_is_not_complete(self, cli_without_routes, bw_available):
        with cli_without_routes("/sap/bw/modeling/repo/is/bwsearch") as partial:
            result = partial.run("bw", "read-query", "0D_FC_NW_C01_Q0007",
                                 "--upstream=auto", "--json-shape=truth")
        expect_exit(result)
        answer = json.loads(result.stdout)
        assert answer["resolution"]["complete"] is False


class TestOutDir:

    def test_namespaced_name_and_requested_shape(self, cli, bw_available, tmp_path):
        result = cli.run_no_json("bw", "export-area", "/BIC/ZNOPE", "--shape", "openmetadata",
                                 "--out-dir", tmp_path)
        expect_exit(result)
        assert sorted(os.listdir(tmp_path)) == [
            "_BIC_ZNOPE_dataflow.mmd", "_BIC_ZNOPE_openmetadata.json"]
        data = json.loads((tmp_path / "_BIC_ZNOPE_openmetadata.json").read_text())
        assert data["serviceType"] == "SapBw"

    @pytest.mark.skipif(not os.path.exists("/dev/full"), reason="needs /dev/full")
    def test_a_full_disk_is_an_error(self, cli, bw_available, tmp_path):
        (tmp_path / "ZNONSENSE9_catalog.json").symlink_to("/dev/full")
        result = cli.run("bw", "export-area", "ZNONSENSE9", "--out-dir", tmp_path)
        expect_exit(result, 99)
        messages = result.stderr
        assert "Cannot write to" in messages
