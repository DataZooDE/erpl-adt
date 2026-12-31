"""Reading SAP logs without SAP GUI.

One realistic case runs through this file: a nightly order import writes an
application log (300 orders read, 2 rejected, each with the reason).
Support, operations and an agent then ask their questions with `erpl-adt log`.
"""

import base64
import csv
import json
import random
import re
import shutil
import signal
import socket
import subprocess
import threading
import time
import urllib.error
import urllib.request
import uuid

import pytest

from test_25_mcp_smoke import mcp_call, tool_error

OBJECT, SUBOBJECT = "ALERT", "PROCESSING"  # delivered with every ABAP system


def import_source(name, run):
    """The import: one application log per run, external number = the run id."""
    return f"""CLASS {name} DEFINITION PUBLIC FINAL CREATE PUBLIC.
  PUBLIC SECTION.
    INTERFACES if_oo_adt_classrun.
ENDCLASS.

CLASS {name} IMPLEMENTATION.
  METHOD if_oo_adt_classrun~main.
    TRY.
        DATA(log) = cl_bali_log=>create( ).
        log->set_header( cl_bali_header_setter=>create(
          object      = '{OBJECT}'
          subobject   = '{SUBOBJECT}'
          external_id = '{run}' ) ).
        log->add_item( cl_bali_free_text_setter=>create(
          severity = if_bali_constants=>c_severity_information
          text     = '300 orders read from file orders.csv' ) ).
        log->add_item( cl_bali_free_text_setter=>create(
          severity = if_bali_constants=>c_severity_error
          text     = 'Order 4711 rejected: customer 0000100042 is blocked' ) ).
        log->add_item( cl_bali_free_text_setter=>create(
          severity = if_bali_constants=>c_severity_error
          text     = 'Order 4712 rejected: material PUMP-7 has no price' ) ).
        cl_bali_log_db=>get_instance( )->save_log( log = log ).
        out->write( |import done| ).
      CATCH cx_bali_runtime INTO DATA(error).
        out->write( error->get_text( ) ).
    ENDTRY.
  ENDMETHOD.
ENDCLASS.
"""


def cleanup_source(name, run):
    """Deletes the logs of the import again."""
    return f"""CLASS {name} DEFINITION PUBLIC FINAL CREATE PUBLIC.
  PUBLIC SECTION.
    INTERFACES if_oo_adt_classrun.
ENDCLASS.

CLASS {name} IMPLEMENTATION.
  METHOD if_oo_adt_classrun~main.
    TRY.
        DATA(filter) = cl_bali_log_filter=>create( ).
        filter->set_descriptor( object      = '{OBJECT}'
                                subobject   = '{SUBOBJECT}'
                                external_id = '{run}' ).
        DATA(db) = cl_bali_log_db=>get_instance( ).
        DATA(logs) = db->load_logs_via_filter( filter = filter ).
        LOOP AT logs INTO DATA(log).
          db->delete_log( log = log ).
        ENDLOOP.
        out->write( |deleted {{ lines( logs ) }}| ).
      CATCH cx_bali_runtime INTO DATA(error).
        out->write( error->get_text( ) ).
    ENDTRY.
  ENDMETHOD.
ENDCLASS.
"""


def append_source(name, run):
    """The import goes on in the log it has written before."""
    source = cleanup_source(name, run)
    return source.replace("db->delete_log( log = log ).", """log->add_item( cl_bali_free_text_setter=>create(
            severity = if_bali_constants=>c_severity_error
            text     = 'Order 4713 rejected: no plant' ) ).
          db->save_log( log = log ).""")


class OrderImport:
    def __init__(self, cli, tmp_path):
        self.cli, self.tmp_path = cli, tmp_path
        number = random.randint(10000, 99999)
        self.name = f"ZCL_ERPL_ORDER_IMPORT_{number}"
        self.run_id = f"ORDERS-{number}"
        data = cli.run_ok("object", "create", "--type", "CLAS/OC", "--name", self.name,
                          "--package", "$TMP", "--description", "Nightly order import")
        self.uri = data.get("uri", f"/sap/bc/adt/oo/classes/{self.name.lower()}")

    def write(self, source):
        path = self.tmp_path / "src.abap"
        path.write_text(source)
        self.cli.run_ok("source", "write", self.uri + "/source/main", "--file", str(path),
                        "--activate")

    def run(self):
        result = self.cli.run("object", "run", self.name)
        assert result.returncode == 0, result.stderr
        return result.stdout

    def remove(self):
        try:
            self.write(cleanup_source(self.name, self.run_id))
            assert "deleted 0" not in self.run()
        finally:
            self.cli.run("object", "delete", self.uri)


