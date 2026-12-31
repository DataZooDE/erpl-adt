# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Git Commits and Pull Requests

Do NOT include `Co-Authored-By`, `🤖 Generated with Claude Code`, or any AI attribution lines in commit messages or pull request bodies.

## Project Overview

`erpl-adt` is a CLI and MCP server for the SAP ADT REST API — a single C++ binary that talks the same HTTP endpoints Eclipse ADT uses. It enables AI coding agents and human developers to search, read/write source code, run tests, manage transports, and more against ABAP systems. No Eclipse, no SAP NW RFC SDK, no JVM.

Part of the Datazoo ERPL family. Shares build conventions with flapi and library choices with erpl-web.

## Build Commands

```bash
make release          # Full release build (CMake + Ninja + vcpkg)
make test             # Run unit tests (Catch2, no SAP system needed)
make clean            # Remove the build directory
```

For faster rebuilds during development:
```bash
cmake --build build --target erpl_adt_tests   # Rebuild tests only
ctest --test-dir build --output-on-failure     # Run tests only
```

Build requires: CMake, Ninja, vcpkg (git submodule at `vcpkg/`). Checkout with `--recurse-submodules`.

## Architecture

```
main.cpp -> command_router -> {group handlers}
                                    |
         +---------+---------+------+------+---------+---------+
         v         v         v      v      v         v         v
      search    object    source  test   check   transport   mcp
      locking    ddic    packages abapgit activation  deploy_workflow
         |         |         |      |      |         |         |
         +---------+---------+------+------+---------+---------+
                                    v
                             i_adt_session <-- adt_session (cpp-httplib)
                                    |
                             i_xml_codec  <-- xml_codec   (tinyxml2)
```

All arrows point downward. No cycles. Every horizontal boundary is a pure abstract interface (abstract base class).

**Directory decomposition:** `include/erpl_adt/{core,adt,cli,mcp,config,workflow}` mirrors `src/`. This reflects compilation firewall boundaries — changes to `adt/` internals don't force recompilation of `config/`.

**Key components:**
- `core/types.hpp` — 11 strong types: `PackageName`, `RepoUrl`, `BranchRef`, `RepoKey`, `SapClient`, `ObjectUri`, `ObjectType`, `TransportId`, `LockHandle`, `CheckVariant`, `SapLanguage`
- `core/result.hpp` — `Result<T,E>` discriminated union + `Error` struct with `ErrorCategory` for exit codes
- `adt/i_adt_session.hpp` — Abstract HTTP session (`Get`, `Post`, `Put`, `Delete`, stateful sessions)
- `adt/i_xml_codec.hpp` — Abstract XML codec (legacy, used only by deploy workflow)
- `adt/{search,object,locking,source,testing,checks,transport,ddic}.hpp` — Operation modules, stateless free functions taking `IAdtSession&`
- `adt/{packages,abapgit,activation}.hpp` — Deploy/bootstrap operations (`packages` uses `IXmlCodec`; `abapgit` and `activation` use shared async protocol contracts)
- `cli/command_router.hpp` — Two-level dispatch: `erpl-adt <group> <action> [args]`
- `cli/output_formatter.hpp` — Human-readable table and JSON output
- `mcp/mcp_server.hpp` — JSON-RPC 2.0 server over stdio; negotiates MCP 2025-06-18 / 2025-03-26 / 2024-11-05
- `mcp/tool_registry.hpp` — Tool name → handler mapping, plus titles, annotations and output schemas
- `mcp/tool_metadata.hpp` — The reviewed read-only/destructive classification for every tool
- `mcp/http_security.hpp` — Origin allowlisting and optional bearer auth for the HTTP transport
- `config/config_loader.hpp` — Merges CLI args (argparse) + YAML (yaml-cpp) into `AppConfig`
- `workflow/deploy_workflow.hpp` — Idempotent state machine: discover → package → clone → pull → activate
- `workflow/lock_workflow.hpp` — Lock transaction orchestration for CLI auto-lock flows
- `src/adt/protocol_kernel.hpp` — Shared 202+Location async polling contract
- `src/adt/{xml_utils,atom_parser}.hpp` — Shared parser primitives for namespaced XML/Atom feeds

