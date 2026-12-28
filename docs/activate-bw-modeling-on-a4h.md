# Activating the BW Modeling API on the a4h Docker Container

After a container restart, the BW Modeling REST API (`/sap/bw/modeling/`) and BW Search are
**not active** by default. This causes `bw read-adso`, `bw search`, and related commands to
fail with HTTP 403 or 404 errors.

Follow the three steps below to activate them. You need direct HANA SQL access (the
`SAPA4H` database user) — the activation bypasses the SAP application layer and writes
directly to the ICF service tables.

## Prerequisites

- Docker container named `a4h` is running
- HANA client available at `/usr/sap/A4H/hdbclient/hdbsql` inside the container
- SAPA4H database user with password `ABAPtr2023#00` (standard a4h image)

## Step 1 — Activate `/sap/bw/` and `/sap/bw/modeling/` in ICFSERVLOC

The two ICFSERVLOC rows have stable GUIDs that are part of the delivered content and do not
change across restarts on the same image.

```bash
# Activate the /sap/bw/ node (parent GUID: DFFAEATGKMFLCDXQ04F0J7FXK)
docker exec a4h /usr/sap/A4H/hdbclient/hdbsql -i 02 -d HDB -u SAPA4H -p 'ABAPtr2023#00' \
  "UPDATE SAPA4H.ICFSERVLOC SET ICFACTIVE = 'X' WHERE ICF_NAME = 'BW' AND ICFPARGUID = 'DFFAEATGKMFLCDXQ04F0J7FXK'"

# Activate the /sap/bw/modeling/ node (BW node GUID: 3FWVDBADCM6B4KLQKF4R70SS5)
docker exec a4h /usr/sap/A4H/hdbclient/hdbsql -i 02 -d HDB -u SAPA4H -p 'ABAPtr2023#00' \
  "UPDATE SAPA4H.ICFSERVLOC SET ICFACTIVE = 'X' WHERE ICF_NAME = 'MODELING' AND ICFPARGUID = '3FWVDBADCM6B4KLQKF4R70SS5'"
```

Verify both rows show `ICFACTIVE = 'X'`:

```bash
docker exec a4h /usr/sap/A4H/hdbclient/hdbsql -i 02 -d HDB -u SAPA4H -p 'ABAPtr2023#00' \
  "SELECT ICF_NAME, ICFPARGUID, ICFACTIVE FROM SAPA4H.ICFSERVLOC WHERE ICF_NAME IN ('BW', 'MODELING')"
```

Expected output:

```
ICF_NAME,ICFPARGUID,ICFACTIVE
"BW","DFFAEATGKMFLCDXQ04F0J7FXK","X"
"MODELING","3FWVDBADCM6B4KLQKF4R70SS5","X"
```

## Step 2 — Activate BW Search (RSOSSEARCH)

```bash
docker exec a4h /usr/sap/A4H/hdbclient/hdbsql -i 02 -d HDB -u SAPA4H -p 'ABAPtr2023#00' \
  "UPDATE SAPA4H.RSOSSEARCH SET ACTIVEFL = 'X' WHERE TLOGO = 'BIMO'"
```

## Step 3 — Restart the SAP instance

A full instance restart is required to flush the ICF service cache. `SIGHUP` to icman and
`sapcontrol ICMRestart` are **not sufficient**.

```bash
docker exec a4h bash -c "su - a4hadm -c 'sapcontrol -nr 00 -function RestartInstance'"
docker exec a4h bash -c "su - a4hadm -c 'sapcontrol -nr 00 -function WaitforStarted 300 15'"
```

Wait until all four processes show `GREEN`:

```bash
docker exec a4h bash -c "su - a4hadm -c 'sapcontrol -nr 00 -function GetProcessList'"
```

Expected output:

```
name        dispstatus  textstatus
disp+work   GREEN       Running
igswd_mt    GREEN       Running
gwrd        GREEN       Running
icman       GREEN       Running
```

## Verify

```bash
erpl-adt --host localhost --port 50000 --user DEVELOPER --password 'ABAPtr2023#00' \
    --client 001 bw discover

erpl-adt --host localhost --port 50000 --user DEVELOPER --password 'ABAPtr2023#00' \
    --client 001 bw search '*' --max 5
```

`bw discover` should return a table of BW Modeling service URIs. If it still fails with

```json
{"category":"authorization","operation":"FetchCsrfToken","http_status":403,
 "hint":"Access denied — activate /sap/bw/modeling/ in transaction SICF ..."}
```

the ICF service cache was not flushed — confirm the instance fully restarted (all four
processes GREEN) and retry. (Before v2026.08.11 this surfaced as a misleading
`csrf_token` / "CSRF token may be invalid" error, which sent you looking at
authentication rather than at the inactive service.)

## Notes

- The GUID constants are stable on the same a4h image across restarts. They are delivered
  content, not generated at runtime.
- `ICFSERVLOC` is client-dependent (SAP client 001). If you switch clients, re-check.
- The steps above were verified on the standard `sapse/abap-cloud-developer-trial:2023`
  image: after activation `bw search '*'` returns delivered BW content (`0BCT_CB`, `0BW`,
  …) and the BW integration suites pass against infoareas such as `0BWTCT`. An earlier
  version of this note claimed that image has no BW Modeling API; that is not the case —
  the services are present but their ICF nodes ship inactive.
- This activation does **not** persist across Docker image recreations — only across
  container restarts (the HANA data volume is preserved).
- The Python integration suite performs these steps automatically when it finds BW down
  (`test/integration_py/bw_activation.py`), so you rarely need to run them by hand. It
  only does so for a system it can identify as the local throwaway trial; set
  `SAP_BW_AUTOACTIVATE=never` to turn that off.