@pytest.fixture
def order_import(cli, tmp_path):
    job = OrderImport(cli, tmp_path)
    try:
        job.write(import_source(job.name, job.run_id))
        yield job
    finally:
        job.remove()


@pytest.mark.classrun
class TestWhichOrdersWereRejected:
    """Support: "Which orders did last night's import reject?" """

    def test_find_the_log_and_read_the_reasons(self, cli, order_import):
        assert "import done" in order_import.run()

        logs = cli.run_ok("log", "app", "--severity", "error", "--object", OBJECT.lower(),
                          "--since", "1h")["logs"]
        mine = [log for log in logs if log["external_id"] == order_import.run_id]
        assert len(mine) == 1, logs
        log = mine[0]
        assert log["object"] == OBJECT and log["subobject"] == SUBOBJECT
        assert log["user"] == "DEVELOPER"
        assert re.fullmatch(r"\d{4}-\d\d-\d\dT\d\d:\d\d:\d\dZ", log["time"])
        assert (log["message_count"], log["error_count"]) == (3, 2)

        # The number as people type it: without the leading zeros.
        shown = cli.run_ok("log", "show", log["number"].lstrip("0"))
        assert shown["messages_status"] == "complete"
        assert [(m["severity"], m["text"]) for m in shown["messages"]] == [
            ("information", "300 orders read from file orders.csv"),
            ("error", "Order 4711 rejected: customer 0000100042 is blocked"),
            ("error", "Order 4712 rejected: material PUMP-7 has no price"),
        ]


def report_source(name):
    """The import as a report for a background job; it can be told to fail."""
    return f"""REPORT {name.lower()}.
PARAMETERS p_file TYPE c LENGTH 40.
START-OF-SELECTION.
  IF p_file = 'MISSING'.
    MESSAGE 'File orders.csv is missing' TYPE 'A'.
  ENDIF.
  WRITE / '300 orders read'.
"""


def scheduler_source(name, report, job):
    """Starts the report twice as a job: one run that ends, one that aborts."""
    return f"""CLASS {name} DEFINITION PUBLIC FINAL CREATE PUBLIC.
  PUBLIC SECTION.
    INTERFACES if_oo_adt_classrun.
  PRIVATE SECTION.
    METHODS start IMPORTING file TYPE csequence RETURNING VALUE(count) TYPE btcjobcnt.
ENDCLASS.

CLASS {name} IMPLEMENTATION.
  METHOD start.
    CONSTANTS job TYPE btcjob VALUE '{job}'.
    CALL FUNCTION 'JOB_OPEN'
      EXPORTING jobname = job IMPORTING jobcount = count EXCEPTIONS OTHERS = 1.
    SUBMIT {report.lower()} WITH p_file = file VIA JOB job NUMBER count AND RETURN.
    CALL FUNCTION 'JOB_CLOSE'
      EXPORTING jobname = job jobcount = count strtimmed = abap_true EXCEPTIONS OTHERS = 1.
  ENDMETHOD.
  METHOD if_oo_adt_classrun~main.
    out->write( |good={{ start( 'ORDERS' ) }} bad={{ start( 'MISSING' ) }}| ).
  ENDMETHOD.
ENDCLASS.
"""


def job_cleanup_source(name, job):
    return f"""CLASS {name} DEFINITION PUBLIC FINAL CREATE PUBLIC.
  PUBLIC SECTION.
    INTERFACES if_oo_adt_classrun.
ENDCLASS.

CLASS {name} IMPLEMENTATION.
  METHOD if_oo_adt_classrun~main.
    SELECT jobname, jobcount FROM tbtco WHERE jobname = '{job}' INTO TABLE @DATA(jobs).
    LOOP AT jobs INTO DATA(job).
      CALL FUNCTION 'BP_JOB_DELETE'
        EXPORTING jobname = job-jobname jobcount = job-jobcount EXCEPTIONS OTHERS = 1.
    ENDLOOP.
    out->write( |deleted {{ lines( jobs ) }}| ).
  ENDMETHOD.
ENDCLASS.
"""


