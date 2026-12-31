# erpl-adt

CLI and MCP server for the SAP ADT REST API — a single binary that talks the same HTTP endpoints Eclipse ADT uses. No Eclipse, no SAP NW RFC SDK, no JVM.

[![Build](https://github.com/datazooDE/erpl-adt/actions/workflows/build.yaml/badge.svg)](https://github.com/datazooDE/erpl-adt/actions/workflows/build.yaml)

Part of the [Datazoo](https://datazoo.de) ERPL family.

## What it does

- **Search and browse** ABAP objects, packages, data dictionary tables, CDS views
- **Read and write** source code with lock management and transport integration
- **Run tests** — ABAP Unit and ATC quality checks from the command line
- **Manage transports** — create, list, review (tasks and objects) and release transport requests
- **Look at the data** — preview the first rows of a table, CDS view, ADSO, InfoObject or DataSource ([data preview](docs/data-preview.md)), and run a BW query with its variables ([bw run-query](docs/bw-run-query.md))
- **SAP logs** — application logs, background jobs and failed OData calls: list, show, export to JSON lines, CSV or DuckDB, and tail ([SAP logs](docs/log-export.md))
- **Catalog** — a local DuckDB copy of ABAP, DDIC, CDS and BW metadata with search, lineage down to the single field, where-used and business context, in a web UI, a desktop app and over MCP
- **MCP server** — expose all capabilities to AI agents over JSON-RPC (MCP 2025-06-18, negotiating down to 2024-11-05)

Every command accepts `--json` for machine-readable output.

Having trouble connecting? Run `erpl-adt doctor --config sap.yaml` and follow the
[connection diagnostic guide](docs/doctor.md).
If discovery succeeds but a workflow fails, use
`erpl-adt doctor --capabilities --config sap.yaml --json`
to check search, BW discovery and the optional abapGit
ADT backend. The report separates advertised services from successful reads;
it does not infer write permission.

Already have a SAP GUI connection? Use `erpl-adt landscape list` and
`landscape import` to create a profile from local landscape XML. See the
[SAP GUI connection import guide](docs/landscape.md) for SNC, HTTP and shared
landscape examples. Direct Eclipse project import is not supported.

Connecting an MCP client? Use `erpl-adt setup mcp` to preview a launch configuration
for Claude Code, Claude Desktop, agy or Codex. See the [MCP setup guide](docs/mcp-setup.md).

## Installation

**Version compatibility:** the first-run walkthrough and the `profile`, `setup`,
and `doctor --capabilities` examples in this README require `v2026.12.03` or later.
Check an existing installation with `erpl-adt --version`.

The quickest way to run erpl-adt — without a manual archive download:

```bash
uvx erpl-adt --help
```

Or install permanently:

```bash
uv tool install erpl-adt
```

Alternatively, download the binary for your platform from the [latest release](https://github.com/datazooDE/erpl-adt/releases/latest), or [build from source](#building-from-source).

| Platform | Architecture          |
|----------|-----------------------|
| Linux    | x86_64                |
| macOS    | arm64 (Apple Silicon) |
| Windows  | x64                   |

## First successful connection

Choose your authentication method and create or import an explicit YAML profile,
then run doctor, discovery and one read before configuring MCP. Follow the
[first-run walkthrough](docs/getting-started.md) for executable Bash and PowerShell
steps, safe password input, X.509/SNC choices and paths that work from any directory.
Saving a login does not verify SAP access; MCP initialization alone does not either.
The walkthrough checks both CLI and MCP discovery/read before suggesting writes.

## In action

Find ABAP objects by name pattern:

![search demo](https://raw.githubusercontent.com/DataZooDE/erpl-adt/main/docs/demos/search.gif)

Read a data-dictionary table, with field types and check tables resolved:

![ddic demo](https://raw.githubusercontent.com/DataZooDE/erpl-adt/main/docs/demos/ddic.gif)

Read ABAP source code with built-in syntax highlighting:

![source demo](https://raw.githubusercontent.com/DataZooDE/erpl-adt/main/docs/demos/source.gif)

Browse a package recursively to enumerate everything it contains:

![package demo](https://raw.githubusercontent.com/DataZooDE/erpl-adt/main/docs/demos/package.gif)

### BW/4HANA Modeling

Search the BW catalog across ADSOs, composite providers, DTPs, transformations, and queries:

![bw search demo](https://raw.githubusercontent.com/DataZooDE/erpl-adt/main/docs/demos/bw-search.gif)

Inspect an ADSO's field structure, complete with the InfoObject each field maps to:

![bw adso demo](https://raw.githubusercontent.com/DataZooDE/erpl-adt/main/docs/demos/bw-adso.gif)

Export an InfoProvider's dataflow as Mermaid — pipe it straight into a renderer or commit it next to the model:

![bw mermaid demo](https://raw.githubusercontent.com/DataZooDE/erpl-adt/main/docs/demos/bw-mermaid.gif)

### Catalog web UI and desktop app

Search the catalog across all object types; the glossary explains the BW abbreviations:

![The catalog web UI: searching for sales across BW objects](https://raw.githubusercontent.com/DataZooDE/erpl-adt/main/docs/demos/catalog-search.png)

Follow the data flow from the DataSource through transformations, DTPs and DataStores to the queries, with what each step does on the arrows:

![The catalog lineage graph of a CompositeProvider, in lanes from source to query](https://raw.githubusercontent.com/DataZooDE/erpl-adt/main/docs/demos/catalog-lineage.png)

Select an arrow to see the fields it carries and the rule of each (direct, formula, constant, lookup, routine), or a DTP's settings. The **Field lineage** tab follows one field of a query back to the DataSource and forward to where it is used. With `catalog webui --live` an object page can also show the object's first rows, and a query's page can run the query.

Export a whole InfoArea or package, with everything its data flow needs, as JSON, CSV, OpenMetadata or Mermaid:

![The catalog export page with scopes and formats](https://raw.githubusercontent.com/DataZooDE/erpl-adt/main/docs/demos/catalog-export.png)

The same app runs as a desktop app and inside MCP clients that show apps; see the [catalog guide](docs/catalog-ui.md).

## Command examples after connection verification

Use the explicit profile from the [first-run walkthrough](docs/getting-started.md).
The commands below include writes: choose real objects and authorized operations.

```bash
# Use a stable connection profile for every command in this Bash session
adt() { "$ADT_BINARY" --config "$ADT_PROFILE" "$@"; }

# Check the connection before using SAP operations
adt doctor

# Search for classes matching a pattern
adt search 'ZCL_MY_*' --type CLAS --max 20

# Connect in a specific logon language (descriptions come back translated)
adt --language DE search T000 --max 1     # -> description "Mandanten"

# Read object metadata and source code
adt object read /sap/bc/adt/oo/classes/zcl_my_class
adt source read /sap/bc/adt/oo/classes/zcl_my_class/source/main

# Write source code (auto-locks, writes, unlocks)
adt source write /sap/bc/adt/oo/classes/zcl_my_class/source/main --file impl.abap

# Write and activate in one step
adt source write /sap/bc/adt/oo/classes/zcl_my_class/source/main --file impl.abap --activate

# Activate an object by name
adt activate ZCL_MY_CLASS

# Run unit tests and ATC checks (by name or URI)
adt test ZCL_MY_CLASS
adt check ZCL_MY_CLASS                  # the system check variant, as in Eclipse

# Create a transport request, review what it holds, and release it
adt transport create --desc "Feature XYZ" --package ZPACKAGE
adt transport show NPLK900042
adt transport release NPLK900042

# Browse packages and data dictionary
adt package tree ZPACKAGE --type CLAS
adt ddic table SFLIGHT
adt ddic cds I_AIRLINE

# Check syntax
adt source check /sap/bc/adt/oo/classes/zcl_my_class/source/main
```

## Claude Code plugin

erpl-adt ships a [Claude Code](https://claude.com/claude-code) plugin, so an assistant working on an SAP system
with you drives the CLI correctly — the right flags, `--json`, exit codes, transports. Install it in any Claude
Code session:

```
/plugin marketplace add DataZooDE/erpl-adt
/plugin install erpl-adt@erpl-adt
```

| Skill | Covers |
|-------|--------|
| `erpl-adt-setup` | Install, `login` and credentials, global flags, exit codes, MCP mode |
| `erpl-adt-develop` | Find, read, edit, check, write, activate, test, ATC, create, run console classes |
| `erpl-adt-transport` | Transports and the YAML deploy workflow |
| `erpl-adt-bw` | BW modeling: read, lineage, Mermaid/OpenMetadata exports, lock/save/activate |
| `erpl-adt-catalog` | Metadata catalog: build, sync, annotate, search, web UI |

| Command | Does |
|---------|------|
| `/erpl-adt:edit-activate-test` | Changes an ABAP object and reports activation, unit tests and ATC (judged by their JSON fields) |
| `/erpl-adt:release` | Shows a transport's tasks and objects, asks you to confirm the release, releases |

For SAP *data* in DuckDB, install the erpl plugin as well (`/plugin marketplace add DataZooDE/erpl` →
`/plugin install erpl@erpl`). `make check-plugin` checks every command line in the plugin against the built
binary's `--help`; to try local changes run `claude --plugin-dir ./plugins/erpl-adt`.

Read how an object behaves, not only that it exists: an InfoObject's aggregation, units, non-cumulative flows and
attributes (`bw read-iobj 0D_FC_PRICE`), a CompositeProvider's unions, joins and field mappings (`bw read-hcpr`), and
the same detail per field in `bw read-adso`. `catalog build --infoarea … --db` keeps all of it in `bw_*` tables.

## Full reference

Run `erpl-adt --help` for the complete command listing. Key commands:

```
SEARCH — Search for ABAP objects
  search <pattern>                        Search for ABAP objects
      --type <type>                       Object type: CLAS, PROG, TABL, INTF, FUGR
      --max <n>                           Maximum number of results

OBJECT — Read, create, delete, lock/unlock ABAP objects
  object create                           Create an ABAP object
      --type, --name, --package           (required)
      --description, --transport
      --responsible <user>                Person responsible (default: logon user)
  object delete <uri>                     Delete an ABAP object
  object lock <uri> --session-file <f>    Lock an object for editing
  object read <name-or-uri>               Read object structure
  object run <class-name-or-uri>          Run an ABAP console class (IF_OO_ADT_CLASSRUN);
                                          a short dump is named in the error hint
  object unlock <uri>                     Unlock an object

SOURCE — Read, write, and check ABAP source code
  source check <name-or-uri>              Check syntax
  source edit <name-or-uri>               Open source in $EDITOR and write back
  source read <name-or-uri>               Read source code
      --version <version>                 active or inactive (default: active)
      --section <section>                 main, localdefinitions, localimplementations, testclasses, all
      --color / --no-color                ANSI syntax highlighting
  source write <name-or-uri>              Write source code
      --file <path>                       Path to local source file  (required)
      --activate                          Activate the object after writing
                                          (not combinable with --handle: SAP
                                          refuses to activate a locked object)
      --optimistic                        Try lockless write first (pre-7.51 SAP)

ACTIVATE — Activate inactive ABAP objects
  activate <name-or-uri>

TEST / CHECK
  test <name-or-uri>                      Run ABAP unit tests
  check <name-or-uri>                     Run ATC quality checks
      --variant <name>                    ATC variant (default: the system check variant)

DUMP — Runtime errors (short dumps, ST22)
  dump list                               List runtime errors, newest first
      --owner <user>, --since <time>, --max <n>
  dump show <id>                          What it was, where it happened, the source line
      --full                              Add the whole formatted dump

LOG — Application logs (SLG1), background jobs (SM37), failed OData calls
  log app | log jobs | log gateway        List them, newest first
      --since <time|age>, --owner <user>, --max <n>, --severity, --status, ...
  log show <id>                           The messages, or the request and call stack
  log export --out <file>                 Append what is new to a .jsonl, .csv or .duckdb file
  log tail                                Print new entries as they appear

SERVICE — Publish and unpublish OData service bindings (SRVB)
  service publish <binding>               Publish the binding's OData service (after activate)
      --service-version <v>, --odata v2|v4  (defaults: 0001, v2)
  service unpublish <binding>             Remove the published service (the binding stays)

TRANSPORT — List, show, create, and release transports
  transport create --desc <text> --package <pkg>
  transport list [--owner <user>]           (default: the logon user)
  transport show <number>                   Tasks and recorded objects (review before release)
  transport release <number>

DATA — Read rows (read only)
  data preview <object-or-table>          First rows of a table, CDS view, ADSO, InfoObject or DataSource
      --type, --part, --rows <n>, --columns <a,b>, --where <FIELD=VALUE>
  bw run-query <QUERY>                    Run a BW query over RFC (optional erpl extension)
      --var <NAME=VALUE>, --rows <n>, --rfc-sysnr <nn>

DATA DICTIONARY — Tables and CDS views
  ddic table <name>                       Every column of a table or structure, includes and appends expanded
      --no-resolve-types                  Read the table only; includes are named, no lengths (fast)
      --raw                               Print raw SAP XML response
  ddic cds <name>                         Get CDS view source

PACKAGE — List contents and check package existence
  package exists <name>
  package list <name>
  package tree <name>                     Recursive BFS traversal
      --type <type>                       Filter: CLAS, PROG, TABL, INTF, FUGR
      --max-depth <n>                     (default: 50)

GLOBAL FLAGS
  --host, --port, --user, --password, --client
  --language <iso>                        SAP logon language (ISO, e.g. EN, DE; default: EN)
  --https, --insecure
  --json                                  Machine-readable JSON output
  --color / --no-color
  --timeout <sec>
  --session-file <path>                   Persist session for lock/write/unlock workflows
  -v / -vv                                INFO / DEBUG logging

BW, CATALOG, MCP, LOGIN — see the sections below and `erpl-adt <command> --help`

EXIT CODES
  0  Success           1  Connection/auth     2  Not found / usage error
  3  Clone error       4  Pull error          5  Activation failed
  6  Lock conflict     7  Unit test failed    8  ATC / syntax error
  9  Transport error   10 Timeout             99 Internal error

  5, 7 and 8 are outcomes, the same in text and --json mode: activate (failed > 0),
  test (a method failed) and check (a priority-1 finding) or source check (an error
  message) exit non-zero, and the JSON on stdout still says what failed.

  A usage error (unknown command or flag, missing argument, bad value) exits 2 with
  category "validation". With --json the exit code equals the error's exit_code.
```

## MCP server

erpl-adt includes a built-in MCP server (Model Context Protocol) that exposes all ADT operations as tools over JSON-RPC 2.0 on stdin/stdout. This lets AI agents search, read, write, test, and manage ABAP code directly. It negotiates 2025-06-18, 2025-03-26 or 2024-11-05 with the client, returns `structuredContent` as well as text, and annotates every tool as read-only, mutating or destructive.

Use the [first-run walkthrough](docs/getting-started.md) to verify actual SAP
reads through MCP, then generate a client launch entry from the same profile:

```bash
erpl-adt setup mcp --client claude-code \
  --executable /absolute/path/erpl-adt --profile /absolute/path/sap.yaml
```

Preview is the default; `--write` updates the client's file. The entry uses absolute
paths and never contains a password. Select `--client claude-desktop`, `agy` or `codex`
for those clients. Desktop apps and Codex do not pass your terminal's variables on, so
for them use a profile with a stored password: `--named-profile DEV` instead of
`--profile`. The [MCP setup guide](docs/mcp-setup.md) explains both routes and how to
verify them with `setup verify-mcp --clean-env`.

The `abapgit_status` (read-only), `abapgit_deploy`, `abapgit_export` and
`abapgit_delete` (destructive) tools are the [`abapgit` commands](#classic-gui-objects-from-git-abapgit-files)
with the same arguments (`path`, `package`, `transport`, `dry_run`, `force`,
`strict`, `objects`) and the same JSON report. They only read and write
repository files below one folder, `--abapgit-root <dir>` (YAML
`mcp.abapgit_root`, default: the server's working directory): relative paths
resolve against it, absolute paths are accepted only inside it, and `..`,
symlinks or a `.abapgit.xml` `STARTING_FOLDER` leading outside it are refused.
The record of what the server last deployed stays in the repository's `.git`
only when that git directory is inside the root; otherwise (a `.git` pointer
file leading out, no git work tree) the server keeps it in its own cache
directory, one per repository - never in a place the repository chooses:

```bash
erpl-adt mcp --host sap.example.com --abapgit-root ~/src/erpl-demo-repos
```

## Catalog

A unified, cross-domain (ABAP + DDIC + CDS + BW) metadata catalog, persisted in a single DuckDB file so search/lineage/where-used run in milliseconds instead of round-tripping SAP. Covers full-text + semantic (Gemini embeddings) hybrid search, end-to-end lineage stitching, a business-glossary overlay (definitions/owner/line-of-business/confidentiality) layered on top of the technical metadata, and incremental sync.

Every catalog command needs an explicit scope (`--package`/`--infoarea`) — there's no "catalog the whole system" default, because SAP has no call to enumerate every BW infoarea and ABAP/DDIC package search has no pagination, so a silent "everything" default risks quietly missing content past the result cap. Discover packages first with the regular `search` command:

```bash
erpl-adt search 'Z*' --type DEVC --json   # all custom-namespace packages
```

![The catalog web UI: a BW object with its definition, mappings, lineage and dependencies](https://raw.githubusercontent.com/DataZooDE/erpl-adt/main/docs/demos/catalog-object.png)

The [catalog guide](docs/catalog-ui.md) walks through the web UI and the desktop app.

**Build** — `erpl-adt catalog build` always builds the feed; add `--db` to persist it, `--format` to render it differently, both, or neither:

```bash
erpl-adt catalog build --sid A4H --package ZMY_PACKAGE --infoarea ZBW_AREA
# -> just a summary, nothing is written anywhere

erpl-adt catalog build --sid A4H --package ZMY_PACKAGE --db catalog.duckdb
# -> persists into a DuckDB file (full rebuild, replaces any prior content) —
#    this is the file catalog search/annotate/sync/webui all read from

erpl-adt catalog build --sid A4H --package ZMY_PACKAGE --db catalog.duckdb --embed
# -> also computes embeddings for semantic/hybrid search (needs GEMINI_API_KEY)

erpl-adt catalog build --sid A4H --package ZMY_PACKAGE --format mermaid
erpl-adt catalog build --sid A4H --package ZMY_PACKAGE --format openmetadata
```

`catalog build --db` is a single-shot, all-or-nothing write with no progress output and no resume — fine for a small scope. For anything large (thousands of packages, an hour-plus run), use `catalog sync` instead, even for the very first build:

```bash
erpl-adt catalog sync catalog.duckdb --sid A4H --package ZMY_PACKAGE
# [1/1] package ZMY_PACKAGE (elapsed 0m4s, ETA 0s)   <- one progress line per item, on stderr

# interrupted (connection drop, auth expiry, Ctrl-C)? every package/infoarea that was
# finished is committed — continue behind it instead of starting over:
erpl-adt catalog sync catalog.duckdb --sid A4H --package ZMY_PACKAGE --resume
```

A package or infoarea is committed as a whole: an interrupted run keeps the finished ones and nothing of the one in
progress, and says how many were committed. While one is read, a line every 25 objects shows that it moves.

Checkpoint/audit state (which items are done, whether the last attempt was interrupted) lives in the same DuckDB file as the catalog data — one artifact, no sidecar file to lose track of or leave behind.

The catalog file is written with DuckDB 2.0.1. A file that an earlier release wrote opens as before and keeps its storage format, so that release can still read it. A file that this release creates cannot be opened by older `erpl-adt` builds, nor by a `duckdb` CLI older than 2.0.

What a sync removes and keeps:

- An entity is removed only if this run listed its package or infoarea completely and did not find it. That covers sub-packages. It never happens on a resumed run.
- Whatever SAP failed to list, render or read keeps its stored data. The run ends with status `partial` (exit 0), and `warnings` says what is missing and `incomplete_scopes` what to repeat with `--resume`.
- A package or infoarea SAP does not have makes the command exit 2. A run that read nothing (wrong password, no
  connection, every scope missing or timing out) has status `failed`, exits non-zero, and does not leave a new catalog file behind.
- Ctrl-C or SIGTERM stops after the request in progress, records the run as `interrupted` and exits 130 or 143; a second signal stops at once.
- What you leave out (`--max-depth`, no `--resolve-ddic-types`) is kept too, but does not make the run partial. Without `--resolve-ddic-types`, the fields of includes and append structures, lengths and fixed values are not read; those an earlier sync stored stay.
- `--resume` needs the same options as the interrupted run. With nothing left to resume it starts a new sync.

Opening a catalog file migrates it to the current schema; an older erpl-adt can no longer write to it.

**BW detail** — for infoareas, fields carry role, key, aggregation and unit, every referenced InfoObject is read once and becomes an entity (`--no-iobj-details` skips that), and the `bw_*` tables hold how each object behaves. `--include-raw-source` also keeps each definition's XML, `--with-routine-source` the transformation routines' ABAP. `erpl-adt catalog get catalog.duckdb <id>` shows one entity with its `bw` block. A sync removes a referenced InfoObject once nothing in the catalog refers to it (only after a complete, not resumed run).

**Maintain:**

```bash
# Incremental sync — diffs against what's already stored, writes only the delta
erpl-adt catalog sync catalog.duckdb --sid A4H --package ZMY_PACKAGE
# Sync ok: +3 ~1 =250 -0 (scope: ...)   <- added, changed, unchanged, removed

# Curate business context — optional; the catalog works fine without it.
# Technical metadata gives you the *what* (a table's fields); this adds the
# *why* a human would write: what an entity means, who owns it, how
# sensitive it is. Turns a search for "procurement spend" into a real hit
# on 0PUR_VALUE even before anyone remembers what that technical name means.
# Never touches SAP — only writes to catalog.duckdb's overlay columns.
erpl-adt catalog annotate catalog.duckdb --id <entity_id> \
    --definition "Total procurement value" --owner "jane@example.com" --lob Procurement
erpl-adt catalog annotate catalog.duckdb --file overlay.yaml   # bulk, keyed by entity_id
```

**View:**

```bash
# CLI — fast, cache-only, no SAP round-trip
erpl-adt catalog search catalog.duckdb "procurement value"      # --mode hybrid needs --embed at build time and GEMINI_API_KEY
erpl-adt catalog get catalog.duckdb ZSDC01                       # one object with fields and BW details
erpl-adt catalog lineage catalog.duckdb ZSDC01 > lineage.svg     # data flow picture, see the guide
erpl-adt catalog lineage catalog.duckdb ZQ_SALES --field 0AMOUNT  # where one field comes from, rule by rule

# Web UI — search, browse, lineage, curate, sync status, feed export
erpl-adt catalog webui catalog.duckdb --port 8383   # then open http://127.0.0.1:8383/
erpl-adt catalog webui catalog.duckdb --live --profile dev   # plus data preview and running queries (uses SAP)

# MCP — catalog_search/catalog_get/catalog_lineage/catalog_where_used/... for AI agents
erpl-adt mcp --catalog-db catalog.duckdb --tools catalog         # stdio
erpl-adt mcp --catalog-db catalog.duckdb --tools catalog --http  # JSON-RPC over HTTP

# What is in the file, and all of it as a file — no SAP
erpl-adt catalog stats catalog.duckdb
erpl-adt catalog export --db catalog.duckdb --format csv --out catalog.csv   # json|csv|openmetadata|mermaid
```

### Connect an AI client to the catalog

No SAP connection or profile is needed. Let erpl-adt write the entry:

```bash
erpl-adt setup mcp --client claude-desktop --executable "$(command -v erpl-adt)" \
    --catalog-db /absolute/path/catalog.duckdb --write
```

or add it by hand (Claude Desktop `claude_desktop_config.json`, Claude Code `.mcp.json`):

```json
{
  "mcpServers": {
    "erpl-adt": {
      "command": "/usr/local/bin/erpl-adt",
      "args": ["mcp", "--catalog-db", "/absolute/path/catalog.duckdb", "--tools", "catalog"]
    }
  }
}
```

### One process per catalog

A DuckDB file is held by one process at a time. While `catalog webui` (or the desktop app, or `mcp --http`) serves a
catalog, it writes `<file>.server.json` next to it (readable by you only; it holds the port and the token, and is
removed on exit). `mcp --catalog-db`, `catalog search`, `get`, `lineage`, `annotate`, `stats` and `export` then ask that
server instead of opening the file. `catalog sync` and `catalog build --db` need the file for themselves: stop the server
first. `mcp --http` cannot serve a catalog that another process already serves. A stdio `mcp --catalog-db` opens the file only while it answers a call, so it can be started
first (Claude Desktop does) and the web UI, the CLI and a sync still work.

`mcp --catalog-db` also starts before the first sync has written the file: until then the catalog tools answer with an
error that says how to create it.

Both HTTP servers (`mcp --http` and `catalog webui`) refuse cross-origin browser requests
with 403 — a page you visit cannot post writes to your SAP system through them. Requests
without an `Origin` header (curl, native MCP clients), same-origin requests and loopback
origins are always allowed; add others with `--cors-origin`, and require a token with
`--auth-token` / `--auth-token-env`. Origin checking cannot see DNS rebinding, where the
attacker controls the `Host` too, so the `Host` is checked as well: loopback, IP literals
and the address bound are served, and a browser asking for any other name is refused until
you name it with `--allowed-hosts` (or `ERPL_ADT_ALLOWED_HOSTS`, or `http.allowed_hosts`
in a `--config` file). See [docs/cli-usage.md](docs/cli-usage.md#http-transport-and-access-control).

### Share the web UI safely

The catalog can hold table and field names, business definitions and owners, and anyone who reaches the API can
curate it. By default the server listens on `127.0.0.1` only. Before others get access:

1. **Require a token.** `export ERPL_ADT_WEBUI_TOKEN=$(openssl rand -hex 32)` and start with
   `--auth-token-env ERPL_ADT_WEBUI_TOKEN` (not `--auth-token`, which shows in the process list). In a terminal the
   server prints a link `http://host:port/#token=…`; when its output goes to a log, a token from the environment is
   left out and you add it to the address yourself. The part after `#` is never sent to the server, and the page removes it from the
   address bar and keeps the token for the tab. Without a link the page asks for the token.
2. **Bind deliberately.** `--host 0.0.0.0` (or one interface address) only together with a token.
3. **Terminate TLS in front.** erpl-adt speaks plain HTTP, so the token and the data travel readable. Put a reverse
   proxy with TLS before it, keep erpl-adt on `127.0.0.1`, and name the public host:

```bash
erpl-adt catalog webui catalog.duckdb --auth-token-env ERPL_ADT_WEBUI_TOKEN --allowed-hosts catalog.example.com \
    --cors-origin https://catalog.example.com
```

```nginx
server {
    listen 443 ssl;
    server_name catalog.example.com;
    ssl_certificate     /etc/ssl/catalog.pem;
    ssl_certificate_key /etc/ssl/catalog.key;
    location / {
        proxy_pass http://127.0.0.1:8383;
        proxy_set_header Host $host;
    }
}
```

The token is one shared secret: it does not tell readers apart. Edits from the web UI are recorded as `web`, from MCP
as `mcp`, from the CLI as `cli`.

The web UI ([`packages/erpl-adt-ui`](packages/erpl-adt-ui), compiled and embedded straight into the `erpl-adt` binary — see [Building from source](#building-from-source)) is **read-only against the cache except for curation**: Discover, the entity pages and Relationships all query the same fast `catalog_*` MCP tools the CLI and AI agents use; the Curate screen is the only one that writes, via `catalog_annotate`. There's no build/sync button — `catalog webui` doesn't hold a live SAP connection (except for the data preview and running BW queries when started with `--live`, see [docs/data-preview.md](docs/data-preview.md) and [docs/bw-run-query.md](docs/bw-run-query.md)), so building, exporting, and syncing stay CLI-only operations. The Sync Status screen shows past sync runs and cache health, and Export downloads the stored catalog, or one package or InfoArea of it, as JSON, CSV, OpenMetadata or Mermaid; where a `erpl-adt catalog build` command reads the same scope from SAP again, it is shown beside the download.

The same components also run in a Tauri desktop app (`apps/erpl-adt-desktop`) and as MCP apps inside an agent's chat.

## Classic GUI objects from git (abapGit files)

Dynpros, GUI status and titles, transaction codes, domains, data elements, text
pools and function modules have no ADT REST endpoint. `erpl-adt abapgit` deploys
them from **abapGit-format files** and exports them back byte-for-byte, so a
classic dialog application can live in git, be linted with abaplint and be
deployed headless from CI:

```bash
erpl-adt abapgit status ./my-repo --package ZMY_APP --transport A4HK900146   # what would change
erpl-adt abapgit deploy ./my-repo --package ZMY_APP --transport A4HK900146   # create/update + activate
erpl-adt abapgit export ./my-repo --package ZMY_APP                          # pull SE51/SE41 changes into git
```

Deploys are idempotent (unchanged objects are left alone), run in dependency
order (an object whose prerequisite failed is skipped), record changes on the
given transport, respect GUI locks, refuse to overwrite objects someone changed
in the system outside git (unless `--force`), and only touch customer objects.
`status` previews the same parts and refusals a deploy would hit and fails on
a file it cannot load, so it can gate pull requests (`--strict` makes every
refusal fatal). Under the hood erpl-adt calls the workbench
function modules SE51/SE41/SE93/SE11 use from a temporary console class in
`$TMP`. Details, the API table and limitations: [docs/abapgit-deploy.md](docs/abapgit-deploy.md).

This is unrelated to the `deploy` command below, which drives the abapGit
*backend installed inside SAP*.

## Deploy workflow

erpl-adt also includes the original `deploy` workflow for automated abapGit package deployment via YAML configuration:

```bash
cat > config.yaml <<EOF
connection:
  host: localhost
  port: 50000
  https: false
  client: "001"
  user: DEVELOPER
  password_env: SAP_PASSWORD

repos:
  - name: flight
    url: https://github.com/SAP-samples/abap-platform-refscen-flight.git
    branch: refs/heads/main
    package: /DMO/FLIGHT
    activate: true
EOF

read -r -s -p 'SAP password: ' SAP_PASSWORD; printf '\n'; export SAP_PASSWORD
```

After the password prompt finishes, run the deployment:

```bash
erpl-adt deploy -c config.yaml
```

The deploy workflow is an idempotent state machine: `discover → create package → clone → pull → activate`. Each step checks preconditions and skips if already satisfied. Re-running is safe. Supports multi-repo deployments with `depends_on` for topological ordering.

## Building from source

```bash
git clone --recurse-submodules https://github.com/datazooDE/erpl-adt.git
cd erpl-adt
# Use an existing bootstrapped vcpkg installation:
export VCPKG_ROOT=/absolute/path/to/vcpkg
make release
```

Requires CMake 3.21+, Ninja, a bootstrapped [vcpkg installation](https://github.com/microsoft/vcpkg) from a full,
up-to-date clone containing the `builtin-baseline` commit pinned in `vcpkg.json`,
and a C++17 compiler (GCC 13+, Apple Clang 15+, or MSVC 17+).
vcpkg is not included in this repository. The shell commands above are for Bash;
Windows users can use the release archive.

Linux builds also require MIT Kerberos development headers (`libkrb5-dev` on Debian/Ubuntu, `krb5-devel` on Fedora). The GSSAPI runtime is loaded on demand, so this does not add a mandatory runtime dependency for existing authentication modes. See the [HTTP Negotiate implementation and acceptance record](docs/development/http-negotiate-118.md).

macOS builds compile the pinned MIT Kerberos vcpkg port statically and use the system Kerberos framework for native credential caches. The build needs Autoconf, Automake, Libtool and pkg-config; the resulting binary does not require Homebrew Kerberos. Windows uses the system Kerberos SSPI package. See the [SSO configuration guide](docs/sso.md#http-negotiate--kerberos) for credential selection and the remaining acceptance limits.

The [catalog web UI](#catalog) is embedded into the binary from its committed build in `packages/erpl-adt-ui/dist/web`, so building from source needs no Node toolchain. After changing the UI, rebuild it first:

```bash
make ui         # builds the Lit kit — requires Node.js
make release    # embeds the build output via CMakeRC
```

To run the tests:

```bash
make test                          # Unit tests (offline, no SAP system needed)
make test-integration-py           # Integration tests (requires SAP system)
```

Live Python suites configured with `SAP_PASSWORD` share fixed SAP fixture names.
Only one may run at a time for the same OS user, including across worktrees. A
second run exits before contacting SAP; wait for the first to finish and retry.
The guard uses `~/.cache/erpl-adt/live-sap-tests.lock` and releases automatically
on process exit, including crashes. Do not delete the lock file. Offline suites
without `SAP_PASSWORD` are unaffected. This is a local guard: coordinate runs
from other machines or OS accounts against the same SAP system separately.


## Docker

The existing Docker packaging is not a supported first-run path: its recipe
references the obsolete `erpl-deploy` executable and there is no root Dockerfile.
Use the native binary installation above until the packaging is corrected.

## Feedback

If `erpl-adt` misbehaves or does something surprising, please
[open an issue](https://github.com/DataZooDE/erpl-adt/issues). ADT talks to real SAP
systems whose configurations we cannot reproduce here, so a report with your setup is
the fastest path to a fix — every human-readable error ends with that link for exactly
this reason.

If it saved you a trip through Eclipse, a star on the repo helps other people find it.

The first time you run `erpl-adt` interactively each day, a small banner says the same
thing. It never prints when output is piped, under `--json` or `--quiet`, or in CI.
Silence it with `DATAZOO_NO_BANNER=1`.

## Telemetry

erpl-adt collects anonymous, aggregate usage telemetry (feature usage, outcomes,
and durations) — never source code, object/package names, transport IDs, SAP
hosts/users, or error text. It is on by default and easy to disable:

```bash
erpl-adt --no-telemetry ...          # per invocation
export DATAZOO_DISABLE_TELEMETRY=1   # or DO_NOT_TRACK=1
```

See [TELEMETRY.md](TELEMETRY.md) for exactly what is collected and the privacy
contract.

Passwordless SAP connections support explicit HTTPS client certificates and an
RFC/SNC transport included in release binaries. RFC and SNC protocol support are
statically linked; SNC authentication additionally requires an operator-installed
SAP crypto provider. See [SSO configuration and acceptance tests](docs/sso.md)
for PEM and Windows certificate-store setup, SNC credentials, and build requirements.

For SNC connections selected through a message server, see [logon groups](docs/message-server.md).
For HTTPS through a corporate proxy or Windows PAC, see [proxy configuration](docs/proxies.md).

For problems, follow the [issue reporting and trace guide](docs/reporting-issues.md)
to capture a small reproduction and share diagnostics safely through GitHub.

## License

[Apache License 2.0](LICENSE) — Copyright 2026 Datazoo GmbH

Release binaries link a separate BSL 1.1 dependency for RFC/SNC. Its terms also
apply to RFC-enabled binaries; see [the dependency notice](third_party/erpl_proto/README.md).
Default public builds do not include that dependency.
