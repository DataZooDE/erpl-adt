# Data preview

The first rows of a table, CDS view or BW object, read live through the data preview of the ADT API
(`POST /sap/bc/adt/datapreview/freestyle`, the route behind Eclipse's "Data Preview"; on a release
without it, `/sap/bc/adt/datapreview/ddic`). Read only. What you may see is what your SAP user may see.

```bash
erpl-adt data preview T000
erpl-adt data preview ZSALES --type adso --rows 20
erpl-adt data preview 0CUSTOMER --type infoobject --part texts --where LANGU=E
erpl-adt --json data preview MARA --columns MATNR,MTART --where MTART=FERT
```

- `--rows` 1 to 1000, default 100.
- `--where FIELD=VALUE` is an equality filter; repeat it for more (AND). No SQL is accepted: names
  are checked against the ABAP name pattern and values are quoted. A value is at most 253 characters,
  and one with several blanks in a row is refused: SAP's data preview collapses them.
- `--columns` and `--where` take the database column names, which in BW differ from the InfoObject
  names: `0CALDAY` is the column `CALDAY`, a custom `ZMAT` is `/BIC/ZMAT`. A preview shows them.
- `--timeout` applies; without it a preview gives up after 60 seconds.

## Which table is read

| Object | `--type` | Table | `--part` |
|---|---|---|---|
| Table, view | `table` | its own name | |
| ADSO | `adso` | `/BIC/A<name>2`, else `...1` | `active`, `inbound` (`1`), `changelog` (`3`) |
| InfoObject | `infoobject` | `/BIC/P<name>` (`OBJVERS = 'A'`) | `attributes`, `time-dependent` (`Q`), `texts` (`T`) |
| DataSource | `datasource` | the PSA table `RSTSODS` lists for it | the source system (required) |

A name starting with `0` is in `/BI0/` without the `0` (`0CUSTOMER` is `/BI0/PCUSTOMER`); `/NS/NAME`
is `/NS/PNAME`. Without `--type` the name is read as a table or view, and if there is none, as an ADSO
or InfoObject. Key figures have no master data, and a DataSource that has loaded nothing may have no
PSA table. Texts of a characteristic are not always language-dependent: then there is no `LANGU`
column to filter by.

## MCP

The tool `adt_data_preview` (read only) takes `object`, `object_type`, `part`, `columns`,
`where: [{field, value}]`, `rows` and `format`. The default `text` answer is a compact table with cells
cut at 60 characters and at most 60,000 characters; `json` gives columns and rows. It returns business
data to the model: give the MCP server a SAP user that may only see what the model may see.

## Catalog web UI and desktop app

The web UI works from the catalog file alone. To see data on the pages of ADSOs, InfoObjects,
DataSources, tables and CDS views, start it with a SAP connection (off unless asked for):

```bash
erpl-adt catalog webui catalog.duckdb --live --profile dev
```

Profiles, `.adt.creds`, `SAP_*` variables and the connection flags work as elsewhere, except that here
`--host`, `--port` and `--config` belong to the web server: name SAP with `--sap-host` and `--sap-port`.
The page loads rows only when
"Load preview" is pressed. With `--live` everyone who can reach the port reads SAP data with your
logon, so an address other than `127.0.0.1` needs `--auth-token` or `--auth-token-env`. Connect to
the system the catalog was built from; the preview names the system it reads.

The desktop app starts its own server without a SAP connection. To preview there, start
`catalog webui --live` yourself and attach the app to it (see
[the desktop README](../apps/erpl-adt-desktop/README.md#attach-to-a-running-server)).