class ImportJobs(OrderImport):
    """The import as background jobs named ORDER_IMPORT_<n>."""

    def __init__(self, cli, tmp_path):
        super().__init__(cli, tmp_path)
        number = self.name.rsplit("_", 1)[1]
        self.job, self.report = f"ORDER_IMPORT_{number}", f"ZERPL_ORDER_IMPORT_{number}"
        data = cli.run_ok("object", "create", "--type", "PROG/P", "--name", self.report,
                          "--package", "$TMP", "--description", "Order import")
        self.report_uri = data.get("uri", f"/sap/bc/adt/programs/programs/{self.report.lower()}")
        path = tmp_path / "report.abap"
        path.write_text(report_source(self.report))
        cli.run_ok("source", "write", self.report_uri + "/source/main", "--file", str(path),
                   "--activate")

    def start_both(self):
        self.write(scheduler_source(self.name, self.report, self.job))
        return dict(re.findall(r"(good|bad)=(\d+)", self.run()))

    def remove(self):
        try:
            self.write(job_cleanup_source(self.name, self.job))
            self.run()
        finally:
            self.cli.run("object", "delete", self.uri)
            self.cli.run("object", "delete", self.report_uri)


@pytest.fixture
def import_jobs(cli, tmp_path):
    jobs = ImportJobs(cli, tmp_path)
    try:
        yield jobs
    finally:
        jobs.remove()


@pytest.mark.classrun
class TestDidTheImportJobRun:
    """Operations: "Did the import job run?" """

    def test_exactly_the_aborted_run_is_found(self, cli, import_jobs):
        started = import_jobs.start_both()

        def jobs(*flags):
            return cli.run_ok("log", "jobs", "--name", import_jobs.job.lower(),
                              "--since", "10m", *flags)["jobs"]

        deadline = time.monotonic() + 90  # the scheduler starts jobs once a minute at worst
        while len(jobs("--status", "finished,aborted")) < 2 and time.monotonic() < deadline:
            time.sleep(3)
        assert {j["count"]: j["status"] for j in jobs()} == {
            started["good"]: "finished", started["bad"]: "aborted"}

        aborted = jobs("--status", "aborted")
        assert [j["count"] for j in aborted] == [started["bad"]]
        job = aborted[0]
        assert job["program"] == import_jobs.report
        assert job["user"] == "DEVELOPER"
        for key in ("started", "ended"):
            assert re.fullmatch(r"\d{4}-\d\d-\d\dT\d\d:\d\d:\d\dZ", job[key]), job
        assert job["started"] <= job["ended"]


class TestTheAppShowsAnError:
    """Support: "The app shows an error." """

    def test_the_failed_call_is_found_with_its_call_stack(self, cli):
        service = f"ZORDER_APP_{uuid.uuid4().hex[:8].upper()}"
        path = f"/sap/opu/odata/sap/{service}/Orders"
        logon = base64.b64encode(f"{cli.user}:{cli.password}".encode()).decode()
        with pytest.raises(urllib.error.HTTPError) as refused:
            urllib.request.urlopen(urllib.request.Request(
                f"http://{cli.host}:{cli.port}{path}",
                headers={"Authorization": f"Basic {logon}"}), timeout=30)
        assert refused.value.code in (403, 404)

        deadline = time.monotonic() + 20
        mine = []
        while not mine and time.monotonic() < deadline:
            listed = cli.run_ok("log", "gateway", "--since", "10m", "--owner", cli.user.lower())
            mine = [e for e in listed["errors"] if service in e["text"]]
        assert len(mine) == 1, "each failed call is one entry"
        error = mine[0]
        assert error["user"] == cli.user
        assert error["request_uri"].startswith(path)
        assert re.fullmatch(r"\d{4}-\d\d-\d\dT\d\d:\d\d:\d\dZ", error["time"])

        shown = cli.run_ok("log", "show", error["id"])
        assert shown["text"] == error["text"]
        assert shown["call_stack"][0]["line"] > 0
        assert any(c["program"] == "SAPMHTTP" for c in shown["call_stack"])
        assert any(c["name"] == "REQUEST_URI" for c in shown["context"])

    def test_an_unknown_error_is_not_found(self, cli):
        assert cli.run("log", "show", "0" * 32).returncode == 2


