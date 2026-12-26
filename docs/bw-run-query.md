# Running a BW query

`erpl-adt` can run a BEx query and return its result table: on the command line, as the MCP tool
`bw_run_query`, and as the "Run query" panel of the catalog web UI. It only reads data.

The query runs over **RFC** (BICS), not over the HTTP connection the ADT commands use. That is done by the
[ERPL](https://erpl.io) DuckDB extension.

## The erpl extension: what is downloaded

`erpl` is **not part of `erpl-adt`** and nothing of it is linked or shipped. It is fetched on your machine,
only when you use this feature:

| | |
|---|---|
| What | the `erpl` DuckDB extension, which unpacks `erpl_rfc`, `erpl_bics`, `erpl_odp`, `erpl_ape` and the SAP NetWeaver RFC SDK libraries next to itself. DuckDB's `httpfs` and `json` extensions come along, from DuckDB's own repository |
| From | `https://get.erpl.io`, HTTPS only. This is fixed in the program; no flag, variable or tool argument changes it |
| To | the DuckDB extension directory (`~/.duckdb/extensions`), about 600 MB |
| When | on the first `bw run-query`, or the first call of `bw_run_query` (also from the web UI). Starting `mcp` or `catalog webui`, and every other command, downloads and loads nothing |

**It is not signed by DuckDB.** `erpl-adt` accepts it on the strength of the HTTPS connection to `get.erpl.io`
alone. It is loaded into a separate in-memory DuckDB that allows unsigned extensions and holds nothing else;
the DuckDB of the catalog keeps refusing them. Whoever can write to the extension directory can replace the
files, as with any program of your user.

**License.** `erpl` is under the Business Source License 1.1 (DataZoo GmbH), which among other things does not
allow offering it to third parties on a hosted or embedded basis. Read its
[license](https://github.com/DataZooDE/erpl/blob/main/LICENSE) before you serve query results to others.

- `ERPL_ADT_NO_EXTENSION_INSTALL=1` forbids the download. `ERPL_ADT_DUCKDB_EXTENSION_DIR` names another
  extension directory, for example one filled in advance. Without the extension every run fails with a
  message saying so, and everything else works as before.
- `erpl` sends anonymous usage telemetry; it is switched off when `erpl-adt`'s own telemetry is off
  (see [TELEMETRY.md](../TELEMETRY.md)).

## Connection

Host (`--host`), client, user and password are those of the connection (flags, environment, profile,
`.adt.creds`). RFC additionally needs:

| Setting | Meaning |
|---|---|
| `--rfc-sysnr` / `SAP_RFC_SYSNR` | SAP instance number, default `00`; RFC connects to port `33<nn>`. An SNC connection's `sysnr` is used when this is not given |
| `--rfc-host` / `SAP_RFC_HOST` | Application server, when `--host` is not it (web dispatcher, proxy) |
| message-server route | Used instead of host and instance number when the connection has one |

Basic and SNC authentication work; X.509 and Negotiate do not. SAP trace files (`dev_rfc.log`) go to the
system temp directory unless `RFC_TRACE_DIR` says otherwise. After a failed logon a running server sends no
further queries, so that a wrong password cannot lock the user; restart it after fixing the credentials.

## Command line

```
erpl-adt bw run-query ZQ_SALES
erpl-adt --json bw run-query ZQ_SALES --var ZVAR_YEAR=2026 --var ZVAR_DATE=20260101..20260131 --rows 100
```

`--var` is repeatable; a name given twice selects both values; `LOW..HIGH` is an interval. Values are in SAP's
internal format (dates `YYYYMMDD`, keys with their leading zeros). Rows and columns are the query's own.
At most 1000 rows are returned, and each query is one RFC logon.

The table is the one BW answers with: total rows (`Result`, `Overall Result`) are rows of it, and
hierarchies add `..._HIER_LEVEL` columns. BW names the column of a structure without a technical name (for
example the key figures in the rows) by an internal ID; `erpl-adt` heads it with the structure's description
instead ("Key Figures") and keeps the ID as `id` of the column in the JSON. Where there is no description, or
another column already has that name, the ID stays the name. `--timeout` (seconds, default 120) bounds the
wait for SAP.

A mandatory variable without a value is an error of the call (category `validation`, exit code 2, a tool error
over MCP) that names the variables BW asks for: `no value for the mandatory variable(s) ZVAR_YEAR (Fiscal
year)`. A mandatory variable with a default value uses it when none is given.

## MCP

`bw_run_query` (read-only) is offered by `erpl-adt mcp` with a SAP connection. Arguments: `query`,
`variables` (a list of `NAME=VALUE`), `max_rows` (default 100). The answer is
`{query, columns, rows, row_count, truncated}`, cut to about 25k tokens.

## Web UI

```
erpl-adt catalog webui catalog.duckdb --live
```

`--live` is off by default; with it the page of a BW query has a "Run query" panel with the query's input
variables (and object pages offer the [data preview](data-preview.md)). It uses the SAP connection of the
environment (`SAP_HOST`, `SAP_USER`, ...), the profile or `.adt.creds`, and the flags. `--host` and `--port`
are where the web server listens, so SAP is named by `--sap-host` and `--sap-port` there. Anyone who can use
the page reads what that SAP user may read: beyond loopback `--live` requires `--auth-token` or
`--auth-token-env`. A running query makes the other requests to this server wait.