**XML parsing strategy:** Operation modules parse XML with tinyxml2 and shared parser helpers (`xml_utils`, `atom_parser`) to reduce duplicated namespaced traversal logic. `IXmlCodec` is preserved for legacy deploy workflow paths.

**Testing:** Hand-written mocks in `test/mocks/` implementing the abstract interfaces. No mocking framework. Test fixtures in `test/testdata/` are real captured Eclipse ADT XML traffic.

## Design Constraints

These are hard requirements, not suggestions:

- **C++17.** `-Werror` enabled — treat all warnings as errors.
- **No raw `new`/`delete`** — `unique_ptr`/`shared_ptr` only. No global mutable state.
- **No exceptions for expected failures.** Use `Result<T,E>`. Exceptions only for programming errors.
- **Strong types** for all domain concepts. Private constructors + `Create()` factory returning `Result<T, string>`. No sentinel values — use `std::optional`.
- **Constructor injection** for all dependencies. Every component testable in isolation via mock collaborators.
- **RAII everywhere** — HTTP sessions, CSRF tokens, lock handles (`LockGuard`).
- **Const-correctness** — all non-mutating methods `const`, all non-modified params `const&` or `string_view`.
- **No implicit conversions, no C-style casts, no `void*`.**
- **Public interfaces minimal.** Internal helpers in anonymous namespaces, never in headers.

## Common Pitfalls

- `Result<T,E>` name collides with member methods named `Result()` — rename to avoid ambiguity (e.g., `LockInfo()`)
- Strong types have no default constructors — aggregate init of structs containing them must use brace init with values
- `Error` struct's `category` field is `ErrorCategory` (NOT optional)
- Use explicit field assignment for multi-field structs, not aggregate init (triggers `-Wmissing-field-initializers`)
- `[[nodiscard]]` return values must be captured in tests

## ABAP Cloud Rules (important for agent-written ABAP code)

- **No MANDT in WHERE clauses:** `DELETE FROM table WHERE mandt = sy-mandt` → error "client field cannot be in WHERE condition". Use `DELETE FROM table.` — client filtering is automatic.
- **TABL/DT (transparent table) CDS source** requires four annotations before `define table`:
  ```abap
  @AbapCatalog.enhancement.category : #NOT_EXTENSIBLE
  @AbapCatalog.tableCategory : #TRANSPARENT
  @AbapCatalog.deliveryClass : #A
  @AbapCatalog.dataMaintenance : #RESTRICTED
  ```
  Missing any annotation → SAP returns HTTP 400 "Can't save due to errors in source; execute check for details".

## Dependencies (vcpkg)

| Port | Role |
|------|------|
| cpp-httplib[openssl] | HTTP/HTTPS client |
| tinyxml2 | XML parse + build |
| yaml-cpp | Config file parsing |
| argparse | CLI argument parsing |
| nlohmann-json | JSON for MCP protocol + CLI output |
| openssl | TLS |

Test dependency: Catch2.

## ADT Protocol Reference

CSRF: every mutating request needs `x-csrf-token`. Fetch via GET with `x-csrf-token: fetch` header. On 403 → re-fetch and retry once.

Async ops (pull, activation): return `202 Accepted` + `Location` header. Poll until `completed` or `failed`.

Stateful sessions: `X-sap-adt-sessiontype: stateful` header + `sap-contextid` cookie for locking/write operations. `LockGuard` RAII class manages the lifecycle.

Logon language: the connection language is chosen with the global `--language <iso>` flag (2-letter ISO, e.g. `EN`, `DE`; default `EN`). It is sent as the `Accept-Language` header (lower-cased), which SAP maps to the logon language — language-dependent text (object descriptions) then comes back translated. Threaded via `AdtSessionOptions::language` (a `std::optional<SapLanguage>`); also settable in YAML config (`connection.language`) and persisted in `.adt.creds`.

## Catalog Web UI

`packages/erpl-adt-ui` is a Lit component kit over the `catalog_*` MCP tools, in the style of Escurel. One set of components and design tokens (`design/tokens.json` → `scripts/gen_ui_tokens.py` → CSS plus a Lit `css` module) serves three hosts, each with its own esbuild target and transport:

