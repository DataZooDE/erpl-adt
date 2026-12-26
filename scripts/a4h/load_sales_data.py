#!/usr/bin/env python3
"""Load (or remove) made-up demo rows in ADSO ZERPL_SAL on the local A4H trial, so that query ZERPL_Q_SALES
answers with data:

    load_sales_data.py load|cleanup|status

30 rows: existing NetWeaver demo customers and products, days in December 2026, EUR and USD, round amounts.
`load` is idempotent: rows already there as expected are kept, else the ADSO is emptied and written again.
`cleanup` deletes the ADSO's rows. Needs the flow of create_lineage_flow.py.

Connection as in create_lineage_flow.py: SAP_HOST, SAP_PORT, SAP_USER, SAP_CLIENT, SAP_PASSWORD, or the
.adt.creds file of the working directory. ERPL_ADT_BINARY names the CLI. A refused logon ends the run at once.

The rows are written by a console class (zcl_erpl_sales_data, package $TMP) that is written, run and deleted
again. It calls RSDSO_WRITE_API, the ADSO write API of BW, and activates the request: no InfoPackage, no
DataSource load, no master data or SIDs created. About 5 logons a run.
"""
from __future__ import annotations

import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from create_lineage_flow import Cli, settings  # noqa: E402

CLASS = "ZCL_ERPL_SALES_DATA"
CLASS_URI = "/sap/bc/adt/oo/classes/zcl_erpl_sales_data"
MODES = {"load": "LOAD", "cleanup": "CLEAN", "status": "STATUS"}


def run_abap(cli: Cli, mode: str) -> bool:
    """Write the console class for `mode`, run it, delete it. True if no step failed."""
    source = (Path(__file__).parent / f"{CLASS.lower()}.clas.abap").read_text().replace("__MODE__", mode)
    created = cli.run("object", "create", "--type", "CLAS/OC", "--name", CLASS, "--package", "$TMP",
                      "--description", "erpl-adt sales demo rows", check=False)
    if created.returncode != 0 and "exist" not in created.stderr.lower():
        sys.exit(f"class {CLASS} not created:\n{created.stderr}")
    try:
        with tempfile.NamedTemporaryFile("w", suffix=".abap") as f:
            f.write(source)
            f.flush()
            cli.run("source", "write", CLASS, "--type", "CLAS", "--file", f.name, "--activate")
        out = cli.run("object", "run", CLASS).stdout
        print(out, end="")
        return "FLOW END" in out and "FLOW FAILED" not in out
    finally:
        cli.run("object", "delete", CLASS_URI, check=False)


if __name__ == "__main__":
    if len(sys.argv) != 2 or sys.argv[1] not in MODES:
        sys.exit(__doc__)
    sys.exit(0 if run_abap(Cli(settings()), MODES[sys.argv[1]]) else 3)