## A demo data flow (lineage)

The trial ships queries but no DataSource, transformation or DTP of its own. This script builds one flow so that the
catalog's lineage can be seen and tested end to end:

```
DataSource ZERPL_DS_SALES (file source system ZERPL_FILE)
  -> transformation + DTP -> ADSO ZERPL_SAL -> CompositeProvider ZERPL_HCPR -> query ZERPL_Q_SALES
```

All in InfoArea `ZERPL_LINEAGE`; the ADSO uses the InfoObjects `0D_NW_SOLD`, `0D_NW_PROD`, `0CALDAY`, `0CURRENCY`
and `0D_NW_NETV` of the NetWeaver demo content, which have to be active.

```bash
export SAP_PASSWORD=...          # or run it where an .adt.creds lies
ERPL_ADT_BINARY=build/erpl-adt scripts/a4h/create_lineage_flow.py create    # keeps what exists
ERPL_ADT_BINARY=build/erpl-adt scripts/a4h/create_lineage_flow.py cleanup   # removes all of it
erpl-adt catalog sync flow.duckdb --sid A4H --infoarea ZERPL_LINEAGE
```

No data is loaded. The connection is `SAP_HOST`, `SAP_PORT`, `SAP_USER`, `SAP_CLIENT`, `SAP_PASSWORD`. The script stops
at the first refused logon.

**How the objects are made, and why.** BW Modeling REST on this release (SAP_BW 816) has no resources for
transformations and DTPs, and refuses to save source systems. So a console class
(`scripts/a4h/zcl_erpl_lineage_flow.clas.abap`, written to `$TMP`, run and deleted again by the script) creates the
InfoArea, source system, ADSO, DataSource, transformation, DTP and CompositeProvider with SAP-internal BW classes.
Those have no release contract: the class is verified on this trial only. The query is saved through
`/sap/bw/modeling/query`, which checks and activates it.

**What the catalog reads.** There is no TRFN or DTPA document to read on this release, and nothing to activate for
one: `/sap/bw/modeling` is served by `CL_ADT_WB_RES_APP` with one resource class per object type
(`CL_RSO_RES_*_APP`), and SAP_BW 816 has none for TRFN or DTPA (`CL_RSO_DTPA_REST_RES` is a repository tree node,
`CL_RSO_RES_TRFN_URI_BUILDER` only builds links). The discovery document lists no `trfn` or `dtpa` collection, and every
form of the URI answers 404 `ExceptionResourceNotFound`, message `SADT_RESOURCE` 002. BW/4HANA has these resources.
So when the route answers 404, erpl-adt reads the transformation and the DTP from BW's own tables over the ADT data
preview (`POST /sap/bc/adt/datapreview/freestyle`, read only): `RSTRAN`, `RSTRANT`, `RSTRANRULE`, `RSTRANRULET`,
`RSTRANFIELD`, `RSTRANRULESTEP`, `RSTRANSTEPCNST`, `RSTRANSTEPROUT`, `RSTRANSTEPMASTER`, `RSTRANGROUPT`, where a
transformation has such steps also `RSTRANSTEPODSO`, `RSTRANSTEPADSO`, `RSTRANSTEPUNIT` and `RSTRANSTEPIOBJ`, routine code
from `RSAABAP` (ABAP) and `RSTRANSTEPSCRIPT` (SQLScript), formulas from `RSFOBUEV001`, and `RSBKDTP`, `RSBKDTPT`. That gives every rule with its type, fields,
constant, formula, routine source and master data read, and the DTP's source, target, extraction mode and settings.
Process chains come from `RSPCCHAIN`, `RSPCCHAINT`, `RSPCCHAINATTR`, `RSPCTRIGGER` and `RSPCVARIANT`.
It does not give the DTP's filter, which BW keeps in the compressed cluster `RSBKCMD`, nor the fields of the source
and target structures that no rule uses. `scripts/ci/zerpl_completeness.sql` lists per hop what a synced catalog has:

```bash
duckdb -readonly flow.duckdb -f scripts/ci/zerpl_completeness.sql
```

The catalog takes the direction
of the data flow from the where-used service: `association=005` (receives data from) and `association=004` (sends data
to). The plain where-used list of an ADSO also names the transformation that writes into it, so it says nothing about
direction.

## Demo rows for the query

`ZERPL_Q_SALES` answers with nothing until `ZERPL_SAL` has data. Loading a flat file through the DataSource needs an
InfoPackage and a file on the application server, so a second console class writes 30 made-up rows straight into
the ADSO with BW's ADSO write API (`RSDSO_WRITE_API`) and activates them:

```bash
ERPL_ADT_BINARY=build/erpl-adt scripts/a4h/load_sales_data.py load      # idempotent: keeps the rows when they are there
ERPL_ADT_BINARY=build/erpl-adt scripts/a4h/load_sales_data.py status
ERPL_ADT_BINARY=build/erpl-adt scripts/a4h/load_sales_data.py cleanup   # deletes the ADSO's rows
erpl-adt bw run-query ZERPL_Q_SALES
```

The rows use existing customers (`0D_NW_CUST`) and products (`0D_NW_PROD`) of the NetWeaver demo content, days in
December 2026, EUR and USD, and amounts of 100 to 3000; no master data or SID is created. `load` deletes and writes
again when the ADSO holds anything else; `cleanup` writes the rows again with record mode `D`. The class
(`scripts/a4h/zcl_erpl_sales_data.clas.abap`) lies in `$TMP` only while it runs.
