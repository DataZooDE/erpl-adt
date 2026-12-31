"""What the BW commands send, and what they say when BW refuses (GitHub #133).

Every class names what was wrong on the live system (S/4HANA 2025, SAP_BASIS
816). Three things the trial does not have are put in front of it by the proxy:
an inactive ICF node, a system without BW discovery, and the `/cto` service.
"""

import json
import uuid

import pytest

from conftest import find_active_object
from test_25_mcp_smoke import mcp_call, tool_error

pytestmark = pytest.mark.bw

MISSING = "/BIC/AZT133NO"
BW = "/sap/bw/modeling"

# Captured: GET /sap/bw/nosuch/x (404) and /sap/bc/echo (403, inactive node).
ICF_PAGE = ("<html><head><title>Service cannot be reached</title></head><body>"
            "<div>Service cannot be reached</div></body></html>")


def error_of(result):
    failed = result.returncode != 0  # pytest prints the whole command otherwise
    assert failed, result.stdout
    return json.loads(result.stderr.strip().splitlines()[-1])["error"]


def incomplete(result):
    return [line for line in result.stderr.splitlines() if line.startswith("Warning: ")]


@pytest.fixture
def adso(cli, bw_has_adso, tmp_path):
    """A new ADSO; it exists in the inactive version only."""
    name = "ZT133" + uuid.uuid4().hex[:4].upper()
    cli.run_ok("bw", "create", "ADSO", name, "--package", "$TMP")
    yield name
    session = tmp_path / "adso.json"
    lock = cli.run_ok("bw", "lock", "ADSO", name, session_file=session)
    cli.run("bw", "delete", "ADSO", name, "--lock-handle", lock["lock_handle"],
            session_file=session)


class TestNamespacedName:
    """The slashes were sent as they are. The trial has no namespaced BW object,
    but SAP's answer repeats the name it understood."""

    @pytest.mark.parametrize("command", [
        ("read-adso", MISSING), ("read", "ADSO", MISSING), ("read-query", "QUERY", MISSING)])
    def test_read(self, cli, bw_available, command):
        error = error_of(cli.run("bw", *command))
        assert error["exit_code"] == 2
        assert MISSING in error["sap_error"]

    def test_check_run(self, cli, bw_available):
        # Was HTTP 500, a short dump: the name is also part of the request body.
        data = cli.run_exit("bw", "activate", "ADSO", MISSING, "--validate", exit_code=5)
        assert MISSING in data["messages"][0]["text"]

    def test_mcp(self, cli, bw_available):
        check, read = mcp_call(cli, [
            ("bw_activate", {"objects": [{"type": "ADSO", "name": MISSING}],
                             "mode": "validate"}),
            ("bw_read_object", {"object_type": "ADSO", "object_name": MISSING})])
        assert tool_error(check) is None
        assert MISSING in check["result"]["structuredContent"]["messages"][0]["text"]
        assert MISSING in json.loads(read["result"]["content"][0]["text"])["error"]["sap_error"]


class TestNotFound:
    """Every 404 was "not found", also for an object type without a route."""

    def test_missing_object(self, cli, bw_has_adso):
        error = error_of(cli.run("bw", "read-adso", "ZT133NO"))
        assert "not found: ADSO ZT133NO" in error["message"]
        assert "hint" not in error

    def test_missing_route(self, cli, bw_terms):
        commands = {"trfn": "read-trfn", "dtpa": "read-dtp", "dmod": "read-dmod"}
        absent = {t: c for t, c in commands.items() if t not in bw_terms}
        if not absent:
            pytest.skip("this release serves all of these object types")
        for object_type, command in absent.items():
            error = error_of(cli.run("bw", command, "ZT133NO"))
            assert f"does not offer the BW resource {BW}/{object_type}/zt133no" in error["message"]
            assert "bw discover" in error["hint"]
            assert error["exit_code"] == 2

    @pytest.mark.parametrize("status", [403, 404])
    @pytest.mark.parametrize("command", [
        ("read-adso", "ZX"), ("read", "ADSO", "ZX"), ("read-query", "QUERY", "ZX"),
        ("read-dmod", "ZX"), ("read-rsds", "ZX", "--source-system", "LS"),
        ("dbinfo", "--raw"), ("sysinfo", "--raw"), ("changeability", "--raw"),
        ("adturi", "--raw"), ("discover",)])
    def test_inactive_service(self, cli_without_routes, command, status):
        page = (status, "text/html", ICF_PAGE)
        with cli_without_routes(answers={"/sap/bw/": page}) as off:
            error = error_of(off.run("bw", *command))
        assert "not found:" not in error["message"], "claims that an object is missing"
        assert "SICF" in error["hint"]