def exported(path):
    """The events of an export file, whatever its format, as dicts."""
    if path.suffix == ".jsonl":
        records = [json.loads(line) for line in path.read_text("utf-8").splitlines()]
    elif path.suffix == ".csv":
        with path.open(encoding="utf-8", newline="") as f:
            records = list(csv.DictReader(f))
        for r in records:
            r["details"] = json.loads(r["details"])
    else:
        out = subprocess.run(
            ["duckdb", "-readonly", "-json", str(path),
             "SELECT 'event' AS record, * REPLACE (strftime(time, '%Y-%m-%dT%H:%M:%SZ') AS time)"
             " FROM log_events"], capture_output=True, text=True, check=True, timeout=60).stdout
        records = json.loads(out or "[]")
        for r in records:
            r["details"] = json.loads(r["details"])
    return [r for r in records if r["record"] == "event"]


ORDER_MESSAGES = [
    "300 orders read from file orders.csv",
    "Order 4711 rejected: customer 0000100042 is blocked",
    "Order 4712 rejected: material PUMP-7 has no price",
]


def of_run(events, run):
    return [e["text"] for e in sorted(events, key=lambda e: e["id"])
            if e["source"] == "app" and e["details"].get("external_id") == run]


@pytest.mark.classrun
class TestShipLogsEveryQuarterOfAnHour:
    """Operations: "Ship the logs every 15 minutes, nothing twice, nothing lost." """

    @pytest.mark.parametrize("suffix", [".jsonl", ".csv", ".duckdb"])
    def test_every_run_adds_exactly_the_new_events(self, cli, order_import, tmp_path, suffix):
        if suffix == ".duckdb" and not shutil.which("duckdb"):
            pytest.skip("needs the duckdb CLI")
        out = tmp_path / f"logs{suffix}"
        run = order_import.run_id
        order_import.run()
        cli.run_ok("log", "export", "--out", str(out), "--source", "app", "--since", "5m")
        one = exported(out)
        assert of_run(one, run) == ORDER_MESSAGES

        order_import.run()
        # The same command every time, as in a crontab.
        cli.run_ok("log", "export", "--out", str(out), "--source", "app", "--since", "5m")
        two = exported(out)
        assert two[:len(one)] == one or suffix == ".duckdb", "what was written stays"
        assert of_run(two, run) == ORDER_MESSAGES * 2

        # A new file that goes on where the rotated one stopped.
        rotated = tmp_path / f"next{suffix}"
        order_import.run()
        cli.run_ok("log", "export", "--out", str(rotated), "--after", str(out))
        three = exported(rotated)
        assert of_run(three, run) == ORDER_MESSAGES
        ids = [e["id"] for e in two + three]
        assert len(ids) == len(set(ids)), "no event twice"

        # Nothing new of ours: nothing of ours is added.
        cli.run_ok("log", "export", "--out", str(rotated))
        assert of_run(exported(rotated), run) == ORDER_MESSAGES

    def test_a_torn_last_line_is_repaired(self, cli, order_import, tmp_path):
        out = tmp_path / "logs.jsonl"
        order_import.run()
        cli.run_ok("log", "export", "--out", str(out), "--source", "app", "--since", "5m")
        whole = out.read_bytes()
        # As after a crash: the last event is cut and its checkpoint is missing.
        lines = whole.splitlines(keepends=True)
        assert json.loads(lines[-1])["record"] == "checkpoint"
        out.write_bytes(b"".join(lines[:-2]) + lines[-2][:25])
        cli.run_ok("log", "export", "--out", str(out))
        ids = [e["id"] for e in exported(out)]
        assert len(ids) == len(set(ids))
        assert of_run(exported(out), order_import.run_id) == ORDER_MESSAGES

    def test_all_sources(self, cli, tmp_path):
        out = tmp_path / "all.jsonl"
        summary = cli.run_ok("log", "export", "--out", str(out), "--since", "3h")
        events = exported(out)
        assert {s["source"] for s in summary["sources"]} == {"app", "jobs", "gateway", "dumps"}
        for source in summary["sources"]:
            assert source["events"] == sum(e["source"] == source["source"] for e in events)
        assert any(e["source"] == "jobs" for e in events)
        assert all(e["system"] == events[0]["system"] for e in events)

    def test_a_file_that_is_no_export_is_left_alone(self, cli, tmp_path):
        out = tmp_path / "notes.csv"
        out.write_text("my,notes\n1,2\n")
        result = cli.run("log", "export", "--out", str(out))
        assert result.returncode != 0
        assert out.read_text() == "my,notes\n1,2\n"


