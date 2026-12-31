# CLI Usage

`erpl-adt` is a CLI and MCP server for the SAP ADT REST API. It provides two-level command dispatch (`erpl-adt <group> <action>`) with support for both human-readable and JSON output.

## Global Flags

| Flag | Description |
|------|-------------|
| `--host` | SAP system hostname (default: localhost) |
| `--port` | SAP system port (default: 50000) |
| `--user` | SAP username (default: DEVELOPER) |
| `--password` | SAP password |
| `--password-env <var>` | Read password from env var (default: SAP_PASSWORD) |
| `--client` | SAP client number (default: 001) |
| `--https` | Use HTTPS |
| `--insecure` | Skip TLS certificate verification |
| `--json` | Output in machine-readable JSON |
| `--timeout <sec>` | Per-request read timeout in seconds (default: 600). Raise it for long classruns and ATC runs. |
| `--session-file <path>` | Persist session for lock/write/unlock workflows |
| `--color` / `--no-color` | Force or disable ANSI color output |
| `-v` / `-vv` | INFO / DEBUG logging to stderr |

Connection priority: explicit flags > `--password-env` > environment > `.adt.creds`
(via `login`) > defaults.

Every connection setting can come from the environment, under two spellings — the
`ERPL_ADT_` prefix wins over the `SAP_` one:

| Setting | Environment variables |
|---------|-----------------------|
| host | `ERPL_ADT_HOST`, `SAP_HOST` |
| port | `ERPL_ADT_PORT`, `SAP_PORT` |
| user | `ERPL_ADT_USER`, `SAP_USER` |
| client | `ERPL_ADT_CLIENT`, `SAP_CLIENT` |
| password | `ERPL_ADT_PASSWORD`, `SAP_PASSWORD` |
| language | `ERPL_ADT_LANGUAGE`, `SAP_LANGUAGE` |

A saved `.adt.creds` in the working directory still wins over nothing at all, but
loses to the environment — so an exported `ERPL_ADT_HOST` is never silently
ignored in favour of a stale cache.

Settings that only SNC uses (`SAP_SYSNR`, `SAP_SNC_*`, `SAP_MESSAGE_SERVER_*`,
`SAP_LOGON_GROUP`, also with the `ERPL_ADT_` prefix) are read from the environment
only with `--auth snc`. Without it they are ignored, because other SAP tools use
such names, too; `erpl-adt profile effective` shows them as
`ignored:environment:<variable>`. As a flag or in a configuration file they are an
error without SNC.

### Unknown flags

Every command checks its flags against the flags in its `--help` plus the
global flags above. A misspelled or unknown flag is an error (exit code 2) with a
suggestion when a known flag is close, and nothing is done:

```bash
$ erpl-adt source write ZCL_MY_CLASS --file src.abap --activte
Error: Unknown flag --activte for 'source write' (did you mean --activate?). Nothing was done; see 'erpl-adt source write --help'.
```

## Command Groups

### search -- Search for ABAP objects

```bash
# Search for classes matching a pattern
erpl-adt search ZCL_MY_* --type CLAS --max 20

# JSON output for scripting
erpl-adt --json search ZCL_MY_* --type CLAS
```

**API:** `SearchObjects(session, options)` -- `GET /sap/bc/adt/repository/informationsystem/search?operation=quickSearch&query=...`

### object -- Object CRUD operations

```bash
# Read object metadata and structure
erpl-adt object read /sap/bc/adt/oo/classes/ZCL_EXAMPLE
erpl-adt object read ZCL_EXAMPLE          # name resolution shorthand

# Create a new class
erpl-adt object create --type CLAS/OC --name ZCL_NEW --package ZTEST --transport NPLK900001

# Create RAP objects (write and activate their source after creation)
erpl-adt object create --type BDEF/BDO --name ZI_ORDER --package ZTEST --description "Order behavior"
erpl-adt object create --type SRVD/SRV --name ZORDER_SRV --package ZTEST --description "Order service"

# Bind an existing service definition; all four binding flags are required
erpl-adt object create --type SRVB/SVB --name ZORDER_BIND --package ZTEST --description "Order binding" \
  --binding-type ODATA --binding-version V4 --binding-category 0 --service-definition ZORDER_SRV

# Delete an object (auto-locks, then deletes)
erpl-adt object delete /sap/bc/adt/oo/classes/ZCL_OLD --transport NPLK900001

# Lock an object; prints the lock handle
erpl-adt object lock /sap/bc/adt/oo/classes/ZCL_EXAMPLE --session-file s.json

# Unlock it in the same session; LOCK_HANDLE is the handle the lock command printed
erpl-adt object unlock /sap/bc/adt/oo/classes/ZCL_EXAMPLE --handle LOCK_HANDLE --session-file s.json

# Run an ABAP console class (IF_OO_ADT_CLASSRUN)
erpl-adt object run ZCL_MY_RUNNER
```

**API:**
- `GetObjectStructure(session, uri)` -- `GET {objectUri}`
- `CreateObject(session, params)` -- `POST /sap/bc/adt/{creationPath}`
- `DeleteObject(session, uri, handle)` -- `DELETE {objectUri}?lockHandle=...`
- `LockObject(session, uri)` -- `POST {objectUri}?_action=LOCK`
- `UnlockObject(session, uri, handle)` -- `POST {objectUri}?_action=UNLOCK`

RAP creation uses the type-specific ADT XML media types. Service definitions are
created as definitions (`srvdSourceType="S"`). Service bindings require a binding
type, version, SAP category, and service-definition name; OData V2 and V4 with
categories `0` and `1` are covered by live integration tests. The initial service
entry uses version `0001`. Creation does not publish the service. The MCP tool
`adt_create_object` accepts the same fields as `binding_type`, `binding_version`,
`binding_category`, and `service_definition`.

### source -- Source code read/write