class TestFilters:
    """A parameter that the discovery template does not list was dropped."""

    def test_infoarea_is_refused(self, cli, bw_has_search):
        # Was: the objects of all infoareas with exit code 0.
        result = cli.run("bw", "search", "0TCT*", "--infoarea", "0BWTCT_STA")
        if result.returncode == 0:
            pytest.skip("this release has an infoarea filter")
        error = error_of(result)
        assert error["category"] == "validation"
        assert "bw xref AREA 0BWTCT_STA" in error["hint"]

    @pytest.mark.parametrize("depends", [
        ("--depends-on-name", "0TCTUSERNM"),
        ("--depends-on-name", "0TCTUSERNM", "--depends-on-type", "IOBJ")])
    def test_dependency_filter_is_refused(self, cli, bw_has_search, depends):
        # Was: every object, whatever the name.
        error = error_of(cli.run("bw", "search", "0TCT*", *depends))
        assert "bw xref" in error["hint"]

    def test_status(self, cli, bw_has_search):
        # Was: ACT, the documented value, found nothing. SAP reads "active".
        found = [cli.run_ok("bw", "search", "0TCT*", "--type", "CUBE", "--status", status)
                 for status in ("ACT", "active")]
        assert found[0] and found[0] == found[1]
        assert {o["status"] for o in found[0]} == {"active"}
        error_of(cli.run("bw", "search", "0TCT*", "--status", "gone"))

    def test_lower_date_limit(self, cli, bw_has_search):
        # Was: nothing, SAP compares for equality without an upper limit.
        search = ("bw", "search", "0TCT*", "--type", "CUBE")
        everything = cli.run_ok(*search)
        assert cli.run_ok(*search, "--changed-from", "2000-01-01") == everything != []
        assert cli.run_ok(*search, "--changed-from", "2100-01-01") == []
        assert cli.run_ok(*search, "--changed-to", "2000-01-01") == []

    def test_the_hint_works(self, cli, bw_has_search):
        names = {o["name"] for o in cli.run_ok("bw", "xref", "AREA", "0BWTCT_STA")}
        assert "0TCTHP24I" in names
        assert "0TCT_C01" not in names, "belongs to another infoarea"

    def test_child_filter(self, cli, bw_available):
        # Was: all children.
        data = cli.run_ok("bw", "nodes", "AREA", "0BWTCT",
                          "--child-name", "0BWTCT_BPC", "--child-type", "AREA")
        assert [n["name"] for n in data] == ["0BWTCT_BPC"]

    def test_datasource_needs_its_source_system(self, cli, bw_available):
        # Was: "DataSource ZX(A) does not exist", the version read as a system.
        error = error_of(cli.run("bw", "read", "RSDS", "ZX"))
        assert "--source-system" in error["message"]


class TestLimits:
    """`xref --max` had no effect, and a cut list looked complete."""

    @pytest.mark.parametrize("command", [
        ("search", "0TCT*"), ("xref", "IOBJ", "0TCTUSERNM")])
    def test_cut_list(self, cli, bw_has_search, command):
        result = cli.run("bw", *command, "--max", "2")
        assert len(json.loads(result.stdout)) == 2
        assert incomplete(result)

        whole = cli.run("bw", *command, "--max", "5000")
        assert len(json.loads(whole.stdout)) > 2
        assert not incomplete(whole)

    def test_mcp(self, cli, bw_has_search):
        cut, whole = mcp_call(cli, [
            ("bw_search", {"query": "0TCT*", "max_results": 2}),
            ("bw_search", {"query": "0TCTUSERNM", "max_results": 2})])
        assert len(cut["result"]["structuredContent"]["result"]) == 2
        assert "max_results" in cut["result"]["content"][1]["text"]
        assert len(whole["result"]["content"]) == 1


class TestMediaType:
    """Lock, unlock, save and delete sent a built-in version: HTTP 406 for IOBJ."""

    @pytest.mark.parametrize("object_type", ["IOBJ", "HCPR", "AREA"])
    def test_lock(self, cli, bw_terms, tmp_path, object_type):
        if object_type.lower() not in bw_terms:
            pytest.skip(f"no {object_type} on this release")
        # SAP locks a name, whether the object exists or not.
        session = tmp_path / "lock.json"
        lock = cli.run_ok("bw", "lock", object_type, "ZT133LCK", session_file=session)
        assert lock["lock_handle"]
        cli.run_ok("bw", "unlock", object_type, "ZT133LCK", session_file=session)

    def test_read_without_discovery(self, cli, cli_without_routes, bw_has_search):
        # SAP names the version it serves; the read is repeated with it. Which types
        # need that depends on the built-in versions and on the release.
        subjects = {t: name for t in ("IOBJ", "AREA", "ADSO", "HCPR") if (name := find_active_object(cli, t))}
        reads = {}
        with cli_without_routes(f"{BW}/discovery") as blind:
            for object_type, name in subjects.items():
                before = len(blind.proxied)
                assert blind.run_ok("bw", "read", object_type, name)["name"] == name
                reads[object_type] = sum(f"/{object_type.lower()}/" in path
                                         for _, path in blind.proxied[before:])
        assert set(reads.values()) <= {1, 2}, reads
        if 2 not in reads.values():
            pytest.skip(f"the built-in versions are the served ones for {sorted(reads)}")