class Tail:
    """`log tail --json` as a process whose lines can be waited for."""

    def __init__(self, cli, *args, port=None):
        connection = list(cli.base_args)
        if port:
            connection[connection.index("--port") + 1] = str(port)
        self.process = subprocess.Popen(
            [cli.binary, *connection, "log", "tail", *args],
            stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, encoding="utf-8")
        self.events = []
        self.notices = []
        for stream, use in ((self.process.stdout, lambda s: self.events.append(json.loads(s))),
                            (self.process.stderr, self.notices.append)):
            threading.Thread(target=lambda s=stream, u=use: [u(x) for x in s], daemon=True).start()

    def wait_for(self, condition, seconds):
        deadline = time.monotonic() + seconds
        while not condition() and time.monotonic() < deadline:
            assert self.process.poll() is None, self.notices
            time.sleep(0.2)
        return condition()

    def stop(self):
        self.process.send_signal(signal.SIGINT)
        return self.process.wait(timeout=30)


@pytest.mark.classrun
class TestWatchTheImportLive:
    """Operations: "Watch the import live." """

    def test_the_messages_appear_and_ctrl_c_ends_cleanly(self, cli, order_import, tmp_path):
        out = tmp_path / "live.jsonl"
        tail = Tail(cli, "--source", "app", "--interval", "2s", "--out", str(out))
        try:
            assert tail.wait_for(lambda: tail.notices, 30), "it says what it watches"
            for runs in (1, 2):
                order_import.run()
                written = time.monotonic()
                assert tail.wait_for(
                    lambda: of_run(tail.events, order_import.run_id) == ORDER_MESSAGES * runs, 30)
                print(f"seen after {time.monotonic() - written:.1f} s")
            assert tail.stop() == 0
        finally:
            tail.process.kill()
        # The file is a complete export: it has the same events and goes on.
        assert exported(out) == tail.events
        cli.run_ok("log", "export", "--out", str(out))
        assert of_run(exported(out), order_import.run_id) == ORDER_MESSAGES * 2


class Line:
    """A connection to SAP that can be cut."""

    def __init__(self, host, port):
        self.target = (host, port)
        self.up = True
        self.sockets = []
        self.server = socket.create_server(("127.0.0.1", 0))
        self.port = self.server.getsockname()[1]
        threading.Thread(target=self._accept, daemon=True).start()

    def _accept(self):
        while True:
            try:
                client, _ = self.server.accept()
            except OSError:
                return
            if not self.up:
                client.close()
                continue
            sap = socket.create_connection(self.target)
            self.sockets += [client, sap]
            for a, b in ((client, sap), (sap, client)):
                threading.Thread(target=self._copy, args=(a, b), daemon=True).start()

    @staticmethod
    def _copy(source, target):
        try:
            while data := source.recv(65536):
                target.sendall(data)
        except OSError:
            pass
        for end in (source, target):
            try:
                end.shutdown(socket.SHUT_RDWR)
            except OSError:
                pass

    def cut(self):
        self.up = False
        for end in self.sockets:
            try:
                end.shutdown(socket.SHUT_RDWR)
            except OSError:
                pass
        self.sockets.clear()


