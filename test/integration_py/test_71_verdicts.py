"""A verdict needs proof: "clean", "passed", "activated" and "none" (GitHub issue #133).

Every case here answered with success and exit code 0 although SAP had said
something else, or nothing readable at all. What SAP itself says is taken from the
live system; what a gateway in front of it says (an HTML page with HTTP 200) is
injected by `adt_proxy.py`.
"""

import contextlib
import json

import pytest

from adt_proxy import Sap740Proxy
from cli_runner import CliRunner
from test_25_mcp_smoke import mcp_call, tool_error

LOGON_PAGE = "<html><head><title>Logon</title></head><body>Please log on</body></html>"

CLASS = """CLASS {name} DEFINITION PUBLIC FINAL CREATE PUBLIC.
  PUBLIC SECTION.
    METHODS {method} IMPORTING a TYPE i RETURNING VALUE(r) TYPE i.
ENDCLASS.
CLASS {name} IMPLEMENTATION.
  METHOD {method}.
    r = a + 1.
  ENDMETHOD.
ENDCLASS.
"""
TEST_HEAD = """CLASS ltc DEFINITION FINAL FOR TESTING DURATION SHORT RISK LEVEL HARMLESS.
  PRIVATE SECTION.
    {extra}
    METHODS first FOR TESTING.
ENDCLASS.
CLASS ltc IMPLEMENTATION.
"""
TEST_OF_DEPENDENCY = TEST_HEAD.format(extra="") + """  METHOD first.
    cl_abap_unit_assert=>assert_equals( act = NEW zt133_vd( )->add( 1 ) exp = 2 ).
  ENDMETHOD.
ENDCLASS.
"""
TEST_WITH_SETUP = TEST_HEAD.format(extra="CLASS-METHODS class_setup.") + """  METHOD class_setup.
    cl_abap_unit_assert=>fail( msg = 'class_setup says no' ).
  ENDMETHOD.
  METHOD first.
  ENDMETHOD.
ENDCLASS.
"""


def error_of(runner, exit_code, *args):
    """Run a command that must fail with `exit_code`; return its error message."""
    result = runner.run(*args)
    code, stdout, stderr = result.returncode, result.stdout, result.stderr
    assert code == exit_code, stdout + stderr
    return json.loads(stderr)["error"]["message"]


@pytest.fixture
def proxied(sap_config, cli):
    """Factory: a CliRunner that reaches the live system through the proxy."""
    @contextlib.contextmanager
    def make(**options):
        with Sap740Proxy(sap_config["host"], sap_config["port"], **options) as proxy:
            yield CliRunner(binary_path=cli.binary, host="127.0.0.1", port=proxy.port,
                            user=sap_config["user"], password=sap_config["password"],
                            client=sap_config["client"])
    return make


@pytest.fixture(scope="module")
def classes(cli, tmp_path_factory):
    """ZT133_VD, ZT133_VT whose test calls a method ZT133_VD no longer has, and
    ZT133_VS whose class_setup fails."""
    tmp = tmp_path_factory.mktemp("verdicts")
    names = ("ZT133_VT", "ZT133_VS", "ZT133_VD")

    def write(name, text, *flags):
        path = tmp / "source.abap"
        path.write_text(text)
        cli.run_ok("source", "write", name, "--file", str(path), "--activate", *flags)

    for name in names:
        cli.run("object", "delete", f"/sap/bc/adt/oo/classes/{name.lower()}")
    try:
        for name in names:
            cli.run_ok("object", "create", "--type", "CLAS/OC", "--name", name,
                       "--package", "$TMP", "--description", "erpl-adt verdict test")
            write(name, CLASS.format(name=name.lower(), method="add"))
        write("ZT133_VT", TEST_OF_DEPENDENCY, "--section", "testclasses")
        write("ZT133_VS", TEST_WITH_SETUP, "--section", "testclasses")
        # SAP activates the changed class; its user is broken from then on.
        write("ZT133_VD", CLASS.format(name="zt133_vd", method="plus"))
        yield names
    finally:
        for name in names:
            cli.run("object", "delete", f"/sap/bc/adt/oo/classes/{name.lower()}")


class TestUnitTests:
    def test_class_that_does_not_compile_has_not_passed(self, cli, classes):
        data = cli.run_exit("test", "ZT133_VT", exit_code=7)
        assert data["all_passed"] is False
        assert "note" not in data, "'No test methods found' is not what happened"
        assert "has syntax errors" in data["alerts"][0]["title"]
        assert "ADD" in data["alerts"][0]["detail"]

        text = cli.run_no_json("test", "ZT133_VT").stdout
        assert "[FAIL]" in text and "has syntax errors" in text

    def test_failed_class_setup_is_not_a_skipped_class(self, cli, classes):
        data = cli.run_exit("test", "ZT133_VS", exit_code=7)
        assert data["total_skipped"] == 0
        assert "CLASS_SETUP" in data["classes"][0]["alerts"][0]["detail"]
        assert "class_setup says no" in cli.run_no_json("test", "ZT133_VS").stdout

    def test_a_source_uri_runs_the_tests_of_its_class(self, cli, classes):
        """It ended with HTTP 406, exit 99."""
        by_name = cli.run_exit("test", "ZT133_VS", exit_code=7)
        uri = "/sap/bc/adt/oo/classes/zt133_vs"
        for source in ("/source/main", "/includes/testclasses"):
            data = cli.run_exit("test", uri + source, exit_code=7)
            assert data["classes"][0]["name"] == by_name["classes"][0]["name"]

    def test_mcp_has_the_same_verdict(self, cli, classes):
        uri = "/sap/bc/adt/oo/classes/"
        answers = mcp_call(cli, [("adt_run_tests", {"uri": uri + "zt133_vt"}),
                                 ("adt_run_tests", {"uri": uri + "zt133_vs"}),
                                 ("adt_run_tests", {"uri": uri + "zt133_vd"})])
        passed = [a["result"]["structuredContent"]["passed"] for a in answers]
        assert passed == [False, False, True]

    def test_class_without_tests_still_passes(self, cli, classes):
        data = cli.run_ok("test", "ZT133_VD")
        assert data["all_passed"] is True
        assert data["note"] == "No test methods found"


