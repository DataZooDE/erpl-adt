# Changelog

All notable changes to `erpl-adt` are documented here. Versions follow `vYYYY.MM.DD` (the date of the
release); same-day re-cuts append `.N`. Earlier releases are described in their GitHub release notes.

## v2026.12.31.1

- **[feat]** `erpl-adt log` reads SAP logs with the login you already have ([guide](docs/log-export.md)): `log app`
  (application logs of every component, SLG1), `log jobs` (background jobs, SM37), `log gateway` (failed OData calls) and
  `log show <id>` (the messages, or the request and call stack).
- **[feat]** `log export` writes these logs and short dumps to JSON lines, CSV or DuckDB. Run again, it appends only what
  is new; the file itself holds the position. `--after` continues a rotated file.
- **[feat]** `log tail` prints new entries as they appear, with `--out` also to such a file.
- **[feat]** Exit code 11 (`incomplete`): `log export` could not read everything; the message says whether it comes later.
- **[feat]** MCP tools `adt_list_logs` and `adt_show_log` (read only).

## v2026.12.31

- **[fix]** `bw applog` and the MCP tool `bw_application_log` always returned an empty list on S/4HANA, because every entry
  of SAP's answer was dropped. They now return the log number, user, time, problem class and log object.
- **[fix]** The default time window of the application log was in local time, but SAP reads it as UTC: west of UTC the
  latest logs were missing.
- **[change]** That default window is one day instead of seven. SAP loads all messages of the window into memory, and a week
  of a busy user ended in HTTP 500 "No more memory available"; this error now has a hint.
- **[fix]** `bw export-area`/`export-cube`/`export-query` with `--out-dir` on a full disk exit 99 instead of 2 (usage error).

## v2026.12.29

