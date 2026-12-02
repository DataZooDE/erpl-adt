"""The user's work is not lost, and no command works on the wrong object (#133).

Live regression tests for the audit that followed issue #133. Each one was
reproduced with the released behaviour first:

- `abapgit export` deleted the local files of a program that exists only
  inactive and reported "exported",
- `source write <.../source/main> --section testclasses` sent the test code to
  the main source,
- `source edit` deleted the edit before the write, so a lock conflict lost it,
- a name that several objects have was resolved to the first search hit,
- a changed short text of a function module was reported as deployed and
  never written,
- warnings were in one output mode only, or nowhere.
"""

import contextlib
import json
import os
import re
import subprocess
import time
from pathlib import Path

import pytest

import test_51_abapgit_fugr_update as fugr
from adt_proxy import Sap740Proxy
from cli_runner import CliRunner, _mask_password
from test_25_mcp_smoke import mcp_call, tool_error

pytestmark = pytest.mark.abapgit_deploy

FIXTURE = Path(__file__).parent / "fixtures" / "abapgit" / "erpl_fixture"
CLASS = "ZT133_A_CL"
CLASS_URI = f"/sap/bc/adt/oo/classes/{CLASS.lower()}"
INCLUDE = "ZT133_A_INCL"
INCLUDE_URI = f"/sap/bc/adt/programs/includes/{INCLUDE.lower()}"

MAIN = f"""CLASS {CLASS.lower()} DEFINITION PUBLIC FINAL CREATE PUBLIC.
  PUBLIC SECTION.
    METHODS price RETURNING VALUE(result) TYPE i.
ENDCLASS.

CLASS {CLASS.lower()} IMPLEMENTATION.
  METHOD price.
    result = 9.
  ENDMETHOD.
ENDCLASS.
"""

TESTS = f"""CLASS ltc_price DEFINITION FINAL FOR TESTING DURATION SHORT RISK LEVEL HARMLESS.
  PRIVATE SECTION.
    METHODS price FOR TESTING.
ENDCLASS.

CLASS ltc_price IMPLEMENTATION.
  METHOD price.
    cl_abap_unit_assert=>assert_equals( act = NEW {CLASS.lower()}( )->price( ) exp = 10 ).
  ENDMETHOD.
ENDCLASS.
"""


def masked(result):
    """pytest prints the command line of a failed assert: without the password."""
    result.args = _mask_password(result.args)
    return result


def run(cli, *args, **kwargs):
    return masked(cli.run(*args, **kwargs))


def run_text(cli, *args):
    return masked(cli.run_no_json(*args))


def lf(text):
    return text.replace("\r\n", "\n").strip()


def put(cli, tmp_path, target, text, *flags):
    path = tmp_path / "source.abap"
    path.write_text(text)
    return run(cli, "source", "write", target, "--file", path, *flags)


def read(cli, uri, version="inactive"):
    return lf(cli.run_ok("source", "read", uri, "--version", version)["source"])


@pytest.fixture
def cls(cli, tmp_path):
    run(cli, "object", "delete", CLASS_URI)
    cli.run_ok("object", "create", "--type", "CLAS/OC", "--name", CLASS,
               "--package", "$TMP", "--description", "erpl-adt test #133")
    assert put(cli, tmp_path, CLASS_URI, MAIN, "--activate").returncode == 0
    yield CLASS_URI
    run(cli, "object", "delete", CLASS_URI)