```bash
# Read source code (active version)
erpl-adt source read ZCL_MY_CLASS
erpl-adt source read /sap/bc/adt/oo/classes/zcl_test/source/main

# Read inactive version or a specific section
erpl-adt source read ZCL_MY_CLASS --version inactive
erpl-adt source read ZCL_MY_CLASS --section testclasses

# Open source in $EDITOR and write back changes
erpl-adt source edit ZCL_MY_CLASS --transport NPLK900001

# Write source code from a file (auto-locks, writes, unlocks)
erpl-adt source write ZCL_MY_CLASS --file impl.abap --transport NPLK900001

# Write and activate in one step
erpl-adt source write ZCL_MY_CLASS --file impl.abap --transport NPLK900001 --activate

# Activate several objects in one request - SAP activates some only together,
# e.g. a function group's main program with its group (exit 5 names them)
erpl-adt activate /sap/bc/adt/functions/groups/zfg/source/main /sap/bc/adt/functions/groups/zfg

# Run syntax check (exit 8 on an error); --version inactive checks what was
# written but not activated yet
erpl-adt source check ZCL_MY_CLASS
erpl-adt source check ZCL_MY_CLASS --version inactive
```

A failed activation says where each error is. The JSON keeps `error_messages` (the texts) and adds `messages`,
one entry per message with `type` and `text` and, when SAP names the place, `object`, `include` (`main`,
`testclasses`, `definitions`, ...), `line`, `column` and `uri`:

```json
{"activated":1,"failed":1,"error_messages":["Activation was cancelled.","Type \"ZCL_PRICINGX\" is unknown."],
 "messages":[{"type":"W","text":"Activation was cancelled."},
             {"type":"E","text":"Type \"ZCL_PRICINGX\" is unknown.","object":"ZCL_PRICING","include":"testclasses",
              "line":9,"column":23,"uri":"/sap/bc/adt/oo/classes/zcl_pricing/includes/testclasses", "description":"..."}]}
```

Text mode prints the same compiler style: `ZCL_PRICING testclasses:9:23: Type "ZCL_PRICINGX" is unknown.`
MCP `adt_activate` returns the same fields plus `passed`.

**API:**
- `ReadSource(session, uri, version)` -- `GET {sourceUri}?version=active`
- `WriteSource(session, uri, source, handle)` -- `PUT {sourceUri}?lockHandle=...`
- `CheckSyntax(session, uri, version)` -- `POST /sap/bc/adt/checkruns?reporters=abapCheckRun` (`chkrun:version` active|inactive)

### test / check -- ABAP Unit and ATC

```bash
# Run unit tests (by name or URI)
erpl-adt test ZCL_MY_CLASS
erpl-adt --json test ZCL_MY_CLASS

# Run ATC quality checks: without --variant the system check variant (ATC
# customizing, as in Eclipse); a variant the system does not know exits 2
erpl-adt check ZCL_MY_CLASS
erpl-adt check ZCL_MY_CLASS --variant FUNCTIONAL_DB_ADDITION
```

The JSON names the variant that ran (`variant`).

**API:**
- `RunTests(session, uri)` -- `POST /sap/bc/adt/abapunit/testruns`
- `RunAtcCheck(session, uri, variant)` -- variant: empty → `systemCheckVariant` from `GET /sap/bc/adt/atc/customizing` (DEFAULT if none); checked via `GET /sap/bc/adt/atc/checkvariants/{name}`; then worklist + run + get findings

### dump -- Runtime errors (short dumps, ST22)

```bash
# Newest runtime errors, of every user or of one (times are UTC)
erpl-adt dump list --max 5
erpl-adt --json dump list --owner DEVELOPER --since 2026-11-21T16:00:00Z

# What it was, where it terminated, and the source line to fix
erpl-adt dump show <id>
erpl-adt --json dump show <id> --full      # plus the whole formatted dump as `text`
```

`dump list` gives per dump `id`, `error` (the runtime error, e.g. `COMPUTE_INT_ZERODIVIDE`), `short_text`,
`program`, `user` and `time`. `dump show` adds `exception`, where the runtime terminated (`include`,
`include_line`, `event`, `main_program`) and the place in the source as ADT resolves it (`uri`, `line` -
read it with `source read`; absent when the program no longer exists). An id that does not exist exits 2.
`--user` is the login flag; the filter is `--owner`.

When `object run` (or MCP `adt_run_class`) ends in a short dump, the error is category `runtime_dump`
(exit 99) and its hint names the dump: `The run ended in runtime error COMPUTE_INT_ZERODIVIDE (Division by
0 ...) in ZCL_X=====CP. See where and why: erpl-adt dump show <id>`. The MCP tools are `adt_list_dumps` and
`adt_show_dump`.

**API:**
- `ListDumps(session, options)` -- `GET /sap/bc/adt/runtime/dumps?$top=N[&$query=and(equals(user,U))][&from=...]`
- `GetDump(session, id, full)` -- `GET /sap/bc/adt/runtime/dump/{id}` plus `/unformatted`, `/formatted`, `/summary`

### log -- Application logs, background jobs, OData errors; export and tail

```bash
erpl-adt log app --severity error --since 12h          # application logs (SLG1) with errors
erpl-adt log show 28724                                # one log with its messages
erpl-adt log jobs --status aborted --since 1d          # background jobs (SM37)
erpl-adt log gateway --since 1h                        # failed OData calls (/IWFND/ERROR_LOG)
erpl-adt log export --out logs.jsonl                   # also .csv, .duckdb; again: only what is new
erpl-adt log tail --severity error                     # watch, until Ctrl-C
```

Times are UTC; `--since` and `--until` take a date, a time or an age (`15m`, `2h`, `1d`). `--owner` filters by user;
`--user` is the login flag. An id that does not exist exits 2. An export whose sources could not all be read exits
with the code of the first error and says which one is incomplete. Fields, formats, continuing and limits:
[SAP logs](log-export.md). The MCP tools are `adt_list_logs` and `adt_show_log`.

`bw applog` is the list Eclipse shows for BW: the logs one user wrote in a time window (default: the logon user, one
day), without their messages. `log show <number>` has the messages of those logs, too.