| Host | Build output | How it reaches the tools |
|---|---|---|
| `erpl-adt catalog webui` | `packages/erpl-adt-ui/dist/web/` | HTTP, same-origin `/mcp` |
| Tauri 2 desktop app `apps/erpl-adt-desktop` | `dist/desktop/`, synced to `apps/erpl-adt-desktop/ui/vendor/` | Rust command, so the bearer token never reaches page JS |
| MCP apps (`ui://` resources) | `dist/mcp-apps/*.html`, single-file | SEP-1865 postMessage |

The web build is embedded into the `erpl-adt` binary via CMakeRC (vendored as the `third_party/cmrc` submodule) and served same-origin with the JSON-RPC catalog API — no separate static file server, no CORS setup.

```bash
make ui                  # npm ci, build the kit, sync the desktop bundle (needs Node) — after a kit change
make release             # embeds packages/erpl-adt-ui/dist/web
./build/erpl-adt catalog webui catalog.duckdb --port 8383   # blocks; open http://127.0.0.1:8383/

cd packages/erpl-adt-ui && npm ci && npm test && npm run typecheck
make ui-dod              # what the UI and MCP apps show must equal SQL (needs the duckdb CLI and pytest)
make ui-dod-browser      # the same in chromium
```

**Built assets are committed** (`dist/**`, `ui/vendor/**`), so the C++ build needs no Node toolchain. CI's `ui` job rebuilds them and fails if they differ from what is checked in. The build is deterministic and fails on any output that would load something from another origin. Components render catalog data through Lit templates only, never `unsafeHTML` / `innerHTML`.

In a tree without `packages/erpl-adt-ui/dist/web/index.html` at CMake configure time, `ERPL_ADT_HAVE_WEBUI` stays undefined and `erpl-adt catalog webui` still builds and runs, but serves a plain-text instructional message (`Run 'make ui' ...`) instead of the app. `ERPL_ADT_HAVE_WEBUI` is a PUBLIC compile definition on `erpl_adt_lib` (unlike `ERPL_ADT_TELEMETRY_ENABLED`) so `test/mcp/test_mcp_http_server.cpp` can assert on whichever behavior the current build actually has.

`McpHttpServer`'s `serve_webui` constructor parameter (default `false`) gates a catch-all `Get(".*")` route registered after `/mcp` and `/healthz`. It resolves the embedded `cmrc::embedded_filesystem` and falls back to `index.html` for any unmatched path — required because the app routes client-side (e.g. `/entity/<id>`), so a hard refresh or deep link must resolve client-side rather than 404.

