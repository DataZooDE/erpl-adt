---
name: erpl-adt-catalog
description: >
  Building a searchable metadata catalog of an SAP system with erpl-adt catalog: catalog build --sid --package
  --infoarea (--format table|json|openmetadata|mermaid, --db to persist into DuckDB, --embed for vector search),
  incremental catalog sync with --resume, business annotations with catalog annotate (--file overlay.yaml or
  --id with --definition/--owner/--lob/--confidentiality), full-text, vector or hybrid catalog search,
  catalog get, lineage, export and stats, the catalog webui (--host, --auth-token-env), and serving a catalog
  to an MCP client (mcp --catalog-db, setup mcp --catalog-db). Use when someone wants an inventory or data catalog of ABAP/DDIC/CDS
  packages and BW infoareas, to search it, curate business definitions, or export it to OpenMetadata.
user-invocable: false
---

# erpl-adt — Metadata Catalog Cheat Sheet

## Critical gotchas

1. **`--sid` is required** on build and sync — it stamps every entity with the system id.
2. **Scope first.** Find the packages with `erpl-adt --json search 'Z*' --type DEVC` before building; a whole
   system is a long run.
3. **Three paths send data to the Gemini API** (with `GEMINI_API_KEY` set): `catalog build --embed` and
   `catalog annotate --embed` send entity text, and `catalog search --mode vss|hybrid` sends the query. Use
   `--mode fts` (the default) for confidential systems and ask the user before any semantic search or embedding.
4. **The web UI binds 127.0.0.1.** Binding elsewhere without `--auth-token-env` only produces a warning — always
   set a token when using `--host` other than loopback.

## Build, sync, search

```bash
erpl-adt catalog build --sid A4H --package ZTEST,ZERPL --infoarea 0D_NW_DEMO --db catalog.duckdb
erpl-adt catalog sync catalog.duckdb --sid A4H --package ZTEST --resume   # summary: +added ~changed =unchanged -removed
erpl-adt --json catalog search catalog.duckdb 'flight booking' --mode fts --max 20   # local full-text, no Gemini
erpl-adt catalog build --sid A4H --package ZTEST --format openmetadata > catalog.json
erpl-adt --json catalog get catalog.duckdb <id>   # one entity: fields and, for BW, the `bw` block
```

A sync with status `partial` could not read everything (`incomplete_scopes`, `warnings`); nothing it missed is removed.
Run it again with `--resume` if it names `incomplete_scopes`; other gaps are what SAP does not let this user read.

The catalog is a DuckDB file — query it directly with DuckDB as well.

## BW detail

For BW scopes, fields carry role, key, aggregation and unit (`fixed:<u>` for a fixed unit), and annotations such as
`exception_aggregation`. Every referenced InfoObject is read once and becomes an entity; `--no-iobj-details` skips
that. Edges add `uses_iobj`, `compounding`, `attribute`, `unit_of`, `noncumulative_flow`, `exception_ref`,
`stock_coverage`, `reference`, `hcpr_input`, `trfn_lookup` and `runs` (process chain to DTP or chain). How an object behaves is in the `bw_*` tables (`bw_infoobjects`,
`bw_provider_fields`, `bw_adso_settings`, `bw_hcpr_*`, `bw_query_components`, `bw_trfn_*`, `bw_dtp_*`, `bw_rsds_*`, `bw_chain_*`),
keyed by `entity_id`. Their `definition` column holds the typed JSON of each row. `bw_provider_fields` is what an element says itself; effective values are in `fields` (or join
`bw_infoobjects` on `info_object`). `--include-raw-source` also stores each definition's XML in `bw_raw`; transformation routine
source (ABAP or SQLScript, see `language`) is fetched with it or with `--with-routine-source`. Process chains (type `RSPC`)
that run a DTP of the InfoArea are stored with their steps in order (`bw_chain_steps`); their runs are not read.

## Curate

```bash
erpl-adt catalog annotate catalog.duckdb --id <entity_id> --definition 'Booked seats per flight' --lob Operations
erpl-adt catalog annotate catalog.duckdb --file overlay.yaml
```

Curation survives `sync` and `build --db`; `""` clears a field. A package or InfoArea export also holds the loads
into it and what it refers to (`scope_reason`).

## Browse

```bash
erpl-adt catalog webui catalog.duckdb --port 9000
erpl-adt catalog stats catalog.duckdb
erpl-adt catalog lineage catalog.duckdb ZSALES --format json          # nodes and edges of the data flow
erpl-adt catalog export --db catalog.duckdb --format csv --out catalog.csv
```

`catalog lineage` without `--format json` draws an SVG with the `anofox_visualization` DuckDB extension (BSL-1.1),
downloaded on first use; `ERPL_ADT_NO_EXTENSION_INSTALL=1` forbids the download.

While `catalog webui` runs, the other `catalog` commands on that file go through it; `catalog sync` needs the
server stopped.

## Serve it to an MCP client

```bash
erpl-adt mcp --catalog-db catalog.duckdb --tools catalog     # no SAP connection, only catalog_* tools
erpl-adt setup mcp --client claude-code --executable /absolute/path/erpl-adt --catalog-db /absolute/path/catalog.duckdb
```

`setup mcp` previews the entry; `--write` (with `--output` for claude-code) installs it.

See also: `erpl-adt-bw` (BW exports), `erpl-adt-setup`. For SAP *data* in DuckDB, the erpl plugin.