**API:**
- `ListAppLogs`, `GetAppLogMessages` -- table `BALHDR` over the data preview, `GET /sap/bw/modeling/repo/is/applicationlog/{number}`
- `ListJobs` -- tables `TBTCO`, `TBTCP`, `TTZCU` over the data preview
- `ListGatewayErrors`, `GetGatewayError` -- `GET /sap/bc/adt/gw/errorlog?$top=N[&$query=and(equals(username,U))]`

### service -- Publish OData service bindings (SRVB)

```bash
# A service definition and a V2 binding over it, activated (see `object create` above)
erpl-adt object create --type SRVB/SVB --name ZORDER_BIND --package ZTEST --description "Order binding" \
  --binding-type ODATA --binding-version V2 --binding-category 1 --service-definition ZORDER_SRV
erpl-adt activate /sap/bc/adt/businessservices/bindings/zorder_bind

# Publish it: the V2 service then answers at /sap/opu/odata/sap/ZORDER_BIND
erpl-adt service publish ZORDER_BIND
erpl-adt --json service publish ZORDER_BIND --service-version 0001 --odata v2

# A V4 binding, and taking a service offline again (the binding stays)
erpl-adt service publish ZORDER_BIND4 --odata v4
erpl-adt service unpublish ZORDER_BIND
```

This is the Publish button of ADT's binding editor. The JSON has `binding`, `service_version`, `odata`,
`action` (`publish` or `unpublish`), SAP's `severity`, `short_text` and `long_text`, and `ok`. SAP answers a
job it refuses with HTTP 200 too; the verdict is the severity: anything but `OK` exits 5, with `--json` too
(the JSON still carries the texts). The name is the service name, which is the binding's name for bindings
`object create` makes (one service, version 0001). MCP: `adt_publish_service` / `adt_unpublish_service`
(`binding`, `service_version`, `odata`).

**API:**
- `PublishServiceBinding(session, name, version, odata)` -- `POST /sap/bc/adt/businessservices/odatav2/publishjobs?servicename=NAME&serviceversion=VERSION` (V4: `.../odatav4/publishjobs`), body `<adtcore:objectReferences>` with one `<adtcore:objectReference adtcore:name="NAME"/>`; answer `asx:abap/asx:values/DATA/{SEVERITY,SHORT_TEXT,LONG_TEXT}`
- `UnpublishServiceBinding(...)` -- the same against `.../unpublishjobs`

### transport -- Transport management

```bash
# List transports for a user
erpl-adt transport list --owner DEVELOPER

# Create a new transport
erpl-adt transport create --desc "Feature X implementation" --package ZTEST_PKG

# Show a request with its tasks and recorded objects (review before release)
erpl-adt transport show NPLK900001
erpl-adt --json transport show NPLK900001

# Release a transport
erpl-adt transport release NPLK900001
```

`transport show` accepts a request or a task number. JSON: `number`, `description`, `owner`, `status`,
`target`, `type`, `objects` (entries on the request itself) and `tasks` (each with its own `objects`); an
object entry has `pgmid`, `type`, `name`, `description` and `lock_status`. A number that does not exist
exits 2. The MCP tool is `adt_show_transport`.

**API:**
- `ListTransports(session, user)` -- `GET /sap/bc/adt/cts/transportrequests?user=...`
- `GetTransport(session, number)` -- `GET /sap/bc/adt/cts/transportrequests/{number}`
- `CreateTransport(session, desc, pkg)` -- `POST /sap/bc/adt/cts/transports`
- `ReleaseTransport(session, number)` -- `POST /sap/bc/adt/cts/transportrequests/{number}/newreleasejobs`

### package -- Package operations

```bash
# List package contents
erpl-adt package list ZTEST_PKG

# Check if package exists. The result carries `resolved_via`
# ("package_resource" or "search") reporting how existence was
# established -- releases without a per-package object resource
# (e.g. SAP_BASIS 7.40) are resolved through the information system.
erpl-adt package exists ZTEST_PKG

# Recursively list all objects in a package hierarchy
erpl-adt package tree ZTEST_PKG
erpl-adt package tree ZTEST_PKG --type CLAS          # filter by object type
erpl-adt package tree ZTEST_PKG --max-depth 10
```

**API:** `ListPackageContents(session, name)` -- `POST /sap/bc/adt/repository/nodestructure`

Note: SAP answers that endpoint with HTTP 200 and an empty body for both "the
package is empty" and "the package does not exist", so `package list` runs a
separate existence check before reporting a package as missing.

### ddic -- Data Dictionary operations

```bash
# Every column of a table or structure, with lengths and descriptions (default)
erpl-adt ddic table SFLIGHT
erpl-adt --json ddic table MARA
erpl-adt --json ddic table /BI0/ATCT_O4100
erpl-adt --json ddic table BAPIRET2

# Read the table only: no lengths, includes are named instead of expanded (fast)
erpl-adt ddic table SFLIGHT --no-resolve-types

# Print raw SAP XML response
erpl-adt ddic table SFLIGHT --raw

# Read CDS view source
erpl-adt ddic cds I_BUSINESSPARTNER
```

By default, `ddic table` lists every column the database table has: the fields of includes appear in
place and those of append structures behind them. Both are objects of their own, so the read costs one
request per structure, plus one per extensible object to ask for its appends. Lengths and descriptions
come from `/sap/bc/adt/ddic/dataelements/{name}`, one request per data element; built-in `abap.*` types
(e.g. `abap.curr(15,2)`) need none. `--no-resolve-types` skips all of this.

A column list that may be incomplete says so, as a warning on stderr and in the JSON. Each key is
present only when there is something to report:

| Key | Meaning |
|---|---|
| `unresolved_includes` | Includes that could not be read (or were not, with `--no-resolve-types`). Their fields are missing. |
| `unchecked_appends` | Objects whose append structures could not be looked up. Their fields would be missing. |
| `unparsed_statements` | DDL this version does not understand. |
| `unconfirmed_includes` | Customer includes (`CI_*`) that were probably never created; SAP's answer does not prove it. |
| `unresolved_domains` | Domains whose fixed values could not be read. |
| `unresolved_types` | Types without length and description. The column itself is listed. |

