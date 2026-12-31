"""Reading SAP logs without SAP GUI.

One realistic case runs through this file: a nightly order import writes an
application log (300 orders read, 2 rejected, each with the reason).
Support, operations and an agent then ask their questions with `erpl-adt log`.
"""

import random
import re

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