class TestSourceSections:
    """--section decides, whatever form the URI has."""

    def test_section_wins_over_a_main_source_uri(self, cli, cls, tmp_path):
        result = put(cli, tmp_path, cls + "/source/main", TESTS, "--section", "testclasses")
        assert result.returncode == 0, result.stderr
        assert json.loads(result.stdout)["written"] == cls + "/includes/testclasses"
        assert read(cli, cls + "/source/main") == lf(MAIN)
        assert read(cli, cls + "/includes/testclasses") == lf(TESTS)

    def test_missing_section_says_why_in_both_modes(self, cli, cls):
        data = cli.run_ok("source", "read", cls, "--section", "all")
        assert data["sections"]["testclasses"] is None
        assert "404" in data["unavailable"]["testclasses"]
        assert set(data["unavailable"]) == {"testclasses"}
        text = run_text(cli, "source", "read", cls, "--section", "all")
        assert data["unavailable"]["testclasses"] in text.stderr
        assert "same content as source/main" not in text.stderr

    def test_program_include_uri_is_an_object(self, cli, tmp_path):
        run(cli, "object", "delete", INCLUDE_URI)
        cli.run_ok("object", "create", "--type", "PROG/I", "--name", INCLUDE,
                   "--package", "$TMP", "--description", "erpl-adt test #133")
        try:
            result = put(cli, tmp_path, INCLUDE_URI, "* written by its object URI\n")
            assert result.returncode == 0, result.stderr
            assert read(cli, INCLUDE_URI) == "* written by its object URI"
        finally:
            run(cli, "object", "delete", INCLUDE_URI)

    def test_activate_without_a_known_object_writes_nothing(self, cli, tmp_path):
        result = put(cli, tmp_path, "/sap/bc/adt/programs/programs/zt133_a_none", "x",
                     "--section", "testclasses", "--optimistic", "--activate")
        assert result.returncode == 99
        assert "Nothing was written" in result.stderr


class TestNames:
    """One name, several objects: never the first hit. Only delivered objects, read only."""

    def test_ambiguous_names_list_the_uris(self, cli):
        for args, uris in {
            ("object", "read", "MATNR"): ["/ddic/dataelements/matnr", "/ddic/domains/matnr"],
            ("object", "read", "SUSR"): ["/functions/groups/susr", "/packages/susr"],
            ("source", "read", "/DMO/I_TRAVEL_U"): ["/bo/behaviordefinitions/", "/ddic/ddl/sources/"],
            ("source", "read", "MATNR"): ["/ddic/dataelements/matnr", "/ddic/domains/matnr"],
        }.items():
            result = run(cli, *args)
            assert result.returncode == 99, (args, result.stdout[:200])
            error = json.loads(result.stderr)["error"]
            assert all(uri in error["message"] for uri in uris), error
            assert len(error["candidates"]) >= len(uris), error

    def test_what_the_command_can_only_mean_still_works(self, cli):
        # search help and business object of the same name: SAP GUI only
        assert cli.run_ok("object", "read", "SFLIGHT")["type"] == "TABL/DT"
        # CDS entity inside its own DDL source
        assert cli.run_ok("object", "read", "I_CURRENCY")["type"].startswith("DDLS")
        assert "function-pool" not in cli.run_ok("source", "read", "SUSR")["source"][:20].lower()
        assert "define table" in cli.run_ok("source", "read", "/DMO/FLIGHT")["source"]
        # a type that has no source was the first hit
        assert "FUNCTION" in cli.run_ok("source", "read", "STATUS_UPDATE")["source"].upper()
        assert "define" in cli.run_ok("source", "read", "/DMO/I_TRAVEL_U", "--type", "DDLS")["source"]


def edit(cli, uri, text, *flags, json_mode=True, editor_exit=0):
    """`source edit` with an editor that writes `text`."""
    args = [a for a in cli.base_args if json_mode or a != "--json=true"]
    editor = Path(os.environ["PYTEST_EDITOR_DIR"]) / "editor.sh"
    editor.write_text(f"#!/bin/sh\ncat > \"$1\" <<'EOT'\n{text}EOT\nexit {editor_exit}\n")
    editor.chmod(0o755)
    return masked(subprocess.run(
        [cli.binary, *args, "source", "edit", uri, *flags], text=True, capture_output=True,
        timeout=300, env={**os.environ, "EDITOR": str(editor), "VISUAL": ""}))