Old releases have no `/sap/bc/adt/ddic/tables`. The read then uses `/sap/bc/adt/ddic/structures`, which
serves tables there as well; `resolved_via` says which one answered (`table_resource` or
`structure_resource`). Such a system has no delivery class in the source, so `delivery_class` is empty.

**API:**
- `GetTableDefinition(session, name, resolve_types)` -- `GET /sap/bc/adt/ddic/tables/{name}`, on 404 `GET /sap/bc/adt/ddic/structures/{name}/source/main`; then, per include, `.../structures/{include}/source/main` and `.../structures/{name}/enhancement/elements`, and per unique field type `GET /sap/bc/adt/ddic/dataelements/{type}`
- `GetCdsSource(session, name)` -- `GET /sap/bc/adt/ddic/ddl/sources/{name}/source/main`

### data -- Data preview

```bash
erpl-adt data preview <object-or-table> [--type table|adso|infoobject|datasource] [--part <p>]
                      [--rows 100] [--columns a,b] [--where FIELD=VALUE ...]
```

The first rows of a table, view or BW object, read only. See [data-preview.md](data-preview.md), which
also covers the MCP tool `adt_data_preview` and `catalog webui --live`.

### discover -- Service discovery

```bash
# Discover available ADT services
erpl-adt discover services
erpl-adt discover services --workspace "Object Repository"
```

**API:** `Discover(session)` -- `GET /sap/bc/adt/discovery`

### mcp -- MCP server mode

```bash
# Start MCP server (JSON-RPC 2.0 over stdio)
erpl-adt mcp --host sap.example.com --port 44300 --https
```

The MCP server exposes all operations as tools for AI agent consumption via the Model Context
Protocol. Communication is line-delimited JSON-RPC 2.0 over stdin/stdout.

`initialize` negotiates the revision: the server speaks `2025-06-18`, `2025-03-26` and
`2024-11-05`, echoes the client's version when it is one of those, and otherwise answers
with the newest it supports. Results carry `structuredContent` alongside the text block,
the tools whose output a model must branch on declare an `outputSchema`, and every tool
declares `annotations` (`readOnlyHint` / `destructiveHint` / `idempotentHint`) and a
`title` — so a host can put a confirmation in front of `adt_delete_object` and not in
front of `adt_search`.

Use `--tools adt,bw,catalog` to expose only some tool families; the default is all of
them. The set is fixed for the process and identical for every connection to it.

