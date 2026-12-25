# erpl-adt Catalog (desktop app)

A window and tray icon for one `erpl-adt` catalog (`*.duckdb`). The app runs
`erpl-adt catalog webui` on `127.0.0.1` for the open file and shows it. It does
not talk to SAP itself.
The views are described in the [catalog guide](../../docs/catalog-ui.md).

## Build and run

Needs Rust 1.91 or newer and the
[Tauri 2 system libraries](https://tauri.app/start/prerequisites/) (on Linux:
WebKitGTK 4.1; the tray needs an appindicator library).

```bash
cd apps/erpl-adt-desktop
cargo run                # debug build and start
cargo build --release    # target/release/erpl-adt-desktop
cargo test
```

The component kit in `ui/vendor` is checked in. After a change in
`packages/erpl-adt-ui`, rebuild it with `make ui` at the repository root.

## The `erpl-adt` binary

The app does not contain `erpl-adt`. It runs the first of these that exists:

1. `binary_path` in the app's `settings.json`
2. the `ERPL_ADT_BIN` environment variable
3. `erpl-adt` (`erpl-adt.exe`) next to the app's executable
4. `erpl-adt` on `PATH`

Build it with `make release` at the repository root. `settings.json` is in the
OS config directory (Linux: `~/.config/io.erpl.adt.desktop/`). The server's
output is in `catalog-server.log` in the app's log directory.

## Open catalog

"Open catalog…" (window or tray) takes a `.duckdb` file written by
`erpl-adt catalog sync`. The app remembers it and opens it again on the next
start.

## Attach to a running server

Instead of starting its own server, the app can use one that is already running. There is no
screen for it: add this to `settings.json` and restart the app.

```json
{
  "attach": {
    "url": "https://catalog.example.com",
    "token": "<the server's access token>"
  }
}
```

- `url` must be `https`, or `http` on `127.0.0.1`, `localhost` or `[::1]`, so that the token never
  crosses a network unencrypted. Redirects are not followed.
- `token` is the token the server was started with (`--auth-token` or `--auth-token-env`); leave it out for a server without one. It is
  stored in plain text. The app writes `settings.json` readable by you only; if you create the
  file by hand, set that yourself (`chmod 600`).
- While `attach` is set, the app starts no server of its own. "Open catalog…" removes it again.

## Save an export

"Download" on the Export page asks where to save the file and says "Saved" once it is written.

## Copy Claude config

"Copy Claude config" (window) or "Copy Claude Desktop config" (tray) puts an
entry for Claude Desktop's `claude_desktop_config.json` on the clipboard:

```json
{
  "mcpServers": {
    "erpl-adt-sales": {
      "command": "/usr/local/bin/erpl-adt",
      "args": ["mcp", "--catalog-db", "/data/sales.duckdb", "--tools", "catalog"]
    }
  }
}
```

- The name is `erpl-adt-<file name of the catalog>`, so entries for several
  catalogs can live next to each other. Merge the entry into an existing
  `mcpServers` object.
- `--tools catalog` exposes the catalog tools only. The SAP tools, including
  those that write to SAP, are not offered.
- It works while the app is open: the app's server writes
  `<catalog>.duckdb.server.json` (port and token, readable by you only) next to
  the catalog, and `erpl-adt mcp` connects through that server. This needs an
  `erpl-adt` that has this bridge; an older one cannot open a catalog that the
  app holds.

If the clipboard cannot be written, the window shows the entry to copy by hand.

## Known limits

- Linux: the server ends with the app, also when the app is force-killed.
- macOS and Windows: a force-killed or crashed app may leave its server
  running, and it keeps the catalog open. End that `erpl-adt` process by hand.
- A killed server cannot remove its `.server.json`. The app removes the file
  when it stops the server, or before it starts the next one.
- On Linux without a tray, closing the window quits the app.