class TestChecks:
    def test_syntax_of_an_include_sap_cannot_check(self, cli):
        # An include of a function group has no main program of its own: SAP
        # answers status "notProcessed" and no messages.
        uri = "/sap/bc/adt/programs/includes/lsusrtop/source/main"
        assert "not checked" in error_of(cli, 8, "source", "check", uri)
        answer = mcp_call(cli, [("adt_check_syntax", {"uri": uri})])[0]
        assert "not checked" in (tool_error(answer) or "")

    def test_syntax_of_a_clean_class(self, cli, classes):
        uri = "/sap/bc/adt/oo/classes/zt133_vd/source/main"
        assert cli.run_ok("source", "check", uri) == []

    def test_atc_says_when_it_checked_nothing(self, cli):
        uri = "/sap/bc/adt/ddic/domains/s_carr_id"
        result = cli.run("check", uri)
        code, stderr = result.returncode, result.stderr
        data = json.loads(result.stdout)
        assert code == 0
        assert data["checked_objects"] == 0
        assert any("checked no object" in w for w in data["warnings"])
        assert "checked no object" in stderr
        answer = mcp_call(cli, [("adt_run_atc", {"uri": uri})])[0]
        assert answer["result"]["structuredContent"]["checked_objects"] == 0

    def test_atc_of_a_class(self, cli, classes):
        data = cli.run_ok("check", "ZT133_VD")
        assert data["checked_objects"] == 1
        assert data["findings"] == []
        # The trial's variant has checks that cannot run there; SAP says so.
        assert all("Not every check" in w for w in data["warnings"])

    def test_atc_runs_without_the_variant_route(self, cli_without_routes, classes):
        # A missing route has the same exception type as a missing variant.
        with cli_without_routes("/sap/bc/adt/atc/checkvariants") as runner:
            data = runner.run_ok("check", "ZT133_VD")
        assert data["checked_objects"] == 1

    def test_atc_still_refuses_a_missing_variant(self, cli, classes):
        error_of(cli, 2, "check", "ZT133_VD", "--variant", "ZT133_NO_VARIANT")

    def test_atc_logon_page_is_not_clean(self, proxied, classes):
        page = [("GET", "/sap/bc/adt/atc/worklists/", 200, LOGON_PAGE)]
        with proxied(fixed_answers=page) as runner:
            assert "not an ATC worklist" in error_of(runner, 8, "check", "ZT133_VD")


class TestActivation:
    def test_unreadable_answer_is_not_success(self, proxied, cli, classes):
        page = [("POST", "/sap/bc/adt/activation", 200, LOGON_PAGE)]
        with proxied(fixed_answers=page) as runner:
            assert "unknown" in error_of(runner, 5, "activate", "ZT133_VD")

    def test_nothing_to_activate_stays_a_success(self, cli, classes):
        assert "Nothing to activate" in cli.run_no_json("activate", "ZT133_VD").stdout

    def test_unreadable_bw_answer_is_not_success(self, proxied, bw_has_adso):
        page = [("POST", "/sap/bw/modeling/activation", 200, LOGON_PAGE)]
        with proxied(fixed_answers=page) as runner:
            assert "unknown" in error_of(runner, 5, "bw", "activate", "ADSO", "ZT133_NONE")


CONFIGURATIONS = "/sap/bc/adt/cts/transportrequests/searchconfiguration/configurations"


class TestTransports:
    @pytest.mark.parametrize("status, body", [(500, ""), (403, ""), (200, LOGON_PAGE)],
                             ids=["500", "403", "logon-page"])
    def test_failed_lookup_is_not_an_empty_list(self, proxied, status, body):
        with proxied(fixed_answers=[("GET", CONFIGURATIONS, status, body)]) as runner:
            runner.run_fail("transport", "list")

    def test_release_without_search_configurations(self, cli_without_routes):
        with cli_without_routes(CONFIGURATIONS) as runner:
            runner.run_ok("transport", "list")
            asked = [path for _, path in runner.proxied if "transportrequests?" in path]
        assert asked and "user=" in asked[0]


class TestOtherMediaTypeVersions:
    """A release may serve another version of a format than the one asked for."""

    def test_reads_accept_another_version(self, proxied, cli):
        direct = cli.run_ok("transport", "list")
        with proxied(other_media_versions=True) as runner:
            assert runner.run_ok("transport", "list") == direct
            if direct:
                number = direct[0]["number"]
                shown = runner.run_ok("transport", "show", number)
                assert shown["number"] == number

    def test_dump(self, proxied, cli):
        dumps = cli.run_ok("dump", "list", "--max", "1")
        dumps = dumps.get("dumps", dumps) if isinstance(dumps, dict) else dumps
        if not dumps:
            pytest.skip("no short dump on this system")
        with proxied(other_media_versions=True) as runner:
            runner.run_ok("dump", "show", dumps[0]["id"])
