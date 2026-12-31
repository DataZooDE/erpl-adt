"""Reading SAP logs without SAP GUI.

One realistic case runs through this file: a nightly order import writes an
application log (300 orders read, 2 rejected, each with the reason).
Support, operations and an agent then ask their questions with `erpl-adt log`.
"""

import base64
import random
import re
import time
import urllib.error
import urllib.request
import uuid

import pytest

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