@pytest.mark.skipif(os.name == "nt", reason="the test editor is a shell script")
class TestSourceEditKeepsWork:
    @pytest.fixture(autouse=True)
    def editor_dir(self, tmp_path, monkeypatch):
        monkeypatch.setenv("PYTEST_EDITOR_DIR", str(tmp_path))
        monkeypatch.setenv("TMPDIR", str(tmp_path))

    def kept(self, text):
        path = Path(re.search(r"kept in (\S+?\.abap)", text).group(1))
        return path.read_text()

    def test_lock_conflict_keeps_the_edit(self, cli, colleague_cli, cls, session_file):
        mine = MAIN.replace("result = 9", "result = 10")
        lock = colleague_cli.run_ok("object", "lock", cls, session_file=session_file)
        try:
            result = edit(cli, cls, mine)
            assert result.returncode == 6, result.stderr
            assert json.loads(result.stderr)["error"]["category"] == "lock_conflict"
            assert self.kept(result.stderr) == mine
        finally:
            run(colleague_cli, "object", "unlock", cls, "--handle", lock["handle"],
                              session_file=session_file)
        assert read(cli, cls + "/source/main") == lf(MAIN)

    def test_no_write_and_failed_editor_keep_the_edit(self, cli, cls):
        mine = MAIN.replace("result = 9", "result = 10")
        dry = edit(cli, cls, mine, "--no-write")
        assert dry.returncode == 0, dry.stderr
        assert Path(json.loads(dry.stdout)["kept"]).read_text() == mine
        failed = edit(cli, cls, mine, editor_exit=1, json_mode=False)
        assert failed.returncode == 99
        assert self.kept(failed.stderr) == mine
        assert read(cli, cls + "/source/main") == lf(MAIN)

    def test_json_mode_is_one_document_with_the_activation(self, cli, cls, tmp_path):
        mine = MAIN.replace("result = 9", "result = 10")
        result = edit(cli, cls, mine, "--activate")
        assert result.returncode == 0, result.stderr
        data = json.loads(result.stdout)
        assert data["success"] and data["written"] == cls + "/source/main"
        assert data["activation"]["failed"] == 0
        assert read(cli, cls + "/source/main", "active") == lf(mine)
        assert not list(tmp_path.glob("erpl-adt-*.abap"))


VIEW = "ZT133_A_V"
# SAP activates it with the warning "CAST MTEXT to identical type CHAR".
VIEW_SOURCE = f"""@AbapCatalog.sqlViewName: 'ZT133_A_SQLV'
define view {VIEW} as select from t000 {{ key mandt, cast(mtext as abap.char(25)) as x }}
"""


class TestMessagesInEveryMode:
    def test_activation_warning_is_in_the_text_output(self, cli, tmp_path):
        uri = f"/sap/bc/adt/ddic/ddl/sources/{VIEW.lower()}"
        run(cli, "object", "delete", uri)
        cli.run_ok("object", "create", "--type", "DDLS/DF", "--name", VIEW,
                   "--package", "$TMP", "--description", "erpl-adt test #133")
        try:
            assert put(cli, tmp_path, uri, VIEW_SOURCE).returncode == 0
            as_json = cli.run_ok("activate", uri)
            assert as_json["failed"] == 0 and as_json["messages"], as_json
            assert put(cli, tmp_path, uri, VIEW_SOURCE).returncode == 0
            as_text = run_text(cli, "activate", uri)
            assert as_text.returncode == 0 and "Activated" in as_text.stdout, as_text.stderr
            for message in as_json["messages"]:
                assert f"{VIEW} main:{message['line']}" in as_text.stderr
                assert message["text"] in as_text.stderr
        finally:
            run(cli, "object", "delete", uri)

    def test_test_run_text_has_the_details(self, cli, cls, tmp_path):
        none = run_text(cli, "test", cls)
        assert none.returncode == 0 and "No test methods found" in none.stdout
        assert put(cli, tmp_path, cls, TESTS, "--section", "testclasses",
                   "--activate").returncode == 0
        data = cli.run_exit("test", cls, exit_code=7)
        details = [line for c in data["classes"] for m in c["methods"] for a in m["alerts"]
                   for line in a["detail"].splitlines() if line.strip()]
        assert details, data
        text = run_text(cli, "test", cls)
        assert text.returncode == 7
        for line in details:
            assert line.strip() in text.stdout