@pytest.mark.classrun
@pytest.mark.skipif(not shutil.which("duckdb"), reason="needs the duckdb CLI")
class TestATailOnABadDay:
    """Operations: the tail runs for days, whatever happens around it."""

    def test_nothing_is_lost_and_nothing_twice(self, cli, order_import, tmp_path):
        out = tmp_path / "live.duckdb"
        args = cli.base_args
        line = Line(args[args.index("--host") + 1], int(args[args.index("--port") + 1]))
        tail = Tail(cli, "--source", "app", "--interval", "2s", "--out", str(out), port=line.port)

        def seen():
            return of_run(tail.events, order_import.run_id)

        try:
            assert tail.wait_for(lambda: tail.notices, 30)
            order_import.run()
            expected = list(ORDER_MESSAGES)
            assert tail.wait_for(lambda: seen() == expected, 30), seen()

            # Somebody queries the file while the import goes on.
            with subprocess.Popen(["duckdb", "-readonly", str(out)], stdin=subprocess.PIPE,
                                  stdout=subprocess.PIPE, text=True) as analyst:
                analyst.stdin.write("SELECT 'open';\n")
                analyst.stdin.flush()
                while "open" not in analyst.stdout.readline():
                    pass
                order_import.run()
                assert tail.wait_for(lambda: "open in another program" in "".join(tail.notices), 30)
                assert seen() == expected
                analyst.stdin.close()
            expected += ORDER_MESSAGES
            assert tail.wait_for(lambda: seen() == expected, 30), seen()

            # The network goes away, the import does not.
            line.cut()
            assert tail.wait_for(lambda: "No answer from SAP" in "".join(tail.notices), 30)
            order_import.run()
            line.up = True
            expected += ORDER_MESSAGES
            assert tail.wait_for(lambda: seen() == expected, 60), seen()

            # A log that grows: only what is new, once for each of the three logs.
            order_import.write(append_source(order_import.name, order_import.run_id))
            before = len(tail.events)
            order_import.run()
            expected = (ORDER_MESSAGES + ["Order 4713 rejected: no plant"]) * 3  # by log
            assert tail.wait_for(lambda: seen() == expected, 30), seen()
            assert len(of_run(tail.events[before:], order_import.run_id)) == 3
            assert tail.stop() == 0
        finally:
            tail.process.kill()
            line.server.close()
        # A shell that may write keeps everybody else out.
        with subprocess.Popen(["duckdb", str(out)], stdin=subprocess.PIPE,
                              stdout=subprocess.PIPE, text=True) as shell:
            shell.stdin.write("SELECT 'open';\n")
            shell.stdin.flush()
            while "open" not in shell.stdout.readline():
                pass
            refused = cli.run("log", "export", "--out", str(out))
            assert refused.returncode == 6 and "another program" in refused.stderr, refused.stderr
            shell.stdin.close()
        cli.run_ok("log", "export", "--out", str(out))

        rows = json.loads(subprocess.run(
            ["duckdb", "-readonly", "-json", str(out),
             f"SELECT text FROM log_app WHERE external_id = '{order_import.run_id}'"],
            capture_output=True, text=True, check=True).stdout)
        assert sorted(row["text"] for row in rows) == sorted(expected)


@pytest.mark.classrun
class TestAnAgentFindsTheReasons:
    """An agent answers "Which orders were rejected?" with the two MCP tools alone."""

    def test_list_then_show(self, cli, order_import):
        order_import.run()
        listed, wrong = mcp_call(cli, [
            ("adt_list_logs", {"severity": "error", "object": OBJECT, "since": "1h"}),
            ("adt_list_logs", {"source": "jobs", "severity": "error"})])
        assert tool_error(listed) is None, tool_error(listed)
        assert "does not apply" in tool_error(wrong)
        logs = listed["result"]["structuredContent"]["logs"]
        mine = [log for log in logs if log["external_id"] == order_import.run_id]
        assert len(mine) == 1

        shown = mcp_call(cli, [("adt_show_log", {"id": mine[0]["number"]})])[0]
        assert tool_error(shown) is None, tool_error(shown)
        log = shown["result"]["structuredContent"]
        assert log["messages_status"] == "complete"
        assert [m["text"] for m in log["messages"] if m["severity"] == "error"] \
            == ORDER_MESSAGES[1:]


def test_every_exported_id_can_be_shown(cli, tmp_path):
    out = tmp_path / "all.jsonl"
    cli.run_ok("log", "export", "--out", str(out), "--since", "1d", "--no-messages")
    seen = {e["source"]: e for e in exported(out)}
    assert {"app", "jobs", "gateway"} <= set(seen)
    for event in seen.values():
        shown = cli.run_ok("log", "show", event["id"])
        assert shown, event["id"]
        human = cli.run_no_json("log", "show", event["id"])
        assert human.returncode == 0 and human.stdout.strip(), human.stderr
