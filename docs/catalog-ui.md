# Catalog web UI and desktop app

The web UI and the desktop app show a catalog file (`*.duckdb`): what each object is, where its data comes from,
what uses it, and the business context your team added. They read the file only and do not connect to SAP, unless
the server is started with `--live` (see [Live: data preview and running a query](#live-data-preview-and-running-a-query)).
The one thing they write is curation (definition, owner, line of business, confidentiality).

This guide describes the UI of the releases after `v2026.12.05`.

The same components run in three places: the browser (`catalog webui`), a desktop window
(`apps/erpl-adt-desktop`) and [MCP apps](mcp-setup.md#mcp-apps) inside an AI client's chat.

![Start page: object tree and glossary](demos/catalog-start.png)

The screenshots show a small demo catalog built from test fixtures.

## Start

1. Build the catalog from SAP (needs a connection, see [getting started](getting-started.md)):

   ```sh
   erpl-adt --profile DEV catalog sync catalog.duckdb --sid A4H --package ZMY_PACKAGE --infoarea ZBW_AREA
   ```

2. Serve it:

   ```sh
   erpl-adt catalog webui catalog.duckdb              # http://127.0.0.1:8383/
   erpl-adt catalog webui catalog.duckdb --port 9000
   ```

One process serves a catalog at a time. While the server runs, `catalog search`, `get`, `lineage`, `annotate`,
`stats`, `export` and `mcp --catalog-db` go through it. `catalog sync` needs the file for itself: stop the server
first.

### Access token

Without a token anyone who can reach the port can read and curate. The default bind is `127.0.0.1`. The server does
not start with an empty token or with a `--config` file that holds an unknown key or a value of the wrong type.

```sh
export ERPL_ADT_WEBUI_TOKEN=$(openssl rand -hex 32)
erpl-adt catalog webui catalog.duckdb --auth-token-env ERPL_ADT_WEBUI_TOKEN
```

In a terminal the server prints a link `http://127.0.0.1:8383/#token=…`. If its output goes to a log, the token is
left out of the line; append `#token=<token>` yourself, or just open the address and type the token when the page
asks. The part after `#` is not sent to the server. The page removes it from the address bar and keeps the token
for that browser tab.

### From another machine (for example over Tailscale)

The server speaks plain HTTP. Tailscale encrypts the link between your machines; on any other network put a
TLS reverse proxy in front (see [sharing the web UI](../README.md#share-the-web-ui-safely)). Always set a token.

```sh
# listen on the tailnet address only
erpl-adt catalog webui catalog.duckdb --host "$(tailscale ip -4)" --auth-token-env ERPL_ADT_WEBUI_TOKEN \
    --allowed-hosts buildbox.tail1234.ts.net
```

Open `http://<tailnet address>:8383/#token=…` or `http://buildbox.tail1234.ts.net:8383/#token=…`. A browser may
use an IP address without further settings; a DNS name is refused with 403 until it is listed in
`--allowed-hosts` (or `ERPL_ADT_ALLOWED_HOSTS`).

## Views

The sidebar has **Discover**, **Sync status**, **Export** and one entry per domain (ABAP, DDIC, CDS, BW) with its
object count.

### Start page and search

Discover shows the object tree (domain, type, object) next to a glossary of the type codes (ADSO, HCPR, TRFN,
DTPA, …) and the synced scope. The parts of a query are grouped by kind: Queries, Calculated key figures,
Restricted key figures, and so on. A transformation with a generated name and no description is called by its
source and target (`SOURCE → TARGET`).

Typing in **Search catalog…** replaces the tree with ranked hits: technical names first, then names, descriptions,
curation and field texts. The chips above the hits filter by type. Curated objects are marked.

![Search results with type filters](demos/catalog-search.png)

### Object page

![Object page of a CompositeProvider](demos/catalog-object.png)

- The header has **Curate** and a `…` menu with **Export** (the scope holding this object) and **Relationships**.
- **Business context** shows the curated fields.
- BW objects have sections for how they behave, depending on the type: for example the union or join and field
  mappings of a CompositeProvider, the settings of a DataStore object, the master data settings of an
  InfoObject, the components of a query, or the rules of a transformation. Long mapping lists have their own filter.
- **Fields** lists key, role, type and description where the object states them; a row opens for more detail.
- The right column shows provenance, a small lineage graph and related objects.

### Relationships and lineage

The relationship page has the tabs **Used by**, **Depends on**, **Upstream**, **Downstream**, **Lineage**,
**Drivers** (calculated key-figure formulas) and **Field lineage**. The data flow tabs can be shown as a **Graph** or a **Table**.

![Lineage graph from DataSource to queries](demos/catalog-lineage.png)

The graph groups objects by BW layer (Source, Transformation, Storage, Virtual, Query). The current object is
framed, and each connection says what it is (`DTP load`, `transform`, `union`, `provides`, …, with the number of
mapped fields where known). Select a node to open it, scroll to move around, and use **−**, **+** and **Fit** to zoom. The graph says
when not everything is shown; a picture holds at most 150 nodes and 300 connections.

The picture is drawn by the optional
[anofox_visualization](https://duckdb.org/community_extensions/extensions/anofox_visualization) DuckDB extension,
which the server downloads when the first graph is asked for, with one short attempt. See
[the runtime extension](mcp-setup.md#the-lineage-picture-and-its-extension) for its licence and how to switch the
download off. Without it use the Table view.

#### What an arrow carries

Select an arrow of the graph (a transformation, DTP load, union or `provides` connection) to open a side panel. For
a field mapping it lists one row per target field: the target field, its source fields, the rule (direct, formula,
constant, lookup, routine, time conversion, …) with its formula or constant, and the routine code, folded. For a
DTP it shows source, target, extraction mode and settings. An arrow without a field mapping says so. Select a row
to follow its target field in **Field lineage**. `Esc` or **×** closes the panel.

On BW on NetWeaver, where the BW Modeling resources are missing, the rules and DTP settings come from the BW tables
(see [the A4H notes](activate-bw-modeling-on-a4h.md)). DTP filters cannot be read there.

#### Field lineage

Pick a field of the object to see its way hop by hop, upstream to the DataSource and downstream to where it is
used. The picture has one box per object and field and the rule on each arrow; a thick line marks a hop that changes
the value, a thin one a hop that passes it on. The table below lists every hop, and each hop links to its object
and field. Without the extension the table is shown alone. The address keeps the field
(`?lens=fields&field=<name>`), so a trace can be shared as a link.

### Curate

**Curate** edits definition, owner, line of business and confidentiality (Public, Internal, Confidential). **Save**
is enabled once something changed; leaving with unsaved edits asks first. Edits from the web UI are recorded as
`web`, from the command line as `cli`, from MCP as `mcp`. Emptying a field and saving clears it.

Curation is kept in the catalog file and is not written to SAP. A later `catalog sync` or `catalog build --db` keeps
it. If an object is no longer found, its curation is set aside and returns when the object is stored again (see
[curation](cli-usage.md#catalog----curation-catalog-annotate-mcp-tool-catalog_annotate)).

### Export

![Export: scope, format and download](demos/catalog-export.png)

Choose a scope (one package or InfoArea, or the whole catalog), a format (JSON feed, CSV, OpenMetadata, Mermaid)
and whether to include business context, then **Download**. A package or InfoArea export also brings what a BW
scope needs to make sense: the loads into its members and the InfoObjects and providers they are built on. The scope
list therefore shows the number of objects in the export and, where it differs, how many are listed in the area
itself. A large export is fetched in pages of 1000 objects. OpenMetadata holds DDIC and CDS tables only. Where a
`catalog build` command reads the same scope from SAP again, the page shows it for copying. The command-line
equivalent is `erpl-adt catalog export`.

### Live: data preview and running a query

Started with `--live`, the server also holds a SAP connection with your logon:

```sh
erpl-adt catalog webui catalog.duckdb --live --profile dev
```

- An object page of a table, CDS view, ADSO, InfoObject or DataSource offers **Load preview** with its first rows
  (see [data preview](data-preview.md)).
- A BW query's page has a **Run query** panel with the query's input variables (see [running a query](bw-run-query.md)).

`--host` and `--port` are the web server's; name SAP with `--sap-host` and `--sap-port`. Everyone who can reach the
port reads SAP data as you, so an address other than `127.0.0.1` needs `--auth-token` or `--auth-token-env`. Without
`--live` the page has neither.

### Sync status

Counts of entities, fields, edges, unresolved edges and curated objects, and the past `catalog sync` runs with
their result (ok, partial, failed or interrupted) and warnings. The web UI cannot start a sync.

## Panels, keyboard and dark mode

The sidebar, the object tree, the right column and the height of the graph can be resized by dragging the dividing line; double-click resets
it. The tree and the right column can also be collapsed. The sizes are remembered in the browser.

| Where | Keys |
|-------|------|
| Search box and tree | `↓`/`↑` move between the box and the rows; `Enter` in the box opens the best hit; `→`/`←` open and close a tree node |
| Relationship tabs and Graph/Table | `←`/`→` switch |
| Lineage graph | `+`, `-` zoom, `0` fit; `Enter` or `Space` on a focused node opens it, on a focused arrow opens its panel |
| Arrow panel | `Esc` closes it |
| Dividing line (focused) | arrow keys, `Home`, `End` resize; `Enter` resets |
| `…` menu | `Esc` closes |

There is no theme switch: the UI follows the system's light or dark setting.

![The lineage graph in dark mode](demos/catalog-lineage-dark.png)

## Desktop app

`apps/erpl-adt-desktop` is a Tauri window and tray icon around the same UI. It starts `erpl-adt catalog webui` on
`127.0.0.1` with its own token for the catalog you pick with **Open catalog…**, or attaches to a server that is
already running. It can copy a Claude Desktop entry for the open catalog. It is built from source and needs an
`erpl-adt` binary; see the [desktop README](../apps/erpl-adt-desktop/README.md).

## Related

- [Connect an AI client to the catalog](mcp-setup.md#the-catalog-over-mcp)
- [How the parts fit together](architecture.md#catalog-and-user-interfaces)
- [Catalog commands in the README](../README.md#catalog)