class TestQueryComponents:
    """CKF, RKF and variables were asked for on /query/: HTTP 415."""

    @pytest.mark.parametrize("subtype, component", [
        ("CKF", "ckf"), ("RKF", "rkf"), ("VAR", "variable"), ("REP", "query")])
    def test_read(self, cli, bw_has_search, subtype, component):
        found = cli.run_ok("bw", "search", "0*", "--type", "ELEM", "--subtype", subtype,
                           "--max", "1")
        if not found:
            pytest.skip(f"no {subtype} on this system")
        data = cli.run_ok("bw", "read-query", component, found[0]["name"])
        assert data["name"] == found[0]["name"]
        assert data["component_type"] == component.upper()


class TestObject:
    def test_header(self, cli, adso):
        # Was: no package and nobody who changed it, for every ADSO.
        data = cli.run_ok("bw", "read", "ADSO", adso, "--version", "m")
        assert data["package"] == "$TMP"
        assert data["last_changed_by"] == cli.user
        assert data["responsible"] == cli.user
        assert data["last_changed_at"]
        assert data["description"] == adso, "the label that bw create gives it"

    def test_version_of_a_uri(self, cli, adso):
        # Was: version "a" for the inactive version.
        data = cli.run_ok("bw", "read", "--uri", f"{BW}/adso/{adso.lower()}/m")
        assert data["version"] == "m"

    @pytest.mark.parametrize("flag", ["--validate", "--simulate"])
    def test_check_run_is_not_an_activation(self, cli, adso, flag):
        data = cli.run_exit("bw", "activate", "ADSO", adso, flag, exit_code=5)
        assert data["mode"] == flag[2:]
        text = cli.run_no_json("bw", "activate", "ADSO", adso, flag)
        assert "nothing was activated" in text.stderr
        assert "Activation" not in text.stdout + text.stderr

    def test_refused_create_says_why(self, cli, bw_available, tmp_path):
        # POST answers 404 for every new InfoObject; the reason is in the PUT.
        # Was: "Not found".
        body = tmp_path / "iobj.xml"
        body.write_text("<nonsense/>")
        error = error_of(cli.run("bw", "create", "IOBJ", "ZT133BAD", "--file", body))
        assert error["http_status"] != 404
        assert "POST was refused before with HTTP 404" in error["hint"]


class TestTransport:
    """The trial has no `/cto`. The bodies follow docs/bw-protocol-spec.md 22.3;
    they are written by hand, not captured."""

    CTO = "application/vnd.sap.bw.modeling.cto-v1_1_0+xml"
    BODY = ("<bwCTO:transport xmlns:bwCTO='http://www.sap.com/bw/cto'>"
            "<messages><message>Object ZX is locked</message></messages>{}</bwCTO:transport>")

    def answer(self, extra=""):
        return {f"{BW}/cto": (200, self.CTO, self.BODY.format(extra))}

    @pytest.mark.parametrize("action", ["check", "list"])
    def test_messages_in_both_modes(self, cli_without_routes, bw_available, action):
        with cli_without_routes(answers=self.answer()) as cto:
            data = cto.run_ok("bw", "transport", action)
            assert data["messages"] == ["Object ZX is locked"]
            assert data["writing_enabled_known"] is False
            assert "Object ZX is locked" in cto.run_no_json("bw", "transport", action).stdout

    def test_simulation_wrote_nothing(self, cli_without_routes, bw_available):
        write = ("bw", "transport", "write", "ADSO", "ZX", "--transport", "K1")
        with cli_without_routes(answers=self.answer()) as cto:
            assert cto.run_ok(*write, "--simulate")["simulated"] is True
            assert "nothing was written" in cto.run_no_json(*write, "--simulate").stdout
            assert "Written to transport: K1" in cto.run_no_json(*write).stdout

    def test_error_status_is_a_failure(self, cli_without_routes, bw_available):
        with cli_without_routes(answers=self.answer("<result status='E'/>")) as cto:
            data = cto.run_exit("bw", "transport", "write", "ADSO", "ZX",
                                "--transport", "K1", exit_code=9)
        assert data["success"] is False
