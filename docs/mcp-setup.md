# Configure an MCP client

`erpl-adt setup mcp` writes the entry that lets an MCP client start erpl-adt:
Claude Code, Claude Desktop, agy (Google Antigravity) or Codex. It does not
contact SAP and does not change your profile. Without `--write` it only shows
the entry. `setup verify-mcp` then starts the server the same way and reads
SAP through it.

To give a client only a catalog file, without SAP, see
[the catalog over MCP](#the-catalog-over-mcp).

These commands require `v2026.12.03` or later; agy, Codex, `--named-profile` and
`--clean-env` require `v2026.12.05`. See the
[installation instructions](getting-started.md#install-and-choose-authentication).

## The client does not get your terminal's variables

The client starts the server, and the server gets the client's environment, not
the one of the terminal you set up in. Measured with Claude Code 2.1, agy 1.5
and Codex 0.174, each started from a terminal:

| Client | What the server gets |
| --- | --- |
| Claude Code, agy | the full environment of the terminal that started the client |
| Codex | only `HOME`, `LANG`, `LOGNAME`, `PATH`, `SHELL`, `TERM`, `USER`, plus what its `env_vars` setting names |
| Claude Desktop, any app started from the Dock, Start menu or Finder | the desktop session's environment, without anything you exported in a shell |

So a password variable (`connection.password_env`) that works in your terminal
is missing in Claude Desktop and in Codex. The same goes for `SAP_*` and
`ERPL_ADT_*` settings. When the password variable is missing or the credential
store is locked or unreachable, the server still starts, and every SAP tool call
returns an error that names the cause and the remedy. The server tries again on
each call, so a credential store unlocked in the meantime is picked up without a
restart. Any other configuration error stops the server at startup, as before.

## Recommended: a named profile with a stored password

A named profile keeps the password in the OS credential store (Keychain,
Credential Manager, Secret Service such as GNOME Keyring or KWallet), so no
variable has to reach the client:

```sh
erpl-adt profile enroll /absolute/path/sap.yaml --name DEV --password-env ADT_PASSWORD
erpl-adt setup mcp --client claude-desktop --executable /absolute/path/erpl-adt \
  --named-profile DEV
```

The generated entry starts `erpl-adt --profile DEV mcp`. `setup` checks that the
profile exists and its password can be read, without printing it. Unset
`SAP_PASSWORD` and `ERPL_ADT_PASSWORD` first: they would override the stored
password, so `setup` refuses while one is set.

Only `profile enroll` stores the password. A profile made with `profile import`
keeps reading it from its `password_env` variable; `setup` then warns, and for
Codex lists that variable in `env_vars`. See the [named-profile guide](profiles.md).

The YAML route still works: `--profile /absolute/path/sap.yaml` instead of
`--named-profile`. Then the client must start with the password variable set
(Codex: `setup` adds it to `env_vars`).

## Write the entry

Add `--write` to update the client's configuration:

| `--client` | File written by `--write` without `--output` |
| --- | --- |
| `claude-desktop` | macOS `~/Library/Application Support/Claude/claude_desktop_config.json`, Windows `%APPDATA%\Claude\claude_desktop_config.json`; Linux has no Claude Desktop, use `--output` |
| `agy` | `~/.gemini/config/mcp_config.json` |
| `codex` | `$CODEX_HOME/config.toml`, otherwise `~/.codex/config.toml` |
| `claude-code` | none: use `--output /absolute/path/project/.mcp.json`, or paste the entry with `claude mcp add-json` |

**Restart the client afterwards.** A running client keeps the servers it started
with. `setup` prints which file it changed.

- **JSON clients** (Claude Code, Claude Desktop, agy): other servers and settings
  are kept. A different entry with the same name is refused; choose another
  `--name` or use `--replace-server`, which keeps extra fields such as `env`.
  The preview shows only the generated entry, so secrets in existing entries are
  never printed.
- **Codex**: the `[mcp_servers.erpl-adt]` table is appended to `config.toml`;
  existing content is not rewritten. If a server of that name exists, `setup`
  stops: remove it with `codex mcp remove erpl-adt` first. `env_vars` names the
  variables the server needs (the password variable for the YAML route; on Linux
  `DBUS_SESSION_BUS_ADDRESS` for a stored password, on Windows `LOCALAPPDATA`).
  Values are never written.
- Codex and agy ask before every tool call. To allow erpl-adt's tools, approve
  them in the client, or in Codex set
  `[mcp_servers.erpl-adt.tools.<tool>] approval_mode = "approve"`.

Generated entries use an absolute executable and profile path with an argument
array. They do not depend on a shell, PATH lookup, or the client's working
directory. Use absolute paths inside the profile for certificate files, private
keys, CA bundles, SNC libraries and `log_file`; `setup` refuses relative ones.

## Verify the launch

```sh
erpl-adt setup verify-mcp --executable /absolute/path/erpl-adt \
  --named-profile DEV --clean-env --json
```

The verifier starts the server, negotiates MCP, calls `adt_discover` and reads
`CL_ABAP_RANDOM` through `adt_read_object` (`--object /sap/bc/adt/...` for
another object). It stops at the first failed stage and exits nonzero.

- `--clean-env` starts the server with only `HOME`, `LANG`, `LOGNAME`, `PATH`,
  `SHELL`, `TERM`, `USER`, `TMPDIR`, the session bus (`DBUS_SESSION_BUS_ADDRESS`,
  `XDG_RUNTIME_DIR`), `XDG_CONFIG_HOME` and `ERPL_ADT_PROFILE_STORE` (on Windows also
  the system variables, `APPDATA` and `LOCALAPPDATA`): what a desktop app has, and
  what `setup` forwards for Codex, but never a password. Without it, the report lists the `SAP_*`, `ERPL_ADT_*` and password
  variables it took from your terminal, because the result may then be better
  than what the client will see. `--pass-env NAME,...` adds variables, for
  example the password variable Codex forwards with `env_vars`; it requires
  `--clean-env`.
- A stage that failed for lack of a credential reports `failure: credential`,
  not a SAP error.
- `--timeout` is one deadline for the whole exchange (1–300 seconds, default 30).
  The report omits raw server output and stderr, so credentials and backend
  payloads do not appear in it.

## Diagnose a client

- **The client shows the server as failed**: the executable or profile path is
  wrong, or the YAML itself is invalid. Run the server command from the entry in
  a terminal.
- **Tool calls return "The MCP server has no SAP credential"**: the variable did
  not reach the client, or the credential store is locked. Use
  `--named-profile`, unlock the store, or start the client with the variable set
  and restart it.
- **Tool calls report SAP errors**: use the [connection diagnostic guide](doctor.md)
  with the same profile.

Claude Desktop shows the server's stderr in its MCP log (Settings, Developer).
Do not put passwords in the entry or paste secrets into an issue.

## Tools that read SAP data

Besides metadata, these SAP tools return data. All read only, with the client's SAP logon:

- `adt_data_preview`: the first rows of a table, CDS view, ADSO, InfoObject or DataSource, with column list and
  equality filters ([data preview](data-preview.md)).
- `bw_run_query`: the result of a BW query with its variables, over RFC. It needs the optional `erpl` DuckDB
  extension, downloaded on its first call ([running a query](bw-run-query.md)).

- `adt_list_logs` and `adt_show_log`: application logs, background jobs and failed OData calls, which can hold personal
  data ([SAP logs](log-export.md)).

None is registered with `--tools catalog`.

## The catalog over MCP

An AI client can query a catalog file without any SAP connection or profile. The
catalog is built first with `erpl-adt catalog sync` ([README](../README.md#catalog)).
This needs `v2026.12.25.1` or later.

```sh
erpl-adt mcp --catalog-db /absolute/path/catalog.duckdb --tools catalog
erpl-adt setup mcp --client claude-desktop --executable /absolute/path/erpl-adt \
  --catalog-db /absolute/path/catalog.duckdb --write
```

The first command is what the client runs (stdio); the second writes that entry.
`setup mcp` takes the same `--client` values as above. `--tools catalog` leaves
out every SAP tool, so the client has nothing that writes to SAP. Without
`--tools catalog`, `--catalog-db` adds the catalog tools to the SAP tools and a
SAP connection is configured as usual. `--http` serves the same over HTTP
(`--mcp-port`, default 8383; `--auth-token-env`), see
[HTTP access control](cli-usage.md#http-transport-and-access-control).

### One server per catalog

A DuckDB file is held by one process at a time. A process that serves a catalog
(`catalog webui`, the desktop app, `mcp --http`) writes `<catalog>.duckdb.server.json`
next to it, readable by you only, with its port and token, and removes it on exit.
A stdio `mcp --catalog-db` started while that file is there sends its calls to that
server (it says so on stderr), so an AI client works while the web UI is open, with
nothing to configure. Without a server, the stdio process opens the file only while
it answers a call. `catalog sync` needs the file for itself: stop the server first.

`mcp --catalog-db` also starts when the file does not exist yet, so a client can be set up before the first sync.
The catalog tools then answer with an error that says how to create it, and work once it is there.

### Tools

| Tool | Answers |
| --- | --- |
| `catalog_search` | Objects matching a text, ranked; filters for domain, type, curated |
| `catalog_object_types`, `catalog_object_subtypes` | What the catalog holds, with counts |
| `catalog_get` | One object with its fields and BW details (large ones are paged) |
| `catalog_where_used` | What uses an object, one hop (`relation: "used-by"`, each edge names the `user_*`) |
| `catalog_edges` | The stored edges of an object, `out` or `in` |
| `catalog_lineage` | The data flow over several hops, `up` or `down`; long chains are paged |
| `catalog_field_lineage` | Where one field comes from, hop by hop, with the transformation rule of each hop |
| `catalog_lineage_diagram` | The data flow around one object; a large SVG is left out unless `include_svg: true` |
| `catalog_lineage_edge` | What one arrow of the lineage picture carries: its fields and rules, or a DTP's settings |
| `catalog_field_lineage_diagram` | One field's way up and down, drawn by field, with the rule on each arrow |
| `catalog_driver_tree` | A calculated key figure's formula, where captured |
| `catalog_stats`, `catalog_sync_status` | Size of the catalog and past sync runs |
| `catalog_export` | The stored catalog as JSON, CSV, OpenMetadata or Mermaid, paged |
| `catalog_annotate` | Writes definition, owner, line of business, confidentiality; the only writing tool |

`catalog_lineage_edge` and `catalog_field_lineage_diagram` need `v2026.12.26` or later.
Tools that take an object accept `id` or `technical_name`. In catalog-only mode (`--tools catalog`) no tool calls SAP.
With the SAP tools registered as well, `catalog_export` also takes `sid`, which reads SAP now; `system_sid` only
narrows the stored objects to one system. Answers are kept small enough
for a model to read; arguments and limits are described in the [CLI usage notes](cli-usage.md#catalog----export-over-mcp-catalog_export).
`--mode vss|hybrid` search needs embeddings and `GEMINI_API_KEY`, and the query
text is then sent to the Gemini API.

### MCP apps

The server offers four views as MCP app resources (`ui://` URIs, MIME type
`text/html;profile=mcp-app`, extension `io.modelcontextprotocol/ui`):

| Resource | Shown for |
| --- | --- |
| `ui://erpl-adt/search` | search and type tools |
| `ui://erpl-adt/entity` | `catalog_get` |
| `ui://erpl-adt/lineage` | where-used, edges, lineage, diagram, driver tree |
| `ui://erpl-adt/sync` | `catalog_stats`, `catalog_sync_status` |

A host that supports MCP apps renders the view in the chat; each view is one
self-contained HTML page that loads nothing from the network. Which hosts support
MCP apps changes; check your host's documentation. A text-only client ignores the
views and gets the same data: every result is returned as JSON text and as
`structuredContent`.

### The lineage picture and its extension

`catalog_lineage_diagram`, `catalog lineage` and the web UI's graph are drawn by
the [anofox_visualization](https://duckdb.org/community_extensions/extensions/anofox_visualization)
DuckDB community extension. It is licensed under BSL 1.1, is not part of
erpl-adt and is not shipped with it. **On first use erpl-adt downloads it from the
DuckDB community repository and loads this third-party native code into its
process.**

- `ERPL_ADT_NO_EXTENSION_INSTALL=1` switches every extension download off; an installed copy is still loaded.
- `ERPL_ADT_DUCKDB_EXTENSION_DIR` sets where DuckDB keeps extensions,
  `ERPL_ADT_DUCKDB_EXTENSION_REPOSITORY` a mirror to install from.
- Without the extension the tool still succeeds: `renderer` is `none`, `svg` is
  null, `reason` says why, and `nodes` and `edges` are there. The command
  `catalog lineage --format svg` fails with the reason; use `--format json`.
- When calls go through a running server, the server's environment counts, not
  the client's.

The catalog also uses DuckDB's `fts` and `vss` extensions (text and vector
search). Which command downloads what, and what is missing without it, is listed
under [extension downloads](proxies.md#duckdb-extension-downloads).

## Verification scope

`scripts/ci/mcp_client_acceptance.py` runs Claude Code, Codex and agy headless
against a live SAP system, with only erpl-adt's read tools approved. Results for
this release on Linux against A4H, recorded in the
[acceptance report](development/gui-mcp-134.md):

| Case | Claude Code | Codex | agy |
| --- | --- | --- | --- |
| YAML profile, password variable set | read | read | read |
| YAML profile, desktop-like environment | credential error | credential error | credential error |
| Named profile, password in KWallet, no variable | read | read | read |

Claude Desktop itself was not clicked through: it starts servers like the
clients above, and the desktop-like environment case reproduces what it passes
on. Windows and macOS were not run.