`release.yaml` and `build.yaml` embed the committed web build on all 3 platforms (linux-x86_64, macos-arm64, windows-x64). `scripts/ci/webui_smoke.py` then starts `catalog webui` against a scratch DuckDB file and asserts the real app is served (`/` returns the kit's page, `/erpl-adt-ui.js` loads, the SPA deep-link fallback works), catching a silent embed failure before it ships — on every platform, not just one.

## CLI Verbosity

- Default: warnings only (quiet)
- `-v`: INFO-level logging (HTTP method + URL + status code)
- `-vv`: DEBUG-level logging (request/response headers, cookies, CSRF tokens)
- Logging uses `core/log.hpp` global logger (`LogInfo`, `LogDebug`, etc.) writing to stderr

Package existence (release-dependent): `/sap/bc/adt/packages/{name}` does not exist on
SAP_BASIS 7.40 — it answers 404 for *every* package there, so a 404 from it proves
nothing. `ResolvePackageExistence()` falls back to the repository information system
search (`objectType=DEVC/K`, exact name match), which is available on every release, and
reports which oracle answered via `resolved_via`. Never map that 404 straight to "does
not exist". Related: `nodestructure` answers HTTP 200 with an *empty body* for both
"package is empty" and "package does not exist", so it cannot serve as the oracle either
— those two states must be distinguished separately.

"Could not tell" is not "absent" (GitHub #35, #133). A 404 has two meanings, because releases
differ in the routes they serve. Measured on S/4 2025: an unknown route answers T100
`SADT_RESOURCE/002` with the *path* in `T100KEY-V2`; a missing class answers the same key with a
name there, so ID and number alone prove nothing; other missing objects answer `SWB_TOOL/025`,
`SEDI_ADT/005`, `DDIC_ADT_DDLS/002` and more. Old releases can send anything. Rules:
- Build a 404 error with `Error::NotFound(...)` or `Error::FromHttpStatus(...)`, never by hand: only they
  read the body. `Error::not_found` says what is proven (`ObjectMissing`, `RouteMissing`, `Unknown`).
- Create, delete or overwrite because something is absent only on `ObjectMissing`.
- If another route serves the same data, try it on *any* 404.
- A parser must hand back what it did not understand, and the caller must show it. A list that
  may be incomplete must not look complete, in any output mode.
- Names can be in a namespace: `ERPL_ABAP_NAME` in a regex, `UrlEncode` in a path.
`scripts/check_adt_patterns.py` (run by the `test/ci` suite) enforces the mechanical part;
`test_74_route_sweep.py` hides one route at a time and `test_68` compares columns with DD03L.

DDIC tables: old ECC has no `/ddic/tables`; `/ddic/structures/{name}/source/main` serves tables and
structures on every release seen. The DDL names includes (`[key] [group :] include x [with suffix s]
[extend f : remove foreign key]`, annotations even in the middle of it) but *not* append structures:
those come from `/ddic/structures/{name}/enhancement/elements`, and their source reads
`extend type t with a { }`. An include `CI_*` that does not exist is normal and has no fields.
`#NOT_EXTENSIBLE` objects have no appends with fields, so they are not asked.

BW content negotiation (every `/sap/bw/modeling/` route): a request that does not name
the object type's media type in `Accept` is answered with HTTP 415 ("Requested content
type */* does not match back-end content type ..."). cpp-httplib sends no `Accept` of its
own, so every BW call must set one explicitly — reads *and* mutations. The catalog lives
in `adt/bw_media_types.hpp` (`BwDefaultMediaType`), overridden by the discovery-resolved
type.

BW create (`POST /sap/bw/modeling/{tlogo}/{name}`) always parses a request body: an empty
one answers HTTP 500 "Object MODEL <name> not found", and the `copyFrom*` query parameters
do not fill it in — a copy is done by reading the source definition and POSTing it under
the new name. The target package travels in the body as `<adtcore:packageRef>`, not as a
`package` query parameter (which the discovery template does not advertise). ADSO bodies
need `schemaVersion=""` or the backend answers 500 "Attribute 'schemaVersion' expected".
Created objects exist only in the inactive (`m`) version until activated.

BW activation (`POST /sap/bw/modeling/activation`, or `/checkruns` to check without
activating) takes an **Atom feed with exactly one entry** — `CL_RSO_RES_ACTIVATION`
deserializes the body with `cl_atom_feed_prov->get_feed()`. The entry's `rel="self"` link
names the object; its `<atom:content>` must hold a `bwModel:checkProperties` element
(namespace `http://www.sap.com/bw/modeling`) whose `version`, `modelContent` and
`lockHandle` attributes are mandatory — `RSO_RES_ST_BW_CHECKRUN` is the transformation
that maps them. The mode comes from the *path*, not a query parameter, and there is no
async variant. The **type segment of the object URI must be lower case**:
`/sap/bw/modeling/ADSO/...` makes the backend dump with HTTP 500, `/adso/...` works.
Anything else answers HTTP 500 "Request cannot be deserialized". The response is an Atom
feed of check messages: severity in `bwModel:checkresult/@messageType`, text in the
entry's `<atom:title>`.

Reading the backend is the fastest way to settle a payload question: the ABAP source is
right there over ADT. `erpl-adt search 'CL_RSO_RES*'` finds the resource controllers, and
`GET /sap/bc/adt/oo/classes/<name>/source/main` (plus `/includes/implementations` for the
local classes) shows exactly what the deserializer expects — that is how the shape above
was established rather than guessed.

The create *verb* depends on the object type. ADSO creates with POST; the InfoObject
resource controller (`CL_RSO_RES_INFO_OBJECT`) implements only `get()`, so POSTing a name
that does not exist yet answers HTTP 404 "Resource IOBJ &lt;name&gt; does not exist" and PUT is
the create verb there — while PUT on a *new* ADSO answers 400 "Parameter version could not
be found". `BwCreateObject` therefore tries POST and retries with PUT on a 404, which reads
the answer off the system instead of hard-coding a verb for each of the 40-odd types.

Renaming a copied object must match whole names only: copying `0CALMONTH` with a plain
substring replace also renamed the referenced `0CALMONTH2`, and the copy then failed
activation with "Attribute ...2 not (actively) available".

Saving (`PUT`) addresses the **version segment**: `/sap/bw/modeling/{tlogo}/{name}/m`.
Without it the backend answers HTTP 400 "Parameter version could not be found", and
`?version=M` does not satisfy it either — which is why `bw save` had never worked.

A BW 404 has four measured forms: a T100 message (the object is missing), `SADT_RESOURCE/002` with
the path in `V2`, translated plain text ("No suitable resource found" - the running service has no such
path; the trial has no `/trfn`, `/dtpa`, `/cto`, `/jobs`), and an ICF HTML page (node inactive). Only the
first says "not found", only the last is a SICF problem. `FromHttpStatus` and `AddBwHint` tell them apart.

SAP logs (`log_reader.cpp`, `log_store.cpp`, `docs/log-export.md`), measured on A4H: `BALHDR-TIM_STMP` is the last save and moves
when a log grows; `BALDAT` is unreadable, so messages come from `/sap/bw/modeling/repo/is/applicationlog/{number}`, which
serves every log, not only BW, and answers 200 with an empty feed for an unknown one. It joins the four 50-character
parts of a free text with blanks (`JoinFreeText`). `/gw/errorlog` ignores `from`, its detail route is empty for client errors and
answers 200 with an empty form for an unknown id, so read the feed. Job times are in the zone `TTZCU-TZONESYS`;
convert with `dats_tims_to_tstmp` and `on_error`, but never filter on it (5 s instead of 0.3 s). Rules of the export: a
position moves only past what is written, else the log is in `retry` or a `:gap:` event says what is missing; every id is written
once; a file goes on by itself, also after a rotation. SAP checks no authorization for a single log and maps types A, E and X
to `Error` (`CL_RSO_RES_IS_LOGS`), so a 403 or 404 on the message route is about the service, never about one log.

BW paths come from `BwObjectPath`: the slashes of a namespaced name must be `%2F`, raw ones give 404 or
a dump. `bwsearch` reads neither `infoArea` nor (except for HANA objects) `dependsOn*`: a nonsense value
returns the same hits, so never send a filter because it "should" work. `repo/is/xref` limits with
`maxSize`, not `$top`. A 406/415 names the media type the system serves: reads repeat once with it, writes
only report it. `/infoprov/<missing>` answers 200 with an empty name. SAP_BW 7.5x serves no TRFN or DTPA
documents, so those two readers follow `docs/bw-protocol-spec.md` and are **not measured**.

BW definitions in the catalog (`bw_export.cpp`, `catalog_bw.cpp`, `catalog_sync.cpp`): two rules.
*Ownership*: edges read from the definition of an object are owned by `<id>#def` (`DefinitionOwnerId`),
dataflow edges by the object's id. A sync reads and replaces the two independently, so a failed
definition read must not claim `#def` and a failed where-used list must not claim the id.
*Understood in part is not the same as not read*: a reader that warns but recognises the core of a
document (`BwInfoObjectRecognised`, a CompositeProvider's view nodes) has the definition, and what is
gone from it leaves the store. An answer it does not recognise counts like a failed read: the stored
values stay, including what other objects inherit from it (`inherited_unknown`), and nothing else.

Auditing the BW surface is mechanical: list the calls, then probe each against a
*non-existent* object so nothing can be mutated, and read what comes back. HTTP 405
"Resource controller does not support method X" means the wrong verb; 415 names the type
the route serves; 400 names the missing parameter. That sweep found `bw validate` (GET on
a POST-only route, and `action=validate` is not one of the accepted actions — they are
exists / new / standard_transport / is_plannable), `bw qprops` (serves
`infoprov_query_props`, not the `rulesQueryProperties` discovery advertises, and needs an
`infoprovider`), `bw applog` (username, starttimestamp and endtimestamp are all mandatory)
and `bw move` (the endpoint executes moves and never had a listing). A clean `bw validate`
answers 200 with an *empty body* — that is the success case, not a malformed response.

Several ADT endpoints answer HTTP 200 for a target that is not there, and the answer reads
like success: `classrun` returns "Object X of type CLAS does not exist." as its *console
output*, an ATC run returns an empty finding list (indistinguishable from "clean"), a test
run returns `all_passed: true` with "no test methods", and a transport release accepts the
job without validating the number. SAP's wording is translated, so matching on it is
fragile — `EnsureObjectExists` (adt/object_exists.hpp) does a plain GET first, and every
one of those commands calls it before acting.

Verdicts need proof, not the absence of complaints: a check run report has status `processed` or
`notProcessed`; an ATC worklist lists every object it checked, so an empty list means nothing was checked;
ABAP Unit reports test code that does not compile at *program* level and a failed `class_setup` at *class*
level; "nothing to activate" is `checkExecuted` and `activationExecuted` both false without messages.

The live suite restarts SAP to switch BW on only when the client saw the answer of an inactive ICF node.
Run it with `SAP_BW_AUTOACTIVATE=never` when others use the system.

Not verifiable on the a4h trial: the **abapGit ADT backend is not installed** —
`/sap/bc/adt/abapgit` answers 404 and abapgit appears nowhere in the ADT discovery
document. So `abapgit.cpp` and the `deploy` workflow that drives it have never been
measured against a live system, and the audit that swept BW, the ADT read/write surface
and the MCP tools does not cover them. Treat their request shapes as unconfirmed rather
than as working.

BW discovery advertises several templates per type. The *first* one is `rel="self"` and
has no `{version}` segment; the versioned route is `rel="latest-version"`. Resolve by
relation (`BwResolveEndpointByRel`) — taking the first match silently drops a requested
version.

Key endpoints:
- `/sap/bc/adt/discovery` — service discovery
- `/sap/bc/adt/repository/informationsystem/search` — object search
- `/sap/bc/adt/oo/classes/{name}` — class CRUD
- `/sap/bc/adt/oo/classes/{name}/source/main` — source read/write
- `/sap/bc/adt/abapunit/testruns` — ABAP Unit testing
- `/sap/bc/adt/atc/worklists` — ATC quality checks
- `/sap/bc/adt/cts/transportrequests` — transport management
- `/sap/bc/adt/repository/nodestructure` — package contents
- `/sap/bc/adt/ddic/tables/{name}` — table definitions (not on old ECC)
- `/sap/bc/adt/ddic/structures/{name}` — structures, and tables on every release
- `/sap/bc/adt/abapgit/repos` — abapGit operations

Protocol is undocumented. Ground truth comes from captured Eclipse ADT traffic in `test/testdata/`. Reference implementations: `abapGit/ADT_Backend` and `marcellourbani/abap-adt-api` on GitHub.

## Test Strategy

**Unit tests:** ~387 tests using Catch2. All run offline with mock sessions — no SAP infrastructure needed.

**Integration tests:** Python/pytest in `test/integration_py/`. Run against a live SAP ABAP Cloud Developer Trial (Docker). Test the actual ADT REST API endpoints. Every test logs the exact CLI command invoked, making the test suite executable CLI documentation.

**Execution cadence (required for refactoring work):**
- Run integration tests after each completed task, not only at the end of an epic.
- Minimum cadence: run `make test-integration-py-smoke` after each task; run full `make test-integration-py` for task DoD and before closing the related GitHub issue.
- If the live SAP system is unavailable, record the connectivity blocker immediately and rerun as soon as connectivity is restored.

```bash
make test                          # Unit tests only (offline, fast)
make test-integration-py           # Python integration tests (requires SAP system)
make test-integration-py-smoke     # Smoke subset only (health + discovery)
```

Integration tests require `SAP_PASSWORD` env var. Defaults: localhost:50000, DEVELOPER, client 001.

**Acceptance criteria:** Integration tests are complete when `SAP_PASSWORD=... uv run pytest -v` in `test/integration_py/` passes all tests against a real SAP system.

Exit codes: 0=success, 1=connection/auth/authorization, 2=package/notfound, 3=clone, 4=pull, 5=activation, 6=lock conflict, 7=test failure, 8=ATC check error, 9=transport error, 10=timeout, 11=incomplete log export, 99=internal or validation. `docs/cli-usage.md` has the full table, with what each verdict covers. One exception to "99=validation": a usage error the command line itself shows (an unknown flag) exits 2, the same code as "not found".

HTTP 403 is classified by evidence, not by status alone: a 403 carrying a SAP
application error is not a CSRF problem — "currently editing"/"locked by" is a
`lock_conflict` (exit 6), anything else is `authorization` (exit 1). Only a bare 403
with no SAP payload is treated as `csrf_token`, which is also the shape the session
layer retries once. A 403 raised while *fetching* a token is never `csrf_token` —
there was no token yet.

Test directory structure:
- `test/core/` — types, result
- `test/adt/` — all ADT operation modules (unit tests with mocks)
- `test/cli/` — command router, output formatter, CLI examples
- `test/mcp/` — MCP server, tool registry
- `test/config/` — config loading
- `test/workflow/` — deploy workflow
- `test/mocks/` — hand-written mock implementations
- `test/testdata/` — captured ADT XML traffic
- `test/integration_py/` — Python/pytest integration tests against live SAP system

Source GLOB patterns in `test/CMakeLists.txt` — new C++ test directories need explicit glob entries.

## Python Tooling

**Use `uv` for all Python package management.** All Python commands must be executed via `uv run` to ensure the correct virtual environment is used.

```bash
cd test/integration_py && uv run pytest -v           # Run integration tests
cd test/integration_py && uv run pytest -v -m smoke   # Smoke tests only
cd test/integration_py && uv sync                     # Install/update dependencies
```

Never use bare `python` or `pip` commands — always `uv run`.

## Cross-Platform Targets

| Target | Toolchain | Static linking |
|--------|-----------|---------------|
| Linux x86_64 | GCC 13+ | `-static-libgcc -static-libstdc++`, OpenSSL static |
| macOS arm64 | Apple Clang 15+ | vcpkg default static, system OpenSSL |
| macOS x86_64 | Apple Clang 15+ | Same as arm64 |
| Windows x64 | MSVC 17+ | `/MT` (static CRT), triplet `x64-windows-static` |

## Release Process

Versioning: `v{YYYY}.{MM}.{DD}` date-based tags. Bugfix same-day releases append a suffix (e.g., `v2026.02.14.1`).

1. Ensure all CI builds pass on `main` (`gh run list`)
2. Tag: `git tag v{YYYY}.{MM}.{DD} && git push origin v{YYYY}.{MM}.{DD}`
3. The `.github/workflows/release.yaml` triggers on `v*` tag push:
   - Builds on 3 platforms (linux-x86_64, macos-arm64, windows-x64)
   - Runs all unit tests on each platform
   - Validates `--version` output matches tag (linux only)
   - Packages archives (`.tar.gz` for Unix, `.zip` for Windows) with SHA256 checksums
   - Creates GitHub Release via `softprops/action-gh-release@v2` with `generate_release_notes: true`
4. After the workflow completes, edit the release body with a hand-written changelog:
   `gh release edit v{tag} --notes-file release-notes.md`

## BW Modeling API — Activating on the a4h Docker Container

After a container restart, the BW Modeling REST API and BW Search are **not active**.
They must be activated by writing directly to HANA tables, then restarting the SAP instance.

The Python integration suite does this for you: `pytest_sessionstart` probes BW with
`erpl-adt bw discover` and, when it is down, runs the steps below and waits for SAP to
come back (several minutes). Because that writes to HANA system tables and restarts the
instance, it only fires on a system identifiable as the local throwaway trial — SAP host
local *and* the Docker container running. Override with `SAP_BW_AUTOACTIVATE=never`
(skip BW suites instead) or `=always` (disposable systems only), and point it at another
container with `SAP_DOCKER_CONTAINER`. Anything remote is refused outright, so the suite
can never restart a real BW system. See `test/integration_py/bw_activation.py`.

The manual steps remain below, for doing it by hand.

The CLI shows actionable hints when services are missing:
- HTTP 404 on any `/sap/bw/modeling/` path → SICF not activated
- HTTP 403 on any `/sap/bw/modeling/` path (including the CSRF fetch, which is where
  an inactive node usually bites first) → SICF not activated, or missing authorization
- HTTP 500 "not activated" on `/bwsearch` → BW Search not activated

Hints are attached in the session layer too, not only in the BW modules, so failures
raised below them (a rejected CSRF fetch) still carry one.

### Step 1 — Activate /sap/bw/ and /sap/bw/modeling/ in ICFSERVLOC

Use **SAPA4H** (the table owner) — not SYSTEM. Granting to SYSTEM does not work reliably
(`insufficient privilege` at UPDATE time even after GRANT).

```bash
# Activate the /sap/bw/ node (parent GUID constant: DFFAEATGKMFLCDXQ04F0J7FXK)
docker exec a4h /usr/sap/A4H/hdbclient/hdbsql -i 02 -d HDB -u SAPA4H -p 'ABAPtr2023#00' \
  "UPDATE SAPA4H.ICFSERVLOC SET ICFACTIVE = 'X' WHERE ICF_NAME = 'BW' AND ICFPARGUID = 'DFFAEATGKMFLCDXQ04F0J7FXK'"

# Activate the /sap/bw/modeling node (BW node GUID constant: 3FWVDBADCM6B4KLQKF4R70SS5)
docker exec a4h /usr/sap/A4H/hdbclient/hdbsql -i 02 -d HDB -u SAPA4H -p 'ABAPtr2023#00' \
  "UPDATE SAPA4H.ICFSERVLOC SET ICFACTIVE = 'X' WHERE ICF_NAME = 'MODELING' AND ICFPARGUID = '3FWVDBADCM6B4KLQKF4R70SS5'"

# Verify both rows show ICFACTIVE = 'X'
docker exec a4h /usr/sap/A4H/hdbclient/hdbsql -i 02 -d HDB -u SAPA4H -p 'ABAPtr2023#00' \
  "SELECT ICF_NAME, ICFPARGUID, ICFACTIVE FROM SAPA4H.ICFSERVLOC WHERE ICF_NAME IN ('BW', 'MODELING')"
```

### Step 2 — Activate BW Search (RSOSSEARCH)

```bash
# Activate BW search for BIMO object type (use SAPA4H as owner)
docker exec a4h /usr/sap/A4H/hdbclient/hdbsql -i 02 -d HDB -u SAPA4H -p 'ABAPtr2023#00' \
  "UPDATE SAPA4H.RSOSSEARCH SET ACTIVEFL = 'X' WHERE TLOGO = 'BIMO'"
```

### Step 3 — Restart the SAP instance to flush the ICF service cache

SIGHUP to icman is **not sufficient** — a full instance restart is required.
`sapcontrol ICMRestart` does not exist; use `RestartInstance` instead.

```bash
docker exec a4h bash -c "su - a4hadm -c 'sapcontrol -nr 00 -function RestartInstance'"
docker exec a4h bash -c "su - a4hadm -c 'sapcontrol -nr 00 -function WaitforStarted 300 10'"
```

### Verify

```bash
./build/erpl-adt --host localhost --port 50000 --user DEVELOPER --password 'ABAPtr2023#00' \
    --client 001 bw discover
./build/erpl-adt --host localhost --port 50000 --user DEVELOPER --password 'ABAPtr2023#00' \
    --client 001 bw search '*' --max 5
```

### Notes

- The GUID constants (`DFFAEATGKMFLCDXQ04F0J7FXK`, `3FWVDBADCM6B4KLQKF4R70SS5`) are stable across
  restarts on the same a4h image — they are part of the delivered content, not generated at runtime.
- `ICFSERVLOC` is client-dependent (SAP client 001). If you switch clients, re-check.
- These steps work on the standard `sapse/abap-cloud-developer-trial:2023` image, verified:
  after activation `bw search '*'` returns delivered BW content (`0BCT_CB`, `0BW`, …) and the
  BW integration suites pass against infoareas such as `0BWTCT`. This note previously said
  that image has no BW Modeling API — it does; the ICF nodes just ship inactive.

## MCP clients and their environment

An MCP client starts the server with *its* environment, not the terminal's. Claude Code and agy pass the
terminal's variables on; Codex passes only HOME, LANG, LOGNAME, PATH, SHELL, TERM and USER plus its `env_vars`;
a desktop app started from a menu has none of the shell's exports. So anything the server needs at startup
can be missing in the client, and an exit at startup shows up there only as "server failed". Rule: a problem a
client can only show through a tool call must be reported as a tool error, not as a startup exit
(`DeferredCredentialSession` does this for credentials). `scripts/ci/mcp_client_acceptance.py` checks real
clients against a live system (#134).

## Issue Tracking

GitHub Issues (`gh issue list`, `gh issue view <n>`) is the issue tracker for this
project. There is no local issue database.