- **[fix]** An exported `SAP_SYSNR` stopped every command without SNC with "SNC settings require --auth snc". SNC-only
  settings of the environment (`SAP_SYSNR`, `SAP_SNC_*`, `SAP_MESSAGE_SERVER_*`, `SAP_LOGON_GROUP`, also with the
  `ERPL_ADT_` prefix) are now ignored unless the authentication is SNC, and `erpl-adt profile effective` shows them as
  `ignored:environment:<variable>` (#153).
- **[fix]** With SNC, `SAP_SYSNR` no longer conflicts with a message-server route.
- **[change]** An SNC flag, or an SNC setting in a configuration file, is still refused without `--auth snc`; the message
  now names the setting and where it comes from.

## v2026.12.28

- **[fix]** Field lineage follows the value: a rule that takes an amount and its currency was traced to the currency.
  Units and currencies are now marked (`"role": "unit"` in `field_mapping`), and `via.also_from` of
  `catalog_field_lineage` names the fields the walk does not follow.
- **[feature]** Process chains in the catalog: `catalog sync` and `catalog build` of an InfoArea store the chains that run
  its DTPs as objects of the type `RSPC`, with what starts them (`bw_chain_settings`), their steps in order
  (`bw_chain_steps`) and edges of the new kind `runs`. The web UI shows them on a page of their own. Runs and logs are not
  read.
- **[feature]** SQLScript routines: their code is read on systems without the BW Modeling resources, too, and
  `bw_trfn_routines.language` says `abap` or `sqlscript`. The global part of a transformation's code is a routine of the
  kind `global`.
- **[feature]** Rules that read a DataStore object or translate units and currencies are read from the BW tables with what
  they look up. These have been tested with constructed data only.
- **[change]** A sync is `partial` instead of `ok` when SAP does not let the user read the process chains, a part of a
  transformation or DTP, or routine source that was asked for; a warning names what is missing, and what the catalog had
  of a transformation or DTP that is refused as a whole stays. A system without the data preview gets the warning only,
  as before for transformations.
- **[fix]** When a BW table could not be read (a timeout, an HTTP 500), the stored rules and routines of a transformation
  were deleted and the run was `ok`. Now they stay, and the run is `partial` and can be resumed.
- **[fix]** Transformations with more than 1000 rows in one BW table are read completely (they were cut without a word).
- **[fix]** Routine code missing in the BW tables is no longer replaced by the whole generated program.
- **[change] !** The catalog schema is version 5. Opening a catalog file for writing migrates it, and older `erpl-adt`
  releases can then not write to it.

## v2026.12.26

- **[docs]** The catalog guide covers the arrow panel, the Field lineage tab and `catalog webui --live`; the MCP
  guide names the tools that read SAP data (`adt_data_preview`, `bw_run_query`); the README lists data preview, running
  a query and field lineage.
- **[feature]** Web UI: an arrow of the lineage picture opens the fields it carries in a side panel (target field,
  source fields, rule, formula, constant, routine code); a DTP's arrow shows its source, target, extraction mode
  and settings. A new tab "Field lineage" on the relationship page traces one field both ways, drawn by anofox with one
  box per object and field, the rule on each arrow and a thick line where the value changes. MCP tools
  `catalog_lineage_edge` and `catalog_field_lineage_diagram`. The catalog tree names the query element groups
  (Queries, Calculated key figures, Restricted key figures, ...), and a transformation with a generated name is
  called by its source and target.
- **[feature]** Field lineage: `catalog lineage <db> <id> --field <name>` and the MCP tool `catalog_field_lineage`
  follow one field of a query back through CompositeProvider, DataStore object and transformation rule to the
  DataSource. A query's edge from its InfoProvider is now a `lineage` edge with the fields it reads.
- **[feature]** BW transformations and DTPs on systems without their BW Modeling resources (BW on NetWeaver, where
  `/sap/bw/modeling` answers 404): rules, fields, routines and DTP settings are read from the BW tables over the
  data preview. DTP filters cannot be read this way.
- **[fix]** Web UI: the line between an object page and its details panel runs the full height while the page
  scrolls, with its fold button at the bottom; a query's page no longer repeats its fields in a generic table below
  rows, columns and key figures.
- **[feature]** Data preview of tables, CDS views, ADSOs, InfoObjects and DataSources: `data preview`, the MCP
  tool `adt_data_preview`, and on the object pages of the catalog web UI with `catalog webui --live`
  (see `docs/data-preview.md`).
- **[feature]** Run a BW query: `erpl-adt bw run-query <QUERY> --var NAME=VALUE`, the MCP tool `bw_run_query`, and a
  "Run query" panel on a query's page with `catalog webui --live`. It runs over RFC with the optional `erpl` DuckDB
  extension (BSL-1.1), downloaded at runtime and never shipped with `erpl-adt`. See `docs/bw-run-query.md`.


## v2026.12.25.1

The `v2026.12.25` tag was never published (its macOS x86_64 build failed); this re-cut contains everything
listed under it.

- **[change] !** No macOS x86_64 (Intel) build any more: binaries and PyPI wheels exist for Linux x86_64, macOS
  arm64 (Apple Silicon) and Windows x64.
- **[fix]** The RFC/SNC transport is built from the current erpl-proto main line instead of a feature-branch
  revision.
- **[fix]** A connection selected through a message server is refused when the SAP system it reaches does not
  report the configured system ID (`--message-server-sid`). The check now runs in erpl-adt itself.

## v2026.12.25

- **[fix]** DuckDB's `json` extension is built in: the lineage diagram no longer needs to download it, so it
  is drawn on a machine without a cached copy as well.
- **[fix]** Ctrl-C or SIGTERM in `catalog sync` no longer kills the process when the request in progress takes more
  than 30 s: the run is recorded as `interrupted` and the exit code is 130/143.
- **[fix] !** A config file with HTTP security settings under `mcp:` or `connection:`, or an unknown key under `mcp:`,
  is refused instead of starting the server without them.
- **[fix]** An object too large for a `catalog_export` page leaves an empty page of the format asked for, not a CSV
  one. MCP tools refuse integers that do not fit instead of cutting them. `setup mcp --catalog-db` accepts a catalog
  that does not exist yet. An extension download ends after 5 minutes or 512 MiB.
- **[docs]** New catalog guide for the web UI and desktop app (`docs/catalog-ui.md`); the MCP setup guide covers the
  catalog, its tools, the MCP apps and the extensions; the architecture document covers the catalog and the UI.
- **[fix]** The HTTP servers compress answers at a fast brotli level (a catalog export took 48 s instead of 4 s), the
  catalog export reads in bulk, and the web UI's Export page lists its scopes from counts and downloads a large export
  in pages. `catalog_stats` takes `scopes: true`.
- **[fix] !** DuckDB extensions (`fts`, `vss`, `anofox_visualization`) are downloaded once with short timeouts, never
  by a command that only reads; `ERPL_ADT_NO_EXTENSION_INSTALL=1` covers all of them.
  `ERPL_ADT_DUCKDB_EXTENSION_REPOSITORY` names a mirror.
- **[fix] !** `catalog sync` in which every scope failed (timeouts) is `failed`. SIGINT and SIGTERM record the run as
  `interrupted` (exit 130/143). `cache_last_run` is the latest run, failed ones included; new
  `cache_synced_status`.
- **[fix] !** `mcp --http` and `catalog webui` refuse to start on unknown config keys, wrong types or an empty token.
  They send `X-Frame-Options`, `nosniff` and `Referrer-Policy`; `/health` and `/metrics` are 404.
- **[fix] !** `catalog export` with an InfoArea or package is self-contained: it brings the transformations, DTPs, load
  sources and InfoObjects of a BW scope, marks each object with `scope_reason`, and lists edges that leave the export
  in `external_edges` instead of `edges`. `total_entities` counts all of them.
- **[fix]** Curation is no longer lost: `catalog build --db` keeps it, and the curation of an object that a sync or
  build no longer finds is set aside and returns with the object (`catalog stats` lists it). "curated entities" counts
  every curated object, not only those with a definition.
- **[fix] !** `catalog annotate` and `catalog_annotate` reject unknown fields, calls without a field and unknown
  confidentiality levels (any case is accepted and normalised); `""` clears a field.
- **[fix]** The OpenMetadata export of the stored catalog carries the curation, and uses each object's own system in
  its fully qualified name.
- **[fix] !** BW query restrictions and filters show the offset to a variable: `0CALMONTH = ZPN_MONTH - 12`
  (before, the offset was dropped; offsets are now written with spaces, `0DAT - 2`). Structured selections carry
  `low_shift`/`high_shift`.
- **[fix]** `bw export-area`: every end of a dataflow edge is a node (`role: external` when it is no object of the
  export); `openmetadata` lists all InfoProviders, takes its lineage from the dataflow and names other ends in
  `externalEntities`; `mermaid` draws CompositeProviders as such and labels transformations and DTPs.
- **[fix]** `bw search --type` with a type the search does not index (e.g. `RSPC`, `HIER`) reports that instead of
  SAP's error page.
- **[fix] !** BW query variables show `default:` only for what their default values select; SAP's type hint
  (`default_hint`, e.g. "0000") is no longer printed as a default.
- **[fix] !** Filter and restriction texts name values by key, followed by the text: `IN (1514 "Berlin", ...)`.
  Structured restrictions carry `low_text`/`high_text`.
- **[fix] !** Catalog fields carry `formula` only for calculated and restricted key figures; variable settings and
  filter values are in `annotations.variable` / `annotations.selection`. `catalog_driver_tree` includes the object's
  own formula (run `catalog sync` again for catalogs written before).
- **[fix]** `catalog sync --no-iobj-details` keeps stored InfoObject descriptions; a MultiProvider gets no edge to
  itself; a name shared with an `RRCA` entry means the provider; `catalog export` JSON lists provider fields in column
  order with `ordinal`.
- **[feature]** Lineage edges carry a short `label` (`DTP load`, `transform`, `union · 12 fields`, `provides`,
  ...), drawn in the diagram and returned by `catalog_lineage` and `catalog_lineage_diagram`.
- **[fix] !** MCP `catalog_where_used` lists what uses an object. For data flow (`hcpr_input`, `xref`, `lineage`, ...)
  it listed the object's sources before: a provider now shows its queries and CompositeProviders, not its inputs.
  `catalog_edges` with `direction: "in"` still gives the edges to an object.
- **[fix] !** MCP catalog answers stay small by default: `catalog_export` returns about 35000 characters a page (was
  200000), `catalog_lineage` pages long chains (`cursor`), `catalog_lineage_diagram` leaves out a large SVG unless
  `include_svg: true`, and only `catalog_stats` and `catalog_sync_status` repeat the whole cache metadata.
- **[fix]** A cut lineage diagram keeps both sides and says how much is left out (`omitted`). Unknown
  `object_type`, `subtype`, `domain` and edge kinds are errors that list the valid values.
- **[fix]** `mcp --catalog-db` starts although the catalog file does not exist yet, so a client can be configured
  before the first sync. The catalog tools report the missing file per call and work once it is there.
- **[feature] !** An unknown flag is an error (exit 2) on every command; before, most commands warned and ran.
- **[fix] !** Usage errors (unknown command, missing argument, bad value, ambiguous name; JSON category `validation`)
  exit 2 like unknown flags; before they exited 99, or 1 for an unknown command. A bare group with `--json`
  exits 2 (it exited 0), and an unknown command with `--json` answers in JSON and names the right word.
- **[fix] !** The MCP `adt_*` tools take an object name or a URI, resolved as the CLI does (`adt_lock`, `adt_unlock`
  and `adt_delete_object` still take a URI). `adt_read_source` and `adt_write_source` accept an object URI and work on
  its main source. Unknown arguments, wrong types and out-of-range values are refused. `adt_list_transports` defaults
  to the logon user (was `DEVELOPER`). `adt_run_class` and `adt_unpublish_service` are marked destructive.
- **[fix] !** `object lock` needs `--session-file` (exit 2 without): the lock ended with the command.
- **[fix] !** Activation `activated` counts the activated objects (it counted SAP's messages: 0 on success, 1 on
  failure). `adt_run_class` and `object run` of a class without `IF_OO_ADT_CLASSRUN` are errors (`validation`), as is
  creating an object that exists. `adt_run_tests` with no test method answers `all_passed: false` and `tests_run: 0`.
  `adt_run_atc` waits 120 s for SAP (`timeout_seconds` changes it).
- **[fix]** `object create --type CLAS` (and other types with one subtype) is accepted.
- **[feature] !** `catalog sync` ends with status `failed` (non-zero exit) when nothing could be read, exits 2 for a
  package or InfoArea SAP does not have, and leaves no new file behind. MCP catalog tools answer an unknown entity with
  a tool error instead of an empty result, take `technical_name` as well as `id`, and `catalog_get` answers a bounded
  part of large entities (`sections:["all"]` for everything).
- **[feature]** One server per catalog is shared: other `mcp` and `catalog` commands go through it. New
  `catalog stats`, `catalog export`, MCP `catalog_export`, `setup mcp --catalog-db`, and a `#token=` link for
  `catalog webui --auth-token`.
- **[feature]** `catalog lineage` and the MCP tool `catalog_lineage_diagram` draw the data flow around an entity,
  from DataSource to query. The SVG comes from the optional `anofox_visualization` DuckDB extension (BSL-1.1),
  loaded at runtime and never shipped with `erpl-adt`; without it the nodes and edges are answered alone.
- **[feature] !** The catalog is stored with DuckDB 2.0.1 (was 1.4.3). Existing catalog files open and keep their
  storage format. Catalog files created by this version cannot be opened by older `erpl-adt` builds or by a `duckdb`
  CLI older than 2.0 ("Trying to read a database file with version number 999").
- **[fix] !** MCP `catalog_lineage` follows the BW data flow into CompositeProviders (`hcpr_input` edges), so the
  downstream of an ADSO now lists the CompositeProviders built on it and what they feed. Every client of the tool gets
  more edges than before for BW objects. Structural edges (`uses_iobj`, `attribute`, `unit_of`, `trfn_lookup`, ...) are
  still not followed.
- **[feature] !** The catalog web UI is rewritten as a Lit component kit (`packages/erpl-adt-ui`) that also serves
  a Tauri desktop app and MCP apps; Flutter is removed. `make ui` replaces `make webui`. The built assets are
  committed, so building `erpl-adt` from source needs no UI toolchain and every such build embeds the web UI.
- **[feature] !** `catalog sync` no longer writes an object that is stored as it was read, and reports these as
  `unchanged` (text: `+added ~changed =unchanged -removed`; also in `catalog_sync_status`). `changed` now counts real
  changes only; it used to count every object that was read again. The first sync of an existing catalog file writes
  every object once, and so reports them as changed.
- **[feature]** The catalog captures how BW objects behave: corrected field roles, keys, aggregation and units,
  referenced InfoObjects as entities, new edge kinds (also the delta key figure of value-change non-cumulatives,
  reference characteristics and stock-coverage time granularity), and dedicated `bw_*` tables (schema version 4, migrated in
  place). `--no-iobj-details`, `--with-routine-source`; `--include-raw-source` now stores BW definitions.
- **[feature]** Every option of a BW field (inline type, texts, local properties, navigation attributes, parameter,
  restriction, consumption view and field properties) is read for ADSOs, CompositeProviders, DataSources and
  transformations, shown by `bw read` and stored in the `definition` of the `bw_*` tables.
  `definition` holds what this version reads, not the whole document; routine ABAP source is only in the
  `bw_trfn_routines` columns.
- **[feature]** `catalog get <db> <id>`; `catalog_get` returns a `bw` block.
- **[feature]** The web UI shows the `bw` block on a BW tab (InfoObject, ADSO, CompositeProvider, transformation),
  marks incomplete definitions, and lists unchanged objects per sync run.
- **[feature]** `bw read-iobj`, `bw read-hcpr` and richer ADSO, query, transformation, DTP and DataSource readers;
  newer BW media types are negotiated.
- **[feature]** `catalog sync` removes InfoObjects that were only read because something referred to them, once
  nothing does (complete, not resumed runs, with InfoObject details).
- **[feature]** A definition understood only in part (a newer release) is used and flagged with a warning; one that
  cannot be read leaves what the catalog stored. `bw read` shows such warnings.
- **[feature]** Elements and attributes a newer BW release adds are kept under `extra` and named: `bw read` and
  `catalog get` say `"schema_complete": false` with `unknown_parts`, and `catalog build`/`sync` warn once per type.
  This concerns names unknown to the BW schemas only: parts the schemas know and no reader keeps yet are not flagged.
- **[feature]** MCP tool `catalog_edges` lists the direct edges of one entity, outgoing or incoming, with an
  optional kind filter and paging. It, `catalog_where_used` and `catalog_lineage` now give the technical name, object
  type and display name of both ends of every edge (`from_*`, `to_*`; `null` for an end not in the catalog).
- **[feature]** MCP `catalog_get` and `catalog_search` name the SAP system of an entity (`system_sid`), and
  `catalog_stats` the system or systems in the catalog (`system_sid`, `system_sids`).
- **[feature]** MCP `catalog_get` says who last changed an entity in SAP (`changed_by`), when the catalog knows it.

## v2026.12.05

- **[feature]** `setup mcp` also writes the configuration of agy (`~/.gemini/config/mcp_config.json`) and Codex
  (`config.toml`, appended, never rewritten); `--write` uses the client's own file where it is known, including Claude
  Desktop's on macOS and Windows (#134).
- **[feature]** `setup mcp --named-profile NAME` and `setup verify-mcp --named-profile NAME`: the client starts the
  server with a profile whose password is in the OS credential store, so no variable has to reach it (#134).
- **[feature]** `setup verify-mcp` names the variables it took from the terminal, and `--clean-env` starts the server
  with only what a desktop app or Codex passes on. Codex entries list the variables the server needs in `env_vars`.
- **[fix] !** `mcp` no longer exits when the credential is missing (password variable not set, keychain locked): it
  starts, and every SAP tool call returns an error naming the credential and the remedy. A desktop client showed the
  old exit only as "server failed" (#134).
- **[fix]** Named profiles work with KDE's KWallet: its Secret Service answer was rejected, so `profile enroll` and
  every login with a stored password reported the store as unavailable on KDE desktops (#134).

## v2026.12.03

- **[feature]** Named SAP profiles: `profile import|list|show|select|deselect|remove|effective`, with passwords in the
  native credential store (Linux Secret Service, macOS Keychain, Windows Credential Manager). `profile enroll` stores a
  password, `profile migrate` moves a legacy `.adt.creds` (#114).
- **[feature]** `setup mcp` previews or writes the launch configuration of Claude Code / Claude Desktop;
  `setup verify-mcp` starts the server, discovers SAP and reads an object (#113).
- **[feature]** `doctor --capabilities` checks with three read-only requests what the account can really use (#115).
- **[feature]** SNC connections through a message server and logon group (#116).
- **[feature]** HTTPS proxies (CONNECT) with bypass rules and separate credentials; on Windows also system/PAC routing
  with certificate-store authentication (#117).
- **[feature]** HTTP Negotiate (Kerberos) single sign-on on Linux, macOS and Windows, opt-in with an explicit service
  principal. Systems that omit the final Kerberos proof need `connection.negotiate_server_auth: tls` (#118).
- **[fix] !** HTTPS certificates are matched with OpenSSL's identity check: names are case-insensitive, a DNS name in the
  certificate takes precedence over the Common Name, and an IP destination needs an IP entry (#130).

**"Could not tell" is no longer reported as "absent", "empty", "clean" or "done" (#133).** A reported 404 on old ECC
systems led to an audit of every read, parser and verdict. Behaviour changes are marked with **!**.

- **[fix]** `ddic table` / `adt_read_table` work on releases without `/sap/bc/adt/ddic/tables` (old ECC), and read
  structures. `resolved_via` says which route answered.
- **[fix]** `ddic table` returns every column on every release: fields of includes and append structures, and types,
  fields and check tables in a `/NAMESPACE/` were dropped with exit 0. What is missing is named (`unresolved_includes`,
  `unchecked_appends`, `unparsed_statements`, `unresolved_types`, `unresolved_domains`); JSON carries `fixed_values`.
- **[fix]** A 404 says whether the object or the service is missing, or that SAP's answer does not tell, for ADT and BW.
- **[fix]** Lost work: `catalog sync` deleted entities it had failed to read (now status `partial`, with
  `incomplete_scopes` and `warnings`; `--resume` reads them again); `abapgit export` deleted the files of a program that
  exists only inactive (**!** exit 5); `source write <source URI> --section` wrote to the section of the URI;
  `source edit` deleted the edited file before a failing write.
- **[fix] !** A name that exists in several types stops with exit 99 and the list of URIs instead of taking the first
  hit (`object read MATNR`: data element and domain). Use the URI, or `--type` (new in `source write`).
- **[fix] !** Verdicts need proof: `test` exits 7 when test code does not compile or `class_setup` fails (new key
  `alerts`); `source check` exits 8 when SAP did not check the object; `activate` / `bw activate` exit 5 on an unreadable
  answer; `check` names checks that did not run (`warnings`, `checked_objects`) and uses the exit code of the cause;
  `transport list` and `package list` fail when their lookup fails.
- **[fix]** Catalog: all parameters of function modules (types in a namespace, `TABLE OF`, `REF TO`, ...) and all
  elements and associations of CDS definitions; warnings in every format; `catalog annotate` exits 99 on write errors.
  An embedding error no longer shows the Gemini API key.
- **[fix] !** `catalog sync` removes an entity only if this run listed its package (now including sub-packages) or
  infoarea completely, and keeps details it did not read. BW objects belong to the infoarea they were synced with; their
  ABAP package is the new `abap_package`. `--resume` refuses other read options and starts a new sync when nothing is
  open. Two DTPs on one transformation no longer abort the sync, and edges of removed objects go. Catalog files are
  migrated to schema version 2; an older erpl-adt can no longer write to them.
- **[fix]** MCP catalog tools: `catalog_lineage` follows every branch of the data flow (**!** no longer foreign keys or
  associations) and reports `truncated`; `catalog_where_used` pages; `cache_synced_at` is the last complete sync.
- **[fix]** BW: names in a namespace are encoded; media types come from discovery or from SAP's refusal (`bw lock` on
  InfoObjects, `bw read-query ckf|rkf|variable`); `bw xref --max`, `bw nodes --child-name/--child-type`, `bw search
  --status` and one-sided date filters work; `--simulate` and `--validate` no longer claim to have done something.
- **[fix] !** `bw search --infoarea` and `--depends-on-*` stop with exit 99 where SAP ignores them (they returned
  everything); `bw xref AREA <name>` lists the objects of an infoarea.
- **[fix]** BW exports and lineage: ADSO and DataSource fields are read; provider types are real instead of `CUBE`;
  `bw export-area` and `catalog build --infoarea` no longer contain objects of other infoareas; query filters keep
  operator, exclusion and variables; lineage uses the transformation of the DTP's own source and says when it is not
  complete; `--out-dir` works for names in a namespace.
- **[fix]** `abapgit deploy`: unknown rows in a function group file stop the deploy instead of deleting modules, and a
  changed short text of a function module is written.

## v2026.11.29.1

- **[fix]** Update the RFC/SNC transport to calculate handshake header lengths from
  the exported partner name. This fixes malformed handshakes for names whose
  length differs from the original test server and validates adjacent frame
  boundaries. SNC wire traces report framing metadata without misleading
  RFC_PRO truncation errors (DataZooDE/erpl-proto#111).
- **[fix]** Distinguish recognized gateway diagnostics and empty SNC setup replies
  from framing errors, retaining handshake round and APPC-function context.

## v2026.11.25

- **[feature]** Publish and unpublish OData service bindings (#104): `service publish <binding> [--service-version
  0001] [--odata v2|v4]` and `service unpublish ...`, what ADT's Publish button does - an activated V2 binding then
  answers at `/sap/opu/odata/sap/<binding>`. Text and `--json` output carry SAP's severity, short and long text;
  a severity other than OK exits 5. MCP `adt_publish_service` / `adt_unpublish_service`.

## v2026.11.22.1

- **[feature]** `abapgit deploy` deploys update function modules with immediate start (V1,
  `<UPDATE_TASK>1</UPDATE_TASK>`): like the RFC flag, ADT ignores the processing type on create, so the deploy sets
  `fmodule:processingType="update"` with `fmodule:updateTaskKind="startImmediate"` in the module's metadata under
  the lock (as SAP's own STATUS_UPDATE has them on A4H), and clears both when the files drop the flag. Other update
  kinds (2 delayed, 3 no restart, 5 collective) are still refused before anything is written, and so is a module
  that claims both REMOTE_CALL and UPDATE_TASK (#97).

## v2026.11.22

- **[feature]** `erpl-adt abapgit status | deploy | export | delete | cleanup` (#71): classic SAP GUI objects -
  programs with dynpros, GUI status and titles, text pools and variants, transactions, function groups, domains, data
  elements, translations and documentation - deployed from abapGit files in dependency order and exported back byte for
  byte. A drift check refuses to overwrite a change made in SAP that is not in git; `status` changes nothing. See
  `docs/abapgit-deploy.md`.
- **[feature]** `screen create | read | delete`: disposable classic Dynpro screens (#66).
- **[fix]** Leaving stateful mode closes the server-side stateful session (#70).
- **[fix]** `abapgit deploy` no longer reports every program of a run `failed` when one of them has a syntax
  warning (#95). SAP's activation checklist lists warnings with the errors; the deploy took a warning (e.g. "LT_OPEN is
  a table with an empty primary key") for a failed activation, and as it named no object, failed all programs - while
  all were active. Only errors count now. When the activation call itself ends with an exception, the error names it
  instead of being empty.
- **[fix]** `abapgit deploy` refuses an object whose short text is longer than its SAP field before writing it
  (#92) - like every other refused object; the rest of the repository deploys as usual: exit 8, naming the field
  and the limit (function group text 40, function module text 74, program title 70, data
  element labels 10/20/40 and texts 60/55, domain texts 60; translations too, counted in characters). Before, SAP
  cut the text on create, and every later deploy of the same files was refused.
- **[feature]** Runtime errors (short dumps, ST22) without SAP GUI (#89): `dump list [--owner U] [--since T]
  [--max N]` and `dump show <id> [--full]` (error, exception, short text, where it terminated, and the source
  `uri` + `line` to fix), MCP `adt_list_dumps` / `adt_show_dump`. When `object run` or `adt_run_class` ends in a
  short dump, the error is category `runtime_dump` (exit 99 as before) and its hint names the dump.
- **[feature]** A failed activation says where each error is (#90): `activate --json`, `source write --activate`
  and MCP `adt_activate` add `messages` (type, text, object, include, line, column, uri) beside the unchanged
  `error_messages`; text mode prints `ZCL_X testclasses:9:23: <text>`. Useful when several objects are
  activated together.
- **[feature]** `object create --type TABL/DS` creates dictionary structures (then `source write` the `define structure`
  source, as for TABL/DT); BAPI-like function module interfaces need them.
- **[feature]** `abapgit deploy` deploys remote-enabled function modules (`<REMOTE_CALL>R</REMOTE_CALL>`), which it
  refused before (exit 8). ADT ignores the RFC flag on create; the deploy sets it in the module's metadata under the
  lock, and clears it again when the files drop it.
- **[feature]** MCP `adt_activate`, `adt_run_tests`, `adt_run_atc` and `adt_check_syntax` report `passed` - the
  verdict the CLI turns into exit 5/7/8, from the same rules (#84). For `adt_check_syntax` the text block stays the
  message list; the structured content is `{result, passed}`.
- **[feature]** Invalid input - a bad flag value, a malformed transport number, an unknown `--version`, a
  misspelled flag on a strict command - is JSON error category `validation` instead of `internal`. The exit code
  stays 99 (#84). The strict-flag refusal is now a complete JSON error (category, exit code, escaped message).
- **[refactor]** `transport show` and MCP `adt_show_transport` share one JSON serializer (#84).
- **[feature]** `transport release <request>` (and MCP `adt_release_transport`) releases the logon user's open
  tasks first, then the request - SAP refuses a request whose task is still open. The released tasks are
  reported (`released_tasks`). Another user's open task stops the release before anything is released.
- **[docs]** `docs/abapgit-deploy.md`: a part erpl-adt cannot write is reported as `failed` with category `check`
  (exit 8), as the JSON says; `refused` is the word for drift, guard rails and namespaces.
- **[fix]** The MCP HTTP server (`mcp --http`, `catalog webui`) read request bodies without a limit - since a
  refused request is read to its end before its 403, a page on any origin could make it buffer an unbounded
  body. Bodies are limited to 16 MB (HTTP 413 above).
- **[feature]** MCP `adt_activate` takes `uris` to activate several objects in one request, as `erpl-adt
  activate a b` does; types and names are derived from the URIs.
- **[fix]** `transport release` accepted a non-empty answer it could not read as a release report as
  "Released"; it is now a transport error (exit 9) that points to `transport show`.
- **[fix]** `activate` said "activated 0, failed 0" (exit 0) when SAP had not activated (#82): for an object
  recorded on a request, SAP may answer with a pre-audit list ("activate these together?") instead. The list
  looks the same whether anything is inactive or not, so erpl-adt now checks the inactive objects: if the
  object or what SAP lists with it is inactive, it exits 5 naming them and the one `erpl-adt activate` call that
  activates them; otherwise it is "nothing to activate". `activate` takes several objects for that call, and
  a URI argument now carries its type - a function group's main program (`…/source/main`) is `FUGR/I SAPL<fg>`,
  which SAP needs to activate it.
- **[fix]** `transport release` (and the MCP tool `adt_release_transport`) said "Released" when SAP had refused
  the release: SAP answers HTTP 200 either way and puts the outcome in a release report. A report other than
  `released` - an open task, an inactive object, a failed export step - is now a transport error (exit 9) with
  SAP's reason, e.g. "Referencing task A4HK900227 not yet released".
- **[fix]** A Transport Organizer refusal had the wrong exit code: a request that does not exist (T100 TR 807) or
  an object already locked in another request (CTS_WBO_API 020, TK 247) came back as `internal` (99) or
  `authorization` (1). They are transport errors (exit 9), as documented, classified by T100 message class.
- **[fix]** `abapgit deploy` of a function group left its main program `SAPL<fg>` inactive, which blocks the
  release of the request it was recorded on. The main program is now activated with its group.
- **[fix]** `object create --type DEVC/K --software-component HOME --transport <req>` was refused by SAP with
  "Change recording must be activated for package ...": the package payload never asked for change recording,
  so no transportable package could be created. A package with a software component other than `LOCAL` now
  records changes (`pak:recordChanges="true"`); local packages are created as before.
- **[fix]** The MCP HTTP server (`mcp --http`, `catalog webui`) could lose its own 403: it refuses a foreign
  Host or Origin before reading the request body, and closing the socket with that body unread made TCP send
  a reset, so the client saw a dropped connection instead of the message naming `--allowed-hosts` /
  `--cors-origin`. Measured with a 2 MB body on Linux (16 of 20 refusals lost); on Windows it happened with a
  small one and failed the web UI smoke test in CI. A refused request with a body is now answered after the
  body is read, still before any handler runs.
- **[feature]** `transport show <number>` (MCP: `adt_show_transport`) lists a request's tasks and the object
  entries recorded on the request and on each task (`pgmid`, `type`, `name`, `description`, `lock_status`),
  so a release can be reviewed from erpl-adt (#76). A task number shows that task; a number that does not
  exist exits 2. `/erpl-adt:release` reviews the request with it instead of asking for SE09.
- **[fix]** Transport numbers whose system ID contains a digit (`A4HK900001` — the trial system is A4H) were
  refused as malformed (`TransportId`), among others by `abapgit deploy --transport`.
- **[docs]** A Claude Code plugin in `plugins/erpl-adt/` (install: `/plugin marketplace add DataZooDE/erpl-adt`
  → `/plugin install erpl-adt@erpl-adt`) with five skills (setup, develop, transport, BW, catalog) and two
  commands (`/erpl-adt:edit-activate-test`, `/erpl-adt:release`). `make check-plugin` (and CI, after the
  build) checks every command line in it against the binary's `--help` — spelling only.
- **[fix]** `check` never reported an ATC finding: the worklist parser looked for unprefixed elements and
  attributes, while SAP prefixes every one (`atcfinding:finding`, `atcfinding:priority`), so every run read as
  clean. Findings now carry the source position (`uri` = `…/source/main#start=line,col`) and the message.
- **[breaking]** Outcome exit codes in text and `--json` mode alike (#75): a failed activation exits 5
  (`activate`, `source write --activate`, `source edit --activate`, which used to print "Activated" anyway),
  a failing unit test 7 (`test`), a priority-1 ATC finding 8 (`check`), a syntax error 8 (`source check`).
  Scripts that ran these and read the JSON fields keep working, but no longer see exit 0 for such outcomes.
- **[fix]** `check` without `--variant` sent the literal `DEFAULT`, which does not exist on A4H; SAP ran other
  checks without a word, and they rate language-scope violations (BREAK-POINT, unreleased APIs) priority 2, so
  exit 8 never fired. It now runs the system check variant (`systemCheckVariant` from the ATC customizing, as
  Eclipse does; `DEFAULT` when none is set), a variant the system does not know is NotFound (exit 2) instead of
  running other checks, and the JSON names the variant that ran (`variant`). Same for the MCP tool `adt_run_atc`.
- **[feature]** `source check --version inactive` (and `version` on the MCP tool `adt_check_syntax`) checks
  source that was written but not activated yet; the default stays `active`.
- **[fix]** `source write --activate --json` prints one JSON object — `written` plus `activation` (`activated`,
  `failed`, `error_messages`) — instead of a success object followed by activation errors as text on stderr.
- **[docs]** README and `docs/cli-usage.md`: `transport list` takes `--owner` (not `--user`); the exit-code
  table lists 3, 4, 9 and 10; `docs/cli-usage.md` points to the `bw`, `catalog` and `login` help.