PROGRAM = "ZT133_A_PROG"
TOGGLE = "ZT133_A_MK"
TOGGLE_URI = f"/sap/bc/adt/oo/classes/{TOGGLE.lower()}"
TOGGLE_SOURCE = f"""CLASS {TOGGLE.lower()} DEFINITION PUBLIC FINAL CREATE PUBLIC.
  PUBLIC SECTION.
    INTERFACES if_oo_adt_classrun.
ENDCLASS.
CLASS {TOGGLE.lower()} IMPLEMENTATION.
  METHOD if_oo_adt_classrun~main.
    DATA source TYPE STANDARD TABLE OF abaptxt255 WITH DEFAULT KEY.
    READ REPORT '{PROGRAM}' INTO source STATE 'I'.
    IF sy-subrc = 0.
      DELETE REPORT '{PROGRAM}' STATE 'I'.
      out->write( 'deleted' ).
    ELSE.
      source = VALUE #( ( line = 'REPORT {PROGRAM.lower()}.' ) ).
      INSERT REPORT '{PROGRAM}' FROM source STATE 'I' PROGRAM TYPE '1'.
      out->write( 'created inactive' ).
    ENDIF.
  ENDMETHOD.
ENDCLASS.
"""
PROGRAM_XML = f"""﻿<?xml version="1.0" encoding="utf-8"?>
<abapGit version="v1.0.0" serializer="LCL_OBJECT_PROG" serializer_version="v1.0.0">
 <asx:abap xmlns:asx="http://www.sap.com/abapxml" version="1.0">
  <asx:values>
   <PROGDIR>
    <NAME>{PROGRAM}</NAME>
    <SUBC>1</SUBC>
    <FIXPT>X</FIXPT>
    <UCCHECK>X</UCCHECK>
   </PROGDIR>
  </asx:values>
 </asx:abap>
</abapGit>
"""


def toggle(cli):
    return cli.run_ok("object", "run", TOGGLE)["output"].strip()


@pytest.fixture
def inactive_program(cli, hana, tmp_path):
    """A program that exists only in its inactive version. ADT itself always
    leaves an active stub, so a small class makes it."""
    def states():
        return hana.query(f"SELECT R3STATE FROM {hana.table('REPOSRC')} "
                          f"WHERE PROGNAME = '{PROGRAM}'")

    run(cli, "object", "delete", TOGGLE_URI)
    cli.run_ok("object", "create", "--type", "CLAS/OC", "--name", TOGGLE,
               "--package", "$TMP", "--description", "erpl-adt test #133")
    try:
        assert put(cli, tmp_path, TOGGLE_URI, TOGGLE_SOURCE, "--activate").returncode == 0
        if toggle(cli) == "deleted":  # left by an interrupted run
            toggle(cli)
        assert states() == [["I"]]
        yield PROGRAM
        assert toggle(cli) == "deleted"
        assert states() == []
    finally:
        run(cli, "object", "delete", TOGGLE_URI)