`--catalog-db <file>` adds the `catalog_*` tools over a catalog file; with `--tools catalog` no SAP connection is
set up. See [the catalog over MCP](mcp-setup.md#the-catalog-over-mcp).

**Supported MCP methods:**
- `initialize` -- handshake and capability negotiation
- `tools/list` -- enumerate available tools
- `tools/call` -- execute a tool by name
- `resources/list`, `resources/read` -- the [MCP app](mcp-setup.md#mcp-apps) views of the catalog tools

#### HTTP transport and access control

```bash
erpl-adt mcp --http                       # POST /mcp on 127.0.0.1:8383
erpl-adt mcp --http --mcp-host 0.0.0.0 --mcp-port 9000 --auth-token-env ERPL_ADT_MCP_TOKEN
```

The tools behind this endpoint write to the connected SAP system, so who may call it
matters:

| Flag | Effect |
|------|--------|
| `--cors-origin <list>` | Comma-separated extra browser origins allowed to call `/mcp`. `*` allows every origin. |
| `--allowed-hosts <list>` | Comma-separated `Host` header values this server answers to, beyond loopback, IP literals and the bound address. A **browser** asking for any other host is refused with 403. `*` allows every host. |
| `-c, --config <path>` | YAML file whose `http:` block supplies any of these settings. |
| `--auth-token <tok>` | Require `Authorization: Bearer <tok>`; requests without it get 401 and run nothing. |
| `--auth-token-env <var>` | Read that token from an environment variable instead of the command line. |

Without `--cors-origin`, three kinds of request are allowed: those with **no `Origin`
header** (curl, the CLI, native MCP clients — not browsers), **same-origin** requests
(which is how the embedded web UI calls its own API, on whatever address it was reached
by), and **loopback** origins. Any other browser origin is refused with **403** — that is
the case where a page the developer merely visited could otherwise post writes to their
SAP system, and binding to `127.0.0.1` does not prevent it because the browser is already
inside the loopback boundary.

Origin validation alone does not stop **DNS rebinding**, which is why `--allowed-hosts`
exists. Once a page at `evil.example` makes `rebind.evil.example` resolve to `127.0.0.1`,
the browser believes it is talking to its own origin: the request arrives with `Host:
rebind.evil.example` and either a matching `Origin` or none at all, and both of those
satisfy the rules above — the attacker controls each side of the comparison. The `Host`
header is the half they cannot launder.

`--allowed-hosts` names the hosts this server answers to. Loopback names, IP literals (an
IP address has no DNS name to rebind, so `--mcp-host 0.0.0.0` reached at a LAN address
keeps working) and the address bound are always allowed. **Any other host is refused by
default** — no flag needed to be protected:

```bash
erpl-adt mcp --http --mcp-host 0.0.0.0 --allowed-hosts mcp.internal.example
ERPL_ADT_ALLOWED_HOSTS=mcp.internal.example erpl-adt mcp --http --mcp-host 0.0.0.0
erpl-adt mcp --http --mcp-host 0.0.0.0 -c erpl.yaml     # http.allowed_hosts
```

```yaml
# erpl.yaml
http:
  allowed_hosts: [mcp.internal.example, buildbox.corp]
  cors_origin: [https://catalog.example]
  auth_token_env: ERPL_ADT_MCP_TOKEN     # the variable's name, never the token
```

A server does not start with a config file that holds an unknown key (at the top level or under `http:`), a value of
the wrong type, or `http.auth_token`; nor with an empty `--auth-token` or `--auth-token-env`, or an empty
`ERPL_ADT_AUTH_TOKEN` / `SAP_AUTH_TOKEN` variable.

The check applies to **browser requests only** — those carrying an `Origin` or a
`Sec-Fetch-*` header. That is not a loophole: rebinding is a browser attack by
construction, `/mcp` accepts POST only, and a browser always sends `Origin` on a POST,
same-origin ones included. So no rebinding request can reach `/mcp` without announcing
itself, while curl, native MCP clients and server-to-server callers may go on addressing
the server by whatever hostname they like. Those requests do produce one note per distinct
host on stderr, since a browser using the same name *would* be refused.

**If you reach the server through a DNS name in a browser** — a reverse proxy, a container
name, a corporate hostname — name it once with any of the three forms above. A legitimate
browser at `http://buildbox.corp:8383` and a rebound one are identical on the wire, which
is why this is an allowlist and not a heuristic.

Authentication is off unless a token is configured. Binding beyond loopback without one
warns on stderr; `/healthz` never requires the token so liveness probes keep working. `/health` and `/metrics` are
404. Every answer says that it must not be framed (`X-Frame-Options: DENY`) or type-sniffed. Answers are compressed
with brotli (quality 4) for clients that accept it.

### abapgit -- Classic GUI objects from abapGit files

```bash
# Show what a deploy would change (no writes). Exit 0 when it could run - refusals
# are reported, not fatal - unless --strict; a file that cannot be loaded or a
# system that cannot be read always exits non-zero
erpl-adt abapgit status ./my-repo --package ZMY_APP --transport A4HK900146
erpl-adt abapgit status ./my-repo --package ZMY_APP --strict   # PR check: refusals fail

# Deploy a whole repository (folder with .abapgit.xml) or a single object file
erpl-adt abapgit deploy ./my-repo --package ZMY_APP --transport A4HK900146
erpl-adt abapgit deploy ./my-repo/src/zmy_status.doma.xml --package '$TMP'

# Overwrite objects that were changed in the system outside git
erpl-adt abapgit deploy ./my-repo --package ZMY_APP --transport A4HK900146 --force

# Export: refresh the objects already in <dir>, or name them explicitly
erpl-adt abapgit export ./my-repo --package ZMY_APP
erpl-adt abapgit export ./new-repo --package '$TMP' --object PROG:ZMY_REPORT,TRAN:ZMY01

# Delete what the files describe (reverse dependency order)
erpl-adt abapgit delete ./my-repo --package '$TMP'

# Remove your own helper classes left by interrupted runs (default: older than 60 min)
erpl-adt abapgit cleanup --older-than 10
```

| Flag | Meaning |
|------|---------|
| `--package <pkg>` | Target (root) package; sub-folders map to sub-packages like in abapGit |
| `--transport <request>` | Workbench request; required for transportable packages |
| `--dry-run` | `deploy`/`delete`: report only (same as `status` for deploy) |
| `--force` | `deploy`/`delete`: overwrite / delete objects changed in the system outside git (delete: also translations or documentation the files lack); `status`: preview a `deploy --force` |
| `--strict` | `status`, `deploy --dry-run`: exit with the most severe code of any refusal (6 drift, 9 missing `--transport`, ...) |
| `--object TYPE:NAME,...` | `export`: objects to export |
| `--master-language <lang>` | `export` into a new repository: master language (default `E`) |
| `--helper-package <pkg>` | Local package for the temporary helper class (default `$TMP`) |
| `--keep-helper` | Keep the temporary helper class (debugging; remove it with `abapgit cleanup`) |
| `--older-than <minutes>` | `cleanup`: only helpers last changed at least this long ago (default 60) |

JSON output (`--json`) has `command` (`deploy`, `status`, `export`, `delete`),
`dry_run`, and one entry per object with `type`, `name`, `package`, `action`
(`created`, `updated`, `unchanged`, `deleted`, `missing`, `exported`, `failed`,
`refused`, `skipped` - not attempted because a prerequisite failed), the written
(or, for `status`, planned) `parts`, SAP's `message`, `notes`, and for failures
`category` and `exit_code`; the top-level `exit_code` is the command's exit code
(and `error` names a local problem no object carries, e.g. an unwritable
`.abapgit.xml`). See
[abapgit-deploy.md](abapgit-deploy.md) for how it works, team/transport behaviour
and limitations.

### screen -- Disposable classic Dynpro screens

```bash
erpl-adt screen create --program ZJR66_HOST --screen 9001 --package '$TMP' \
    --fields HEADERNAME:Header:5:3:30,VALUE:Value:7:3:30
erpl-adt screen read --program ZJR66_HOST --screen 9001 --package '$TMP'
erpl-adt screen delete --program ZJR66_HOST --screen 9001 --package '$TMP'
```

Quick, throwaway screens with plain input fields (e.g. for tests). For complete
screens with flow logic, tabstrips, table controls and GUI status, use
`erpl-adt abapgit deploy`. The helper class always lives in a local package.

### bw -- what an object says about itself

```bash
# InfoObject: type, aggregation, exception aggregation (and its reference
# characteristic), unit, non-cumulative flows, compounding, attributes,
# master data / text / hierarchy settings
erpl-adt --json bw read-iobj 0D_FC_PRICE

# CompositeProvider: union and join nodes, part providers, field mappings
erpl-adt --json bw read-hcpr ZSALES_CP

# DataStore object: per field role, key, aggregation, unit; settings and model type
erpl-adt --json bw read-adso ZSALES

# Transformation with the source (ABAP or SQLScript) of its start/end/expert/field routines
erpl-adt --json bw read-trfn ZTRFN_SALES --with-routine-source
```

`bw read <type> <name>` shows the same detail (`IOBJ`: an `infoobject` block;
`TRFN` also takes `--with-routine-source`). What was not understood is in
`warnings`.
Exports (`bw export-area/-cube/-query`) read the InfoObjects their fields
refer to; `--no-iobj-details` skips that. A release that serves no document of
a type (NetWeaver BW: TRFN, DTP, RSDS) answers exit 2 with `route_missing`.

### catalog -- edges (MCP tools `catalog_edges`, `catalog_where_used`, `catalog_lineage`)

`catalog_edges {id, direction, kinds, max_results, cursor}` (served by `erpl-adt mcp --catalog-db` and
`catalog webui`) lists the direct edges of one entity, of every kind. `direction` is the direction of the stored
edge: `out` (default: edges from the entity) or `in` (edges to it). `kinds` keeps only these edge kinds (an unknown kind is an error), `max_results` defaults
to 50, and `next_cursor` continues while `has_more` is true. It is read-only and calls no SAP system.

Every edge these three tools return names both ends: `from_technical_name`, `from_object_type`,
`from_display_name`, `to_technical_name`, `to_object_type` and `to_display_name`. The three fields of an end that
is not in the catalog are `null`; `from_id` and `to_id` are always there.

`catalog_where_used {id, max_results, cursor}` lists what uses the entity, that is what is affected if it changes,
one hop. Data flow edges (`lineage`, `field_mapping`, `xref`, `elem-provider`, `hcpr_input`, and `uses` other than
from a function module) run from the source to its user, so these are the edges from the entity; all other edges
("from uses to") are the ones to it. Each edge names the user in `user_id`, `user_technical_name` and
`user_object_type`; the answer carries `relation: "used-by"`.

Only `catalog_stats` and `catalog_sync_status` carry the whole cache metadata (`schema_version`,
`cache_synced_at`, `cache_synced_scope`, `cache_last_run`). Every other catalog answer has `cache_synced_at`, and
`cache_last_run` only when that run was not `ok`.

Entities (`catalog_get`, `catalog_search` hits) carry `system_sid`, and `catalog_stats` reports `system_sid` with
`system_sids`: `system_sid` is `null` when the catalog is empty or holds several systems, which `system_sids` lists.

### catalog -- BW detail

```bash
# --include-raw-source keeps each definition's XML; --no-iobj-details reads no
# referenced InfoObjects; --with-routine-source adds routine ABAP
erpl-adt catalog build --sid A4H --infoarea 0D_NW_DEMO --db bw.duckdb --include-raw-source

# One entity: fields and, for BW objects, the `bw` block
erpl-adt --json catalog get bw.duckdb <id>
```

The `bw_*` tables are keyed by `entity_id`, so they join with `entities`,
`fields` and `edges` in DuckDB. Every row (but those of `bw_raw` and
`bw_unknown_parts`) also has a `definition` column: the typed JSON of what the row
stands for, e.g. `json_extract_string(definition, '$.name')`. It is empty for rows
written before schema version 4 until the object is read again.

`definition` holds what this version of `erpl-adt` reads, not the whole document:
parts of the BW schemas that no reader keeps yet (most of queries, DTPs and
transformations) are left out without a note. `schema_complete: false` and
`bw_unknown_parts` only concern names that are unknown to the schema, such as
those a newer release adds; their absence does not mean that everything was read.
For the whole document, use `--include-raw-source` (`bw_raw`).

The source of transformation routines is in the `abap_source`, `source_uri`
and `extracted` columns of `bw_trfn_routines` only, never in a `definition`. Despite its name `abap_source` also
holds SQLScript; `language` says `abap` or `sqlscript`. A routine whose source was asked for and could not be read makes
the sync `partial`, and a warning names its transformation.
A run without `--with-routine-source` keeps what an earlier one stored there.
`bw_provider_fields` holds what a provider's
element says itself; `fields` holds the effective values, including what comes
from the InfoObject (also in `bw_infoobjects`, join on `info_object`).

Process chains are objects of the type `RSPC`: a sync of an InfoArea stores every active chain that runs one of its
DTPs, the chains above it, and the subchains that load nothing (master data, housekeeping). `bw_chain_settings` says
what starts a chain, `bw_chain_steps` has a row per process: its `position` in the order (1 is the start), `step_type`
as SAP names it, the steps it waits for (`after_success`, `after_failure`), the `objects` it runs or works on, and for a
DTP what it loads. Runs, logs and run times are not read. A chain that loads several InfoAreas belongs to the first one
synced. Once stored it is read again even if it runs none of the DTPs any more, and is removed when SAP does not have
it. BW serves no document for chains, so they come from
the `RSPC*` tables over the data preview; a user who may not read these gets a `partial` run and a warning.

```sql
SELECT e.technical_name, s.position, s.step_type, s.load_source, s.load_target
FROM bw_chain_steps s JOIN entities e ON e.id = s.entity_id ORDER BY 1, 2;
```

`catalog webui --live` also lets the page of a BW query run it in SAP; see [bw-run-query.md](bw-run-query.md). `erpl-adt bw run-query` does the same from the command line.

### catalog -- lineage (MCP tool `catalog_lineage`)

`catalog_lineage` (served by `erpl-adt mcp --catalog-db` and `catalog webui`) walks the data flow of an entity,
downstream (`direction: down`, the default) or upstream (`up`): edges of kind `lineage`, `field_mapping`, `uses`, `xref`, `elem-provider` and `hcpr_input` (an InfoProvider
feeding a CompositeProvider). Structural relationships are not data flow and are not followed: foreign keys, CDS
associations, and the BW kinds `uses_iobj`, `attribute`, `compounding`, `unit_of`, `reference`, `exception_ref`,
`noncumulative_flow`, `stock_coverage`, `trfn_lookup` and `runs` (a process chain running a DTP or another chain). `catalog_where_used` still lists all of them.
A long chain comes in pages: while `has_more` is true pass `cursor` = `next_cursor` (`total_edges` counts the chain).

### catalog -- lineage diagram (`catalog lineage`, MCP tool `catalog_lineage_diagram`)

```bash
erpl-adt catalog lineage catalog.duckdb ZSDC01 > lineage.svg               # both directions, 3 hops
erpl-adt catalog lineage catalog.duckdb --id ZSDC01 --direction up --depth 8 --format json
```

The same data flow as `catalog_lineage`, upstream (negative `depth`) and downstream, with every node's BW layer as
its `lane`. Every edge has a short `label`, drawn on its line: `DTP load`, `transform`, `load`, `union`, `join` or
`input` (CompositeProvider), `provides` (query provider), `used by`, with the number of mapped fields where known.
`uses` from a function module is a dependency and is left out. At most 150 nodes and 300 edges
(`truncated`); upstream and downstream each get half of the room unless one needs less, and `omitted` counts what
was left out on each side. Over MCP an answer is kept below about 80000 characters: a large SVG is left out (`svg`
null, `reason` says so) and, if the nodes alone are too many, fewer are returned. `include_svg: true` returns
everything, `include_svg: false` never draws, `max_nodes` sets the number of nodes. The SVG is drawn by `anofox_plot_diagram` of the
[anofox_visualization](https://duckdb.org/community_extensions/extensions/anofox_visualization) DuckDB extension
(BSL-1.1; not part of erpl-adt). **By default erpl-adt downloads and loads it on first use**: if it is not on
disk yet, the first diagram (CLI, web UI or MCP call) installs this third-party native code from the DuckDB
community repository into the erpl-adt process. Set `ERPL_ADT_NO_EXTENSION_INSTALL=1` to only load an installed
one (nothing is downloaded); `ERPL_ADT_DUCKDB_EXTENSION_DIR` says where. A server (`catalog webui`, `mcp --http`)
installs without holding up other requests and remembers a failed attempt for 10 minutes (see
[extension downloads](proxies.md#duckdb-extension-downloads)). Without the extension
`renderer` is `none`, `reason` says why, and nodes and edges are still answered. In the SVG every node box has
`data-node="<entity id>"`, every edge `data-from` / `data-to`.

### catalog -- one field upstream (`catalog lineage --field`, MCP tool `catalog_field_lineage`)

```bash
erpl-adt catalog lineage catalog.duckdb ZERPL_Q_SALES --field 0D_NW_NETV          # text, one line per hop
erpl-adt --json catalog lineage catalog.duckdb ZERPL_Q_SALES --field 0D_NW_SOLD
```

Follows one field against the data flow over the edges that carry a field mapping: a query reads its fields from
its InfoProvider under their InfoObject names, a CompositeProvider maps the fields of its part providers
(`hcpr_input`), a transformation takes each source field in under its own name and gives it to the target fields
by its rules. Each hop names the entity, the field there and, under `via`, the edge and its mapping entry (`rule`,
`rule_type`, `formula`, `constant`, `lookup_object`). A field with several sources is followed to the one its value
comes from: an amount to the amount, not to its currency. `via.also_from` names the others (`role` is `unit` for a unit
or currency). The walk ends where no mapping goes on, for example at a
DataSource or at a rule with a constant; `complete` is false when `--depth` (default 10) stopped it. A field no
mapping leads into gives one hop and a `note`.

The web UI draws the same walk on an object's "Field lineage" tab with the MCP tool
`catalog_field_lineage_diagram` (`id` or `technical_name`, `field`, `direction` `up` / `down` / `both`, default
`both`, `max_depth`, default 10, `variant`). It walks breadth first, so a field fed by several rules shows each
source; a node is `<entity id>#<field>`, an edge names its `rule` (`direct`, `copied`, `renamed`, `formula`,
`constant`, `lookup`, `routine`, `time`, ...) and whether it `changes` the value, drawn as a thick line. Constants
written into a field are listed under `constants`; `hops` is the one way `catalog_field_lineage` answers. Without
the anofox extension `renderer` is `none` and the nodes, edges and hops are still there.

`catalog_lineage_edge` (`from_id`, `to_id`) answers what one arrow of the lineage picture stands for: its `fields`
(a row per target field and rule, with its source fields, rule type, formula, constant, lookup and routine code),
the transformation and its start, end and expert routines, or for a DTP its source, target, extraction mode and
settings and the transformation that maps its fields. An arrow without a field mapping has a `note` that says so.

### catalog -- export over MCP (`catalog_export`)

The contract of `catalog_export` for the stored catalog (MCP clients and the web UI).

Arguments, all optional:

| Argument | Meaning |
|----------|---------|
| `format` | `json` (default), `csv`, `openmetadata`, `mermaid` |
| `scope` | `{"infoarea": "..."}` or `{"package": "..."}`; default: everything |
| `system_sid` | Only the stored objects of this SAP system (`catalog_stats` lists them in `system_sids`). Not `sid`, which reads SAP now; giving both is an error |
| `include_curation` | default `true` |
| `offset`, `limit` | Objects to skip and to return, in id order. `limit` 0 or absent: no limit of its own |
| `max_chars` | Longest `text`. Default: about 35000 (38000 once escaped), so that the answer stays below about 80000. A page holds whole objects. With the default, an object that alone is longer is left out: the page is an empty document of the format asked for, `skipped` names the object's id and how to read it, and paging goes on; with an explicit value at least one object is returned. `0`: no limit |

`max_chars: 0` is honoured over HTTP only. That is what `catalog export` through a running server uses, and the web
UI, which also pages with `limit` and `offset` (1000 objects a call; Mermaid in one call) and joins the pages. Over stdio, `0` and values above 1000000 fall back to the default.

`structuredContent`: `text`, `filename`, `mime_type`, `entity_count` (objects in `text`), `total_entities` (objects
matching `scope` and `system_sid`), `truncated`, and only when `truncated` is true `next_offset` (pass it as
`offset`) and `hint`; a scoped export adds `scope_counts`. Each page is a complete file of its format: pages cannot
be concatenated as text, only their lists merged.

A `system_sid` or `scope` with no objects is a tool error. `erpl-adt catalog export` writes the whole file.

A scoped export (`--infoarea`, `--package`, `scope`) is self-contained for BW. SAP gives transformations, DTPs and
InfoObjects no InfoArea, so each object says why it is there in `scope_reason` (a column in CSV):

- `member`: listed in the InfoArea or package.
- `connector`: a transformation, DTP or InfoSource that loads into a member, and the source it loads from. How that
  source is loaded itself is not followed.
- `referenced`: InfoObjects (and what they refer to) and providers of another area that a member is built on.

`total_entities` counts all three, and `scope_counts` (JSON and `structuredContent`) says how many of each.
`catalog_stats {scopes: true}` answers the same per package or InfoArea and system as `scope_totals`
(`kind`, `system_sid`, `package_or_infoarea`, `members`, `total`), next to `scopes` (members per domain). In JSON,
`edges` only join exported objects; edges from a member to something outside, or from outside into a member, are in
`external_edges`. A package export of DDIC or CDS objects does not pull in other packages: see `external_edges`.

The `openmetadata` profile carries the curation unless it is left out: the definition as `description` (the SAP text
moves to `displayName`), the owner as `owners`, confidentiality and LoB as `tags` (`Confidentiality.<level>`,
`LineOfBusiness.<lob>`). With objects of several systems each `fullyQualifiedName` carries its object's own system,
`systemId` is empty and `systems` counts the objects of each (over the whole export, the same on every page).

### catalog -- curation (`catalog annotate`, MCP tool `catalog_annotate`)

Fields: `definition`, `owner`, `lob`, `confidentiality`. At least one must be given. `""` clears a field
(`--owner ""`, `owner: ""`, `{"owner": ""}`); a field that is not given stays. An unknown field, a value that is not a
text (also `null` or a bare `owner:` in YAML) and a confidentiality other than `Public`, `Internal` or `Confidential`
are errors, from YAML, `--id` and MCP alike. The level is read in any case and stored as written above.

Curation is not lost when SAP is read again. `catalog sync` and `catalog build --db` keep it on the objects they
write. When an object is no longer found, its curation is set aside in the catalog file (table `curation_orphans`)
and goes back onto it when an object with the same system, type and name is stored again. A sync warns about this, and
`catalog stats` lists it (`orphaned_curation_count`, `orphaned_curation`, the first 50).

### catalog -- sharing a file between processes

`mcp --catalog-db` over stdio opens the file only while it answers a call, so the CLI, `catalog webui` and a sync
can use it in between; while a server has it, the calls go through that server. An HTTP server holds the file for as
long as it runs. `catalog search --mode vss|hybrid` is refused while a server holds the file.

`mcp --catalog-db` starts although the file does not exist yet. The catalog tools answer with an error that says how to
create it, and work once it is there, without a restart. Such an HTTP server holds the file only while it answers a
call, like a stdio one.

Curation is attributed to `cli` from the command line, `web` from the web UI and `mcp` from any other MCP client,
unless `curated_by` says otherwise. Clearing every curation field removes the attribution too.

### catalog, login -- see the built-in help

`erpl-adt bw --help`, `erpl-adt catalog --help` and `erpl-adt login --help` list every action with its flags
and examples; the README has an overview of each (BW/4HANA modeling, Catalog, Installation).

### deploy -- Legacy deploy workflow

```bash
# Deploy from YAML config
erpl-adt deploy -c config.yaml
```

The deploy workflow is an idempotent state machine: `discover → create package → clone → pull → activate`.

## Exit Codes

| Code | Meaning |
|------|---------|
| 0 | Success |
| 1 | Connection / Authentication / Authorization / CSRF error |
| 2 | Package / NotFound error (also an unknown catalog entity or a `catalog sync` scope SAP does not have), or a usage error: unknown command or flag, missing argument, bad value, a name that exists in several types (JSON category `validation`) |
| 3 | Clone error |
| 4 | Pull error |
| 5 | Activation error, activation failed or its answer was unreadable (`activate`, `source write --activate`, `source edit --activate`, `bw activate`), `abapgit export` of an object without an active version, or SAP answered a severity other than OK (`service publish`, `service unpublish`) |
| 6 | Lock conflict |
| 7 | Test failure (`test`: a method failed, the test code does not compile, or a class setup failed) |
| 8 | ATC check error, or a priority-1 ATC finding (`check`) / an error from `source check`, or an object SAP did not check |
| 9 | Transport error |
| 10 | Timeout |
| 11 | Incomplete: `log export` could not read everything yet, or SAP does not have it any more. What was read is in the file |
| 99 | Internal error (JSON category `internal`), or a run that ended in a short dump (`runtime_dump`) |

5, 7 and 8 also report *outcomes*: the run worked, but what it found should stop a
script. They are the same in text and `--json` mode, and with `--json` the result
is still printed on stdout (`failed`/`error_messages`, `all_passed`/`total_failed`,
`findings`/`error_count`). ATC priority 2 and 3 findings and syntax warnings exit 0.

With `--json` errors are JSON on stderr, and the process exit code equals their `exit_code`.

An exit code 0 can come with warnings: a result that may be incomplete says so on stderr, or in the JSON where it has a
key for it (`warnings`, `truncated`, `unresolved_includes`, ...). JSON errors of an HTTP 404 carry `not_found`
(`object_missing`, `route_missing` or `unknown`), and a name that means several objects lists them in `candidates`. `catalog sync` exits 0 with
status `partial` when something could not be read (see `warnings`; `--resume` repeats the `incomplete_scopes`), 2 when a scope does not exist in SAP, and 1 with
status `failed` when nothing could be read. Interrupted by SIGINT or SIGTERM it exits 130 or 143.

HTTP 403 is classified by what the response carries, not by the status alone: a
403 with a SAP application error is not a token problem -- "currently
editing"/"locked by" is a lock conflict (6), anything else is an authorization
error (1). Only a bare 403 is treated as a CSRF failure.

## JSON Output

All commands support `--json` for machine-readable output. Tables are emitted as JSON arrays of objects. Errors are emitted as structured JSON to stderr.