class TestAbapGit:
    def test_export_of_an_inactive_program_keeps_the_local_files(
            self, cli, inactive_program, tmp_path):
        root = tmp_path / "repo"
        src = root / "src"
        src.mkdir(parents=True)
        (root / ".abapgit.xml").write_bytes((FIXTURE / ".abapgit.xml").read_bytes())
        files = {"zt133_a_prog.prog.abap": "REPORT zt133_a_prog.\nWRITE / 'my uncommitted work'.\n",
                 "zt133_a_prog.prog.xml": PROGRAM_XML}
        for name, text in files.items():
            (src / name).write_text(text, encoding="utf-8")
        for flags in (["--dry-run"], []):
            result = run(cli, "abapgit", "export", root, "--package", "$TMP", *flags)
            assert result.returncode == 5, result.stdout + result.stderr
            outcome = json.loads(result.stdout)["objects"][0]
            assert outcome["action"] == "failed" and not outcome["parts"], outcome
            assert "no active version" in outcome["message"]
            assert {p.name: p.read_text(encoding="utf-8") for p in src.iterdir()} == files

    def test_function_module_text_and_unknown_rows(self, cli, hana, tmp_path):
        group_uri = f"/sap/bc/adt/functions/groups/{fugr.FUGR.lower()}"
        run(cli, "object", "delete", group_uri)

        def texts():
            return [r[0] for r in hana.query(
                f"SELECT STEXT FROM {hana.table('TFTIT')} "
                f"WHERE FUNCNAME = '{fugr.FM}' AND SPRAS = 'E'")]

        def deploy(**kwargs):
            result = run(cli, "abapgit", "deploy", root, "--package", "$TMP")
            return result.returncode, json.loads(result.stdout)["objects"][0]

        root = tmp_path / "repo"
        fugr.write_repo(root, flags="", source=fugr.FM_SOURCE_NORMAL)
        main = root / "src" / f"{fugr.FUGR.lower()}.fugr.xml"
        original = main.read_text(encoding="utf-8")
        old = "erpl-adt test: post a document in the update task"
        new = "Post & check a document"
        try:
            assert deploy()[0] == 0
            assert texts() == [old]

            main.write_text(original.replace(old, "Post &amp; check a document"), encoding="utf-8")
            code, outcome = deploy()
            assert (code, outcome["action"]) == (0, "updated"), outcome
            assert texts() == [new]
            assert deploy()[1]["action"] == "unchanged"

            # ADT refuses an empty text, so this stops before any write.
            main.write_text(re.sub(r" *<SHORT_TEXT>.*</SHORT_TEXT>\n", "", original), encoding="utf-8")
            code, outcome = deploy()
            assert code == 8 and "short text" in outcome["message"], outcome

            # An unknown row once meant: the module is gone, delete it.
            main.write_text(original.replace("<item>", "<ROW>").replace("</item>", "</ROW>"),
                            encoding="utf-8")
            code, outcome = deploy()
            assert code != 0 and "<ROW>" in outcome["message"], outcome
            assert texts() == [new], "the module is still there"
        finally:
            run(cli, "object", "delete", group_uri)


@contextlib.contextmanager
def failing_unlock(cli):
    """The live system, but every UNLOCK is lost on the way (HTTP 500)."""
    with Sap740Proxy(cli.host, cli.port) as proxy:
        base = proxy._server.RequestHandlerClass

        class LosesUnlock(base):
            def do_POST(self):
                if "_action=UNLOCK" not in self.path:
                    return self._handle()
                body = b"enqueue server not available"
                self.send_response(500)
                self.send_header("Content-Type", "text/plain")
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)

        proxy._server.RequestHandlerClass = LosesUnlock
        yield CliRunner(cli.binary, "127.0.0.1", proxy.port, cli.user, cli.password, cli.client)


class TestMcpUnlock:
    def test_lost_unlock_is_a_warning_and_the_lock_goes_with_the_session(self, cli, cls):
        changed = MAIN.replace("result = 9", "result = 11")
        with failing_unlock(cli) as broken:
            answer = mcp_call(broken, [("adt_write_source",
                                        {"uri": cls + "/source/main", "source": changed})])[0]
        assert tool_error(answer) is None
        data = json.loads(answer["result"]["content"][0]["text"])
        assert data["written"] is True
        assert "lock" in data["warnings"][0] and cls in data["warnings"][0]
        assert read(cli, cls + "/source/main") == lf(changed)
        # The server has ended, and with it the lock.
        for _ in range(10):
            again = run(cli, "object", "delete", cls)
            if again.returncode == 0:
                break
            time.sleep(2)
        assert again.returncode == 0, again.stderr
