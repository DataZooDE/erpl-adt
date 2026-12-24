# Catalog UI rework: Escurel-style Lit kit, Tauri desktop, MCP apps — task plan (rev. 3)

Working plan for implementers. **S1 deletes this file before the PR**, so `git grep -i flutter` is clean except
CHANGELOG history. Base `feat/bw-rich-metadata` @ `8a3dc6c`; integration branch `feat/ui-escurel`, worktree
`/home/jr/Projects/datazoo/erpl-adt-ui`, HEAD `3a6416c`.

**Rev. 3 scope change (user):** "Ensure that flutter is completely removed from erpl-adt and replaced with tauri
(similar to escurel)". This replaces rev. 1/2 (Flutter screens F1–F10 are gone).

Already merged on `feat/ui-escurel`:
- **T1** (`c78d6d8`, `f832aab`, `d23d43b`): `design/tokens.json`, `scripts/gen_ui_tokens.py` (Dart + CSS), CSS at
  `mcp-apps/src/styles/tokens.css`, Flutter theme + primitives, Dart tests, `scripts/ci/ui_dod/test_dod_t1_tokens.py`.
  **Keep** tokens.json, the generator (minus Dart), the CSS; **remove** all Dart (R0).
- **F0** (`5a507a4`, `e61e00b`): Flutter contracts/stubs — removed entirely by R0.
- **T0** (`086070f`, `3a6416c`): Flutter-free SQL DoD harness (fixture catalog, `sqlq.py`, L1 payload layer,
  `cases/`, `queries/{stats,sync_runs,run_labels}.sql`, `export_fixtures.py` → `mcp-apps/test/fixtures`,
  `make ui-dod` 15 tests green). Browser-layer drafts parked in
  `/tmp/claude-1000/s/099929856765/scratchpad/t0/dropped/{browser.py,devserve.py,driver.mjs}` (K0 picks them up).
  **Before screenshots** of the Flutter UI exist in `/tmp/claude-1000/s/099929856765/scratchpad/ui-shots/before/`.

Still running: **C1** (ui:// resources), **C2** (BW data flow in `catalog_lineage`).

---

## 0. Target architecture (mirrors Escurel)

| Escurel | erpl-adt |
|---|---|
| `packages/escurel-ui` — Lit 3.2 kit, `esbuild.mjs`, outputs `dist/esm`, `dist/desktop`, `dist/mcp-apps/*.html`; transports `tauri` / `mcp-app` / http | `packages/erpl-adt-ui` — Lit 3 kit, `build.mjs` (esbuild), outputs **`dist/web/`** (embedded by `catalog webui`), **`dist/desktop/`** (synced to `apps/erpl-adt-desktop/ui/vendor/`), **`dist/mcp-apps/{search,entity,lineage,sync}.html`** (single-file, embedded for `resources/read`); transports `HttpTransport` (same-origin `/mcp`), `TauriTransport` (`invoke('mcp_call_cmd')`), `McpAppTransport` (SEP-1865 postMessage) |
| `apps/escurel-desktop` — Tauri 2 thin shell, `frontendDist: "ui"`, vendored kit bundle, `mcp_call_cmd` in Rust so the bearer never reaches page JS, tray, single instance, strict CSP | `apps/erpl-adt-desktop` — Tauri 2 thin shell; spawns `erpl-adt catalog webui <db> --host 127.0.0.1 --port <free> --auth-token-env ERPL_ADT_DESKTOP_TOKEN` (random token in env, never argv) or attaches to URL+token; `mcp_call_cmd` forwards JSON-RPC with `Authorization: Bearer`; tray; 1220×780 (min 900×640); Escurel CSP |
| `ui_resources.rs` — `ui://` resources, `text/html;profile=mcp-app`, `io.modelcontextprotocol/ui`, tool `_meta.ui.resourceUri` | `src/mcp/ui_resources.cpp` (C1), CMakeRC from `packages/erpl-adt-ui/dist/mcp-apps/` |

Three hosts, one set of components and tokens (`design/tokens.json` → `scripts/gen_ui_tokens.py` → CSS + a Lit
`css` module). **Built assets are committed** (`packages/erpl-adt-ui/dist/**`, `apps/erpl-adt-desktop/ui/vendor/**`),
so the C++ build needs neither Node nor Flutter; a `ui` CI job checks that `npm run build` leaves them unchanged.
The desktop app builds separately with cargo.

Read before touching the kit/desktop: `escurel/packages/escurel-ui/{esbuild.mjs,package.json,src/transport/{mcp-app,tauri,types}.ts,src/mcp-apps/*.ts,src/theme/*}`,
`escurel/apps/escurel-desktop/{Cargo.toml,tauri.conf.json,capabilities/default.json,src/main.rs (mcp_call_cmd ~l.288),src/tray.rs}`,
`escurel/docs/guides/desktop-ui.md`, Escurel `apps/escurel-desktop/ui/styles.css` (tokens, pills),
`escurel/docs/assets/ui/desktop-*.png`.

---

## 1. Process

### 1.1 Worktrees, branches, merge
```bash
git -C /home/jr/Projects/datazoo/erpl-adt-ui worktree add -b ui/<id>-<slug> ../erpl-adt-ui-<id> feat/ui-escurel
# merge: in the task worktree `git rebase feat/ui-escurel`, re-run tests; then in ../erpl-adt-ui
git merge --ff-only ui/<id>-<slug>
```
Linear history, one PR. Never touch `erpl-adt-bw-{ia,hrt,qd}`, `/home/jr/Projects/datazoo/erpl-adt`, or the BW
agents' files: `src/adt/**`, `src/storage/**`, `include/erpl_adt/{adt,storage}/**`, `test/adt/**`, `test/testdata/**`,
`scripts/gen_bw_known_names.py`.

**Generated-assets rule.** `packages/erpl-adt-ui/dist/**` and `apps/erpl-adt-desktop/ui/vendor/**` are bundles every
component task would change at once. Feature tasks **do not commit them**. After each wave the coordinator runs
`make ui` in `../erpl-adt-ui` and commits `build(ui): rebuild the kit assets`, then rebuilds the integration binary
(`erpl-build.sh "integration: release" make release`) and exports
`ERPL_ADT_BINARY=/home/jr/Projects/datazoo/erpl-adt-ui/build/erpl-adt` for the next wave. Exceptions: K0 (first
`dist/web` stub), C1 (`dist/mcp-apps` stubs).

### 1.2 Constraints block (copy verbatim into every implementer prompt)
```
- C++17, -Werror, errors via Result<T,E> (core/result.hpp); no exceptions across module boundaries.
- EVERY C++ configure/build/test run (cmake, ninja, ctest, make release/debug/test, erpl_adt_tests) AND every cargo
  build/test/clippy of the desktop app goes through
      /tmp/claude-1000/s/099929856765/scratchpad/erpl-build.sh "<task-id>: <what>" <command...>
  e.g. …/erpl-build.sh "C3: tests" cmake --build build --target erpl_adt_tests -j 6
       …/erpl-build.sh "D0: cargo test" cargo test -j 6 --manifest-path apps/erpl-adt-desktop/Cargo.toml
  (session-wide flock; VCPKG_MAX_CONCURRENCY=6 CMAKE_BUILD_PARALLEL_LEVEL=6). Never more than -j 6, never outside the
  script. The machine is overloaded and the A4H SAP container must stay responsive.
- The unit test binary (erpl_adt_tests) refuses SAP connects. Never weaken or bypass that guard.
- No SAP system: all data comes from the fixture catalog (scripts/ci/fake_bw_sap.py, test/testdata/bw).
- Kit: cd packages/erpl-adt-ui && npm ci && npm test && npm run typecheck (tsc --noEmit, strict). Do not commit
  dist/ or apps/erpl-adt-desktop/ui/vendor/ unless your task says so (generated-assets rule).
- Lit templates only; never unsafeHTML / innerHTML with catalog data.
- Red/green: write and run the failing test first, then implement.
- Commits: local only, conventional style (feat(ui): …, test(ui): …, feat(desktop): …, fix(mcp): …). NO Co-Authored-By,
  NO "Generated with" or any AI attribution line. No push, no PR.
- Fixture/demo object names only (0D_FC_PRICE, ZSDC01, ZT133E1, ZTRFN_COMPLEX, A4H, ZFIXTURES …). No customer names.
- Only edit files your task owns (plan §12). Need another file changed? Stop and report to the coordinator.
- Do not touch /home/jr/Projects/datazoo/erpl-adt or the erpl-adt-bw-* worktrees.
- No Flutter/Dart anywhere (R0 removes what exists).
```

---

## 2. Fixture catalog and SQL DoD harness (T0, merged)

### 2.1 Fixture
`scripts/ci/ui_dod/fixture_catalog.py` syncs InfoArea `ZFIXTURES` from `fake_bw_sap.py` three times: run 1 59 added;
run 2 13 unchanged; run 3 (`overrides` mutate `0D_FC_PRICE`, `ZSDC01`) 2 changed · 11 unchanged. `pin_clock.sql` makes
the pinned copy used for checked-in L2 fixtures.

Orientation facts (SQL is the authority): 59 BW entities — IOBJ 49, ADSO 3 (ZT133E1, ZSDR01, ZSDR02), HCPR 1 (ZSDC01
"Sales: orders and billing"), ELEM 3 (ZQ_SALES_BY_CUSTOMER, ZQ_SALES_OVERVIEW, ZQ_STOCK_BY_PERIOD), RSDS 1
(ZRSDS_ERP), DTPA 1 (ZDTP_ERP_SALES), TRFN 1 (ZTRFN_COMPLEX). Data flow: ZRSDS_ERP → ZTRFN_COMPLEX → ZSDR01 and
ZRSDS_ERP → ZDTP_ERP_SALES → ZSDR01 (`lineage`; also a direct ZRSDS_ERP → ZSDR01 with the field mappings),
ZSDR01/ZSDR02 → ZSDC01 (`hcpr_input`), ZSDC01 → ZQ_SALES_OVERVIEW (`xref`) and ZQ_SALES_BY_CUSTOMER
(`elem-provider`, listed in the InfoArea), ZT133E1 → ZQ_STOCK_BY_PERIOD (`xref`). `0D_FC_PRICE` KYF/CURR/SUM,
exception aggregation AV0 by 0CALDAY, unit 0CURRENCY. `0D_FC_N_STK` LAS, inflow 0D_FC_K_IN, outflow 0D_FC_K_OUT. 66
edges, all resolved: uses_iobj 43, attribute 8, lineage 5, noncumulative_flow 2, hcpr_input 2, xref 2, elem-provider 1,
exception_ref 0D_FC_PRICE→0CALDAY, unit_of 0D_FC_PRICE→0CURRENCY, trfn_lookup ZTRFN_COMPLEX→0MATERIAL. 0CALDAY used
by 0D_FC_PRICE, ZSDC01, ZT133E1; 0CURRENCY by 0D_FC_PRICE, ZSDC01. ZSDC01 union U1: ZSDR01 22 mappings, ZSDR02 21;
36 fields. ZTRFN_COMPLEX unknown parts `newerFlag`, `source.segment.element@newAttr`. No curated entities, formulas,
unresolved edges, ABAP/DDIC/CDS (R4).

### 2.2 Three DoD layers (always against SQL)
| layer | compares | where | needs |
|---|---|---|---|
| **L1 payload** | SQL == MCP tool / `resources/read` payload | pytest `scripts/ci/ui_dod/test_dod_*.py` (`make ui-dod`) | `ERPL_ADT_BINARY` |
| **L2 component** | SQL (`<case>.expected.json`) == visible text of the Lit component rendered from `<case>.payload.json` through `ReplayTransport` | vitest + happy-dom in `packages/erpl-adt-ui` | checked-in fixtures |
| **L3 browser** | SQL == text in the running UI: (a) `catalog webui` or `devserve.py` (`dist/web` + `/mcp` proxy), (b) the desktop bundle in chromium with a mock `__TAURI__` invoke forwarding to the real `/mcp`, (c) MCP apps inside `test/e2e/host.html`; plus screenshots | pytest `-m browser` (`make ui-dod-browser`) via `test/e2e/driver.mjs` (playwright-core, `/usr/bin/chromium`) | binary + dist + node deps |

Lit renders real (shadow) DOM, so `driver.mjs` reads text by walking shadow roots; no semantics hack.

### 2.3 Layout after K0
```
scripts/ci/ui_dod/   conftest.py fixture_catalog.py sqlq.py mcp_client.py dod_case.py pin_clock.sql export_fixtures.py
                     queries/<task>_*.sql   cases/<task>.py   test_dod_<task>.py          (T0, merged)
                     devserve.py browser.py test_dod_k0_browser.py                          (K0, from t0/dropped)
packages/erpl-adt-ui/test/fixtures/*.json   (K0 moves mcp-apps/test/fixtures here; FIXTURES_DIR updated)
packages/erpl-adt-ui/test/support/replay.ts (K1)   test/e2e/{driver.mjs,host.html} (K0)
```
Make: `ui-dod`, `ui-dod-fixtures` (T0); `ui-dod-browser` (K0); `ui` = `cd packages/erpl-adt-ui && npm ci && npm run
build && npm run sync-desktop` (R0, which deletes `webui`).

### 2.4 Worked example
```python
# scripts/ci/ui_dod/test_dod_c3_edges.py
def test_depends_on_0d_fc_price(sql, mcp):
    want = sql("c3_depends_on", name="0D_FC_PRICE")      # 0CALDAY exception_ref, 0CURRENCY unit_of
    got = mcp.tool("catalog_edges", {"id": sql.id_of("0D_FC_PRICE"), "direction": "out"})["edges"]
    assert sorted({(e["to_technical_name"], e["kind"]) for e in got}) == [(r["technical_name"], r["kind"]) for r in want]
```
```ts
// packages/erpl-adt-ui/test/components/entity/rail.dod.test.ts
it('USED BY of 0CALDAY equals SQL', async () => {
  const want = expected('rail_0calday');
  const el = await mount('erpl-entity-rail', { entityId: want.id }, replay('rail_0calday'));
  expect(section(el, 'USED BY').rows).toEqual(want.used_by.map((r: any) => `${r.technical_name} ${kindLabel(r.kind)}`));
});
```
(Helper names are illustrative; use the real `sqlq`/`mcp_client` APIs from T0.)

---

## 3. Use cases (all on the fixture)

- **UC1 BW developer.** Searches `0D_FC_PRICE`: title "Price per Unit of Measure (Analytic Engine - Demo)", subtitle
  `BW · IOBJ · 0D_FC_PRICE · extracted today`; BW section AV0 by 0CALDAY, unit 0CURRENCY; DEPENDS ON 0CALDAY
  (exception ref), 0CURRENCY (unit of); opens 0CALDAY → USED BY 0D_FC_PRICE, ZSDC01, ZT133E1; follows ZSDC01.
- **UC2.** `0CURRENCY` USED BY ZSDC01 (uses), 0D_FC_PRICE (unit of).
- **UC3 Analyst.** DOMAINS → BW (59) → HCPR (1) → ZSDC01: union U1, ZSDR01 22 / ZSDR02 21 mappings; 36 fields.
- **UC4.** `0D_FC_N_STK`: LAS, inflow 0D_FC_K_IN, outflow 0D_FC_K_OUT.
- **UC5.** `ZTRFN_COMPLEX`: pill "Incomplete", "2 parts not read", expand shows both paths.
- **UC6 Admin.** Sync status: strip (59 entities, …, unresolved 0, curated 0); runs "2 changed · 11 unchanged",
  "13 unchanged", "59 added".
- **UC7 Steward.** Curates 0D_FC_PRICE: definition "Price per base unit, averaged per calendar day (AV0)", owner
  "Sales Controlling", LOB "Sales", confidentiality "Internal" → pill "Curated".
- **UC8 Integrator.** Export → InfoArea ZFIXTURES → OpenMetadata → `erpl-adt catalog build --sid A4H --infoarea
  ZFIXTURES --format openmetadata` (the Flutter screen wrongly always wrote `--package`).
- **UC9 Claude Desktop.** `erpl-adt mcp --catalog-db fixture.duckdb`: `catalog_get` has
  `_meta.ui.resourceUri=ui://erpl-adt/entity`; the entity app renders 0D_FC_PRICE and loads USED BY via `tools/call`;
  same for search, lineage, sync.
- **UC10 Lineage.** ZSDR01 DOWNSTREAM → ZSDC01 and its two queries (C2). `catalog_lineage` `direction: "up"` from
  ZSDC01 reaches ZRSDS_ERP; downstream of ZRSDS_ERP reaches the queries.
- **UC11 Desktop user.** Opens "erpl-adt Catalog", first run "Open catalog…" → `fixture.duckdb`; the app starts
  `catalog webui` on a free loopback port with a random token and shows the same Discover view; tray "Running · A4H ·
  59 objects", "Copy Claude Desktop config" (stdio `erpl-adt mcp --catalog-db <db>`), Quit stops the child. The token
  is nowhere in page JS, argv or the page's network log.

---

## 4. Waves, launch order, branches

| wave | task | branch | one line |
|---|---|---|---|
| 0 (running) | C1 | `ui/c1-mcp-resources` | ui:// resources, capabilities, tool `_meta`; **embed from `packages/erpl-adt-ui/dist/mcp-apps/`** |
| 0 (running) | C2 | `ui/c2-bw-dataflow` | `catalog_lineage` follows BW `hcpr_input` (R1) |
| **0b — start now** | K0 | `ui/k0-kit` | Lit kit scaffold, esbuild build (web/desktop/mcp-apps), tokens move, primitives, router, component stubs, browser layer |
| **0b — start now** | C3 | `ui/c3-edges` | `catalog_edges` (outgoing/incoming) + endpoint names on all edge payloads (C++ only) |
| **0b — start now** | D0 | `ui/d0-desktop` | Tauri 2 shell `apps/erpl-adt-desktop`: spawn/attach `catalog webui`, Rust `mcp_call_cmd`, tray, settings |
| 1 | K1 | `ui/k1-transports` | TS models (port of Dart models), `CatalogTransport` + Http/Tauri/McpApp/Replay transports (after K0 step 1) |
| 1 | R0 | `ui/r0-remove-flutter` | delete `flutter/`, Dart outputs, `make webui`, Flutter CI steps, docs/help/comments; CMake → `dist/web` (after K0) |
| 2 | V1 | `ui/v1-shell` | sidebar shell (NAVIGATE/DOMAINS counts, footer), routes, `web-entry.ts` |
| 2 | V2 | `ui/v2-discover` | three-column Discover explorer |
| 2 | V3 | `ui/v3-entity-page` | one scrolling entity page: header+pill, business context, fields table, … menu |
| 2 | V4 | `ui/v4-bw-section` | BW section without cards (IOBJ/ADSO/HCPR/TRFN, incomplete) |
| 2 | V5 | `ui/v5-rail` | rail: PROVENANCE, DEPENDS ON, USED BY, DOWNSTREAM, DRIVERS (after C3) |
| 2 | V6 | `ui/v6-sync` | sync status strip + run rows |
| 2 | V7 | `ui/v7-relationships` | Relationships toolbar tabs, unresolved muted italic (after C3) |
| 2 | V8 | `ui/v8-export` | feed export: scopes, format tiles, command bar (`--infoarea` for BW) |
| 2 | V9 | `ui/v9-curate` | curate form, Unsaved pill, canonical confidentiality |
| 3 | M1–M4 | `ui/m1-app-search` … `ui/m4-app-sync` | the four MCP apps as entries over the same components |
| 3 | D1 | `ui/d1-desktop-kit` | desktop entry with TauriTransport, vendor sync, desktop L3 |
| 3 | V10 | `ui/v10-polish` | dark scheme, focus, a11y, full L3 sweep on the embedded webui |
| 4 | Q1 | — | agent-crew review, backends codex + claude |
| 5 | X1…Xn | `ui/x<n>-<slug>` | fixes by file owner |
| 6 | S1 | — | assets + binary + desktop build, full gate, after screenshots, delete plan, PR text |

**Launch order.**
1. **Now:** K0, C3, D0 (C1, C2 keep running).
2. When **K0 step 1** (package skeleton) is merged: **K1**.
3. When **K0** is merged: **R0**.
4. When **K0 + K1** are merged (+ asset/binary rebuild): **V4, V3, V2, V1, V6** (cap 5), then **V8, V9**;
   **V5, V7** once C3 is also merged.
5. Wave 3 after all V merged + rebuild: **M1–M4, D1, V10**.

Merge order: C1, C2 → K0 (step 1, step 2) → C3 → D0 → K1 → R0 → V4, V3, V2, V1, V6, V8, V9, V5, V7 → M1–M4, D1, V10.

---

## 5. What to tell the running agents (relay now)

- **C1:** CMakeRC source for the MCP apps is `packages/erpl-adt-ui/dist/mcp-apps/{search,entity,lineage,sync}.html`
  (not `mcp-apps/dist/`); commit the four stubs there (valid single-file HTML, inline tokens, no external URL). Library
  always on. Everything else unchanged. If already finished with the old path, report; R0 moves path + stubs.
- **C2:** unchanged.
- **T0:** done. K0 takes over `devserve.py`, `browser.py`, `driver.mjs` from `scratchpad/t0/dropped/` and moves
  `FIXTURES_DIR`.

---

## 6. Wave 0b

### K0 — Lit kit scaffold, build, tokens, primitives, router, stubs, browser layer
- **Worktree** `../erpl-adt-ui-k0`. Merges in **two steps**: step 1 = `package.json`, `package-lock.json`,
  `tsconfig.json`, `build.mjs`, `vitest.config.ts`, empty `src/index.ts`, green `npm test`/`npm run build` (merge at
  once so K1 can start); step 2 = the rest.
- **Owns:** `packages/erpl-adt-ui/{package.json,package-lock.json,tsconfig.json,build.mjs,vitest.config.ts,.gitignore}`,
  `src/index.ts`, `src/theme/**`, `src/components/shared/**`, `src/shell/router.ts`, stub elements
  `src/components/{shell,discover,entity,bw,sync,relationships,export,curate}/index.ts`, stub `src/web-entry.ts`,
  `src/desktop-entry.ts`, empty `src/mcp-apps/`, `src/transport/types.ts` (empty stub, K1 fills), `scripts/sync-desktop.mjs`,
  `test/support/mount.ts`, `test/e2e/{driver.mjs,host.html}`, `test/theme/**`, `test/components/shared/**`,
  `test/shell/**`, first `dist/web/` stub; `scripts/gen_ui_tokens.py` (drop Dart output; write
  `packages/erpl-adt-ui/src/theme/tokens.css` + `tokens.css.ts`); `scripts/ci/ui_dod/test_dod_t1_tokens.py` (CSS only
  + WCAG contrast checks ported from T1's Dart test: ink-subtle on canvas ≥ 4.5, `inkSubtleOnSidebar` #606F85 on
  sidebar ≥ 4.5); `scripts/ci/ui_dod/export_fixtures.py` + `test_dod_harness.py` (only `FIXTURES_DIR` →
  `packages/erpl-adt-ui/test/fixtures`); `scripts/ci/ui_dod/{devserve.py,browser.py,test_dod_k0_browser.py}`;
  `Makefile` (`ui-dod-browser` target only); deletes `mcp-apps/` (moves `test/fixtures/*` and `tokens.css`).
- **Decisions here:** Lit 3 (`lit`; `@lit/context` allowed) — matches Escurel. devDeps: `esbuild`, `typescript`,
  `vitest`, `happy-dom`, `playwright-core`. Deterministic builds (no timestamps). `build.mjs` fails on any
  `http://`/`https://` URL, `<link`, or external `<script src` in outputs. Outputs: `dist/web/{index.html,
  erpl-adt-ui.js,erpl-adt-ui.css,favicon.svg}`; `dist/desktop/{erpl-adt-ui.js,erpl-adt-ui.css}` (`sync-desktop.mjs`
  copies them to `apps/erpl-adt-desktop/ui/vendor/`); `dist/mcp-apps/<name>.html` per existing
  `src/mcp-apps/<name>-app.ts`, CSS+JS inline (as `escurel-ui/esbuild.mjs` §3).
- **Primitives** (T1's Dart widgets are the behavioural spec): `<erpl-pill kind=success|warning|danger|neutral|primary>`
  (soft fill, 1px border, dot), `<erpl-section-label>`, `<erpl-divided-table>` (expandable rows), `<erpl-kv-table>`
  (muted keys), `<erpl-page-header title subtitle>` (pill/actions slots), `<erpl-meta>`; `formatRelative(date, now)`,
  `changeLabel(run)` (same rule as `queries/run_labels.sql`), `kindLabel(kind)` (`unit_of` "unit of", `exception_ref`
  "exception ref", `uses_iobj` "uses", `hcpr_input` "input", …). Type at 13px base: page title 16/600, entity title
  18/700, caps label 11/600, meta 11, mono 12. Sidebar text uses `--ink-subtle-on-sidebar`.
- **Router:** tiny history router: `/`, `/entity/:id`, `/entity/:id/relate`, `/curate/:id`, `/admin/sync`,
  `/admin/feed`; works behind the webui SPA fallback and in Tauri.
- **Contracts (fixed tags/properties):** `<erpl-app-shell .transport>` (V1), `<erpl-sidebar>` (V1),
  `<erpl-discover selected-id>` (V2), `<erpl-entity-page entity-id>` (V3), `<erpl-bw-section .entity>` (V4),
  `<erpl-entity-rail entity-id>` (V5), `<erpl-sync-status>` (V6), `<erpl-relationships entity-id lens>` (V7),
  `<erpl-feed-export>` (V8), `<erpl-curate entity-id>` (V9). Transport is provided via `@lit/context` from the shell
  (or a standalone `transport` property for MCP apps).
- **Red first:** `test/theme/tokens.test.ts`; `test/components/shared/*.test.ts` (pill dot+label, table rows/dividers,
  formatRelative, changeLabel == `sync.expected.json` labels, kindLabel); `test/shell/router.test.ts` (incl. `/`);
  `test_dod_t1_tokens.py` (generator `--check` + contrast); `build.test.mjs` (rejects an external-URL fixture; mcp-app
  output is one file); `test_dod_k0_browser.py -m browser` (devserve shows the stub shell).
- **SQL DoD:** `changeLabel` vs `run_labels.sql` via `sync.expected.json` (L2); harness browser self-test (L3 plumbing).
- **Done:** `npm test`, `npm run typecheck`, `npm run build`, `gen_ui_tokens.py --check`, `make ui-dod` green.

### C3 — `catalog_edges` and endpoint names (C++ only)
- **Worktree** `../erpl-adt-ui-c3`; C++ via `erpl-build.sh`; merges after C1, C2.
- **Owns:** `src/mcp/catalog_tool_handlers.cpp` (new tool + name enrichment; not `kDataFlow` = C2),
  `src/mcp/tool_metadata.cpp` (row `{"catalog_edges","Read catalog edges",Reads()}`), `src/mcp/tool_output_schemas.cpp`
  (only if catalog tools declare schemas there), `src/mcp/ui_resources.cpp` (one mapping line `catalog_edges` →
  `ui://erpl-adt/lineage`, after C1), `test/mcp/test_catalog_tool_handlers.cpp` (appended),
  `scripts/ci/ui_dod/{cases/c3.py,queries/c3_*.sql,test_dod_c3_edges.py}`. Existing `ICatalogStore::GetEdgesFrom/To`
  + entity lookups only; no storage change. (The rev. 2 Dart client part is dropped; K1 owns the TS client.)
- **Tool:** `catalog_edges {id, direction:"out"|"in"="out", kinds?:[string], max_results=50, cursor}` →
  `{edges, has_more, next_cursor}` + cache meta; read-only.
- **Names:** every edge from `catalog_edges`, `catalog_where_used` and the `catalog_lineage` chain gains
  `from_technical_name`, `from_object_type`, `from_display_name`, `to_*` likewise; null when that side is not in
  `entities`; each distinct id resolved once per call; existing keys unchanged.
- **Red first:** Catch2 `[catalog][edges]`: direction, kinds filter, paging, names, null for a dangling `to_id`;
  `where_used` carries names; `tools/list` lists `catalog_edges` read-only.
- **SQL DoD (L1):**
  ```sql
  -- c3_used_by.sql ($name)
  SELECT DISTINCT f.technical_name, x.kind FROM edges x JOIN entities f ON f.id=x.from_id JOIN entities t ON t.id=x.to_id
  WHERE t.technical_name=$name ORDER BY 1,2;          -- 0CALDAY: 0D_FC_PRICE exception_ref | ZSDC01 uses_iobj | ZT133E1 uses_iobj
  -- c3_depends_on.sql ($name)
  SELECT DISTINCT t.technical_name, x.kind FROM edges x JOIN entities f ON f.id=x.from_id LEFT JOIN entities t ON t.id=x.to_id
  WHERE f.technical_name=$name ORDER BY 1,2;          -- 0D_FC_PRICE: 0CALDAY exception_ref | 0CURRENCY unit_of
  ```
  == `catalog_where_used` / `catalog_edges out` (names, kinds; deduplicated by (name, kind)).
- **Done:** Catch2 + full ctest green via wrapper; `make ui-dod` green.

### D0 — Tauri 2 desktop shell `apps/erpl-adt-desktop`
- **Worktree** `../erpl-adt-ui-d0`; every cargo run via `erpl-build.sh`, `-j 6`; share
  `CARGO_TARGET_DIR=/home/jr/Projects/datazoo/erpl-adt-ui/apps/erpl-adt-desktop/target` across desktop worktrees.
- **Owns:** `apps/erpl-adt-desktop/**` except `ui/vendor/**`: `Cargo.toml` (own `[workspace]`, like Escurel; tauri 2
  `tray-icon`, plugins `dialog`, `opener`, `single-instance`; `ureq` or `reqwest`; `getrandom`/`rand`),
  `Cargo.lock`, `build.rs`, `tauri.conf.json`, `capabilities/default.json`, `icons/` (generic catalog glyph, no
  third-party brand), `src/{main.rs,lib.rs,catalog_server.rs,mcp_bridge.rs,tray.rs,settings.rs}`,
  `ui/{index.html,app.css}` (loads `vendor/erpl-adt-ui.js`, mounts `<erpl-app-shell>`; placeholder "Kit not built"
  while vendor is missing); `.gitignore` lines for `apps/erpl-adt-desktop/{target,gen}/`.
- **Behaviour:** `catalog_server.rs` finds `erpl-adt` (settings → `ERPL_ADT_BIN` → sibling of the app executable →
  `PATH`), picks a free loopback port, generates a 32-byte random token, spawns `erpl-adt catalog webui <db> --host
  127.0.0.1 --port <p> --auth-token-env ERPL_ADT_DESKTOP_TOKEN` with the token **only in the env**, waits for
  `/healthz`, kills the child on Quit/exit; attach mode (URL+token from settings). `mcp_bridge.rs`:
  `mcp_call_cmd(method, params) -> Value` POSTs JSON-RPC to `/mcp` with `Authorization: Bearer` (blocking client in
  `spawn_blocking`), errors as strings; the page never sees token or port. Commands: `get_status_cmd`,
  `open_catalog_cmd(path)`, `pick_catalog_cmd` (`*.duckdb`), `reveal_path_cmd`, `copy_claude_config_cmd`. Tray: status
  line, Open window, Open catalog…, Copy Claude Desktop config, Quit. Window 1220×780, min 900×640, bg #FFFFFF,
  identifier `io.erpl.adt.desktop` (R14). CSP from Escurel (`default-src 'self'; … connect-src 'self' ipc:
  http://ipc.localhost; …`). Capabilities: `core:default` + only the dialog/opener permissions used. Settings (last
  catalog) in the OS config dir.
- **Red first (cargo test):** binary discovery order; spawn argv has no token, env has it; `mcp_call` sends the bearer
  (against a `TcpListener` stub); Claude config JSON shape; settings round trip; `#[ignore] fixture_round_trip`
  (with `ERPL_ADT_BINARY` + fixture DB: start server, `catalog_stats` through `mcp_call`, compare with `duckdb` CLI
  `SELECT count(*) FROM entities`).
- **SQL DoD (L1 desktop path):** `fixture_round_trip` run with `-- --ignored` once the fixture DB is built by
  `fixture_catalog.py`.
- **Done:** `cargo build`, `cargo test`, `cargo clippy -- -D warnings` green via wrapper; the window opens locally
  (`cargo run`) with the placeholder. Bundling (`cargo tauri build`) not required.

---

## 7. Wave 1

### K1 — Models, transports, replay
- **Worktree** `../erpl-adt-ui-k1`; after K0 step 1.
- **Owns:** `packages/erpl-adt-ui/src/models/**`, `src/transport/**` (incl. `types.ts`), `test/models/**`,
  `test/transport/**`, `test/support/replay.ts`, `test/fixtures/legacy/**`,
  `scripts/ci/ui_dod/{cases/k1.py,test_dod_k1_transport.py}`.
- **Models:** port `flutter/erpl_catalog_kit/lib/client/{catalog_models,catalog_bw_models}.dart` to TS types + parse
  functions (same tolerance/defaults; `isCurated` = `biz_curated_by || biz_curated_at`); `CatalogEdgeRef` with C3's
  name fields; `CatalogStats` with `schemaVersion`, `cacheSyncedAt`, `cacheLastRun` (cache meta every tool emits).
  Copy the Dart test fixtures `test/fixtures/{adso,hcpr,iobj_*,trfn}.json` to `test/fixtures/legacy/` **before** R0
  deletes them, with parse tests covering what the Dart BW model tests covered.
- **`CatalogTransport`:** `search`, `getEntity`, `whereUsed`, `edgesFrom`, `lineage`, `driverTree`, `syncStatus`,
  `stats`, `objectTypes`, `objectSubtypes`, `annotate`, `callTool(name,args)`. Implementations: `HttpTransport`
  (same-origin `/mcp`; `structuredContent`, fallback `content[0].text`; `CatalogError`), `TauriTransport`
  (`window.__TAURI__.core.invoke('mcp_call_cmd', {method, params})`, injectable invoke, `__ERPL_MOCK_TAURI__`
  fallback for L3, like Escurel `transport/tauri.ts`), `McpAppTransport` (SEP-1865 like Escurel
  `transport/mcp-app.ts`: `ui/initialize`, `initialized`, `tool-input`, `tool-result`, `tools/call`, `size-changed`,
  `resource-teardown`; ignore messages whose source is not `window.parent`), `ReplayTransport` (from
  `<case>.payload.json`; unknown call fails naming the missing key).
- **Red first:** parse tests (legacy + T0 fixtures); per-transport tests (fetch / invoke / postMessage mocks); source
  filtering; error mapping.
- **SQL DoD (L1+L2):** `test_dod_k1_transport.py` starts `catalog webui`, runs `HttpTransport.stats()` through a
  node one-liner and asserts `schemaVersion == SELECT max(version) FROM schema_version`, `entityCount == SELECT
  count(*) FROM entities`; L2 `stats` case parses equal to `stats.expected.json`.

### R0 — Remove Flutter completely
- **Worktree** `../erpl-adt-ui-r0`; after K0 (needs `dist/web`); C++ via wrapper.
- **Owns:** `flutter/**` (delete: T1's Dart theme/primitives/tests, F0's contracts, all screens); `Makefile` (delete
  `webui`, add `ui`); `CMakeLists.txt` webui block (`WEBUI_WEB_DIR` → `packages/erpl-adt-ui/dist/web`, comments; keep
  `ERPL_ADT_HAVE_WEBUI` + fallback for a tree without `dist/web`, message says `make ui`; if C1 merged with
  `mcp-apps/dist`, repoint that CMakeRC path too); `.github/workflows/{build,release}.yaml` (delete Flutter setup,
  unzip-for-flutter, `flutter build web`; add the `ui` job, R5); `scripts/ci/webui_smoke.py` (text; assert `/` serves
  the kit — `<erpl-app-shell` in index.html — and `/erpl-adt-ui.js` is `application/javascript`);
  `src/cli/command_executor.cpp` (help text only: "Flutter web catalog client" → "catalog web UI");
  `src/mcp/mcp_http_server.cpp`, `include/erpl_adt/mcp/mcp_http_server.hpp` (comments, fallback message);
  `test/mcp/test_mcp_http_server.cpp` (test name + assertion on `<erpl-app-shell`), `test/mcp/test_catalog_tool_handlers.cpp`
  (comment l.525); `README.md`, `CLAUDE.md` (catalog web UI section: kit, `make ui`, desktop app), `AGENTS.md` if it
  mentions it, `docs/bw-rich-metadata-concept.md` (§8.6 + test notes: kit instead of Flutter, decisions kept);
  `CHANGELOG.md` entry ("catalog web UI rewritten as a Lit component kit; Flutter removed; desktop app");
  `.gitignore` (drop Flutter entries, add `packages/erpl-adt-ui/node_modules/`); `scripts/ci/test_no_flutter.py`.
- **Red first:** `test_no_flutter.py` — `git grep -il flutter` lists only `CHANGELOG.md` and this plan (S1 then
  deletes the plan); `webui_smoke.py` kit assertions; Catch2 "serves the embedded catalog web UI" on `<erpl-app-shell`.
- **SQL DoD (L1):** `webui_smoke.py` gains: `catalog_get(0D_FC_PRICE).bw.infoobject.exception_aggregation` == SQL
  (`AV0`) and `catalog_stats.entity_count` == `SELECT count(*) FROM entities`.
- **Done:** full ctest via wrapper, `webui_smoke.py`, `make ui-dod`, `test_no_flutter.py` green; no Flutter in CI YAML.

---

## 8. Wave 2 — views (Lit components)

Common: branch `ui/v<n>-<slug>`, worktree `../erpl-adt-ui-v<n>`. Owns `packages/erpl-adt-ui/src/components/<area>/**`,
`test/components/<area>/**`, `scripts/ci/ui_dod/{cases/v<n>.py,queries/v<n>_*.sql,test_dod_v<n>.py}` and its own
`test/fixtures/<case>.*` (from `make ui-dod-fixtures`, own cases only). No `dist/` commits. L2 mounts with
`ReplayTransport`; L3 uses `devserve.py` on a locally built (uncommitted) `dist/web`. Escurel look: white canvas, 1px
dividers, caps section labels, one accent #0B5D56, muted semantic pills, no cards, shadows ≤ xs, padding 24–32, 24
between sections. Confidentiality compared case-insensitively; canonical `Public | Internal | Confidential`.

### V1 — Shell + sidebar (`components/shell/**`, `src/web-entry.ts`)
220px sidebar: NAVIGATE (Discover = entity count; Sync status with warning dot when the latest run is
partial/interrupted; Export), DOMAINS (ABAP, DDIC, CDS, BW with counts, 0 muted; click filters Discover), footer
`A4H · schema v4 · synced 09:10` (from `CatalogStats`). All routes inside the shell, incl. Relationships and Curate.
`web-entry.ts` mounts the shell with `HttpTransport`.
- Red: sidebar labels; every route shows the sidebar; counts from replay; `v1_sidebar.dod.test.ts`.
- SQL DoD (L2+L3):
  ```sql
  -- v1_domain_counts.sql
  SELECT d.domain, coalesce(n,0) n FROM (VALUES ('ABAP'),('DDIC'),('CDS'),('BW')) d(domain)
  LEFT JOIN (SELECT domain, count(*) n FROM entities GROUP BY domain) c USING (domain);   -- BW 59, others 0
  -- v1_footer.sql
  SELECT (SELECT max(version) FROM schema_version) schema_version,
         (SELECT strftime(finished_at,'%H:%M') FROM sync_runs ORDER BY started_at DESC, id DESC LIMIT 1) synced;
  ```

### V2 — Discover three-column explorer (`components/discover/**`)
Left: "Search catalog…", domain → type tree with counts (`catalog_object_types`, subtypes where present), flat rows
(mono name, muted display name); middle `<erpl-entity-page>`; right `<erpl-entity-rail>`; `/entity/:id` keeps the
layout; ↑/↓/Enter. No chip rows, cards, "Smart match", chevrons. Below 1100px the rail moves under the page.
- Red: three columns; BW/IOBJ 45 in the tree; row click routes; `v2_discover.dod.test.ts`.
- SQL DoD (L1+L2+L3):
  ```sql
  -- v2_type_tree.sql      (== catalog_object_types)
  SELECT domain, object_type, count(*) n FROM entities GROUP BY ALL ORDER BY ALL;
  -- v2_rows_by_type.sql ($domain,$type)   BW/HCPR -> ZSDC01 | Sales: orders and billing
  SELECT technical_name, display_name FROM entities WHERE domain=$domain AND object_type=$type ORDER BY technical_name;
  -- v2_search_top.sql ($name)  (== catalog_search {query:$name} hits[0])
  SELECT id, technical_name FROM entities WHERE technical_name=$name;
  ```

### V3 — Entity page (`components/entity/page*`)
One scrolling page; title 18/700, mono subtitle `BW · HCPR · ZSDC01 · extracted today`; one pill (Incomplete >
Curated > Stale only when > 7 days); Curate primary, `…` menu (Export, Relationships); Business context one untinted
section ("Not curated yet" + link when empty); `<erpl-bw-section>`; fields `<erpl-divided-table>` (name mono, role,
type `CURR(17,2)`, description; expand: check table, fixed values, annotations). Removed: System-extracted badge,
sparkles, Fresh dot, Entity ID/Domain/Type rows.
- Red: no tabs; exactly one pill; subtitle format; field rows; Curated when `isCurated`; lowercase "internal" shown;
  `v3_entity.dod.test.ts`.
- SQL DoD (L2+L3):
  ```sql
  -- v3_header.sql ($name)
  SELECT display_name, domain, object_type, technical_name, extracted_at,
         EXISTS (SELECT 1 FROM bw_unknown_parts u WHERE u.entity_id=e.id) incomplete,
         (biz_curated_by IS NOT NULL OR biz_curated_at IS NOT NULL) curated        -- = isCurated (pill)
  FROM entities e WHERE technical_name=$name;
  -- v3_fields.sql ($name)                                                   ZSDC01: 36 rows
  SELECT f.name, f.role, f.data_type, f.length, f.decimals, f.description FROM fields f
  JOIN entities e ON e.id=f.entity_id WHERE e.technical_name=$name ORDER BY f.name;
  ```

### V4 — BW section (`components/bw/**`)
Caps labels (INFOOBJECT, ATTRIBUTES, UNION U1, MAPPINGS, RULES, SETTINGS), `<erpl-kv-table>` / `<erpl-divided-table>`,
no cards; InfoObject references link when in the catalog. KYF "AV0 by 0CALDAY", unit, inflow/outflow; CHA master
data/texts/hierarchies/attributes; ADSO settings as text; HCPR inputs + target ← source mappings (≤ 200 rows drawn,
filter for the rest); TRFN rules + routines; Incomplete: one muted line "N parts not read", expand lists paths.
- Red: per-type tests on `test/fixtures/legacy/*` (behaviours of the deleted Dart BW tests); no card element;
  `v4_bw.dod.test.ts`.
- SQL DoD (L1+L2+L3):
  ```sql
  -- v4_iobj.sql ($name)
  SELECT i.iobj_type,i.data_type,i.aggregation,i.exception_aggregation,i.exception_ref_iobj,i.unit_iobj,
         i.inflow_iobj,i.outflow_iobj,i.fixed_unit,i.fixed_currency
  FROM bw_infoobjects i JOIN entities e ON e.id=i.entity_id WHERE e.technical_name=$name;
  -- v4_hcpr_inputs.sql:  node,input,provider,provider_type FROM bw_hcpr_inputs ORDER BY node,ordinal
  -- v4_hcpr_mapping_counts.sql: node,input,count(*) FROM bw_hcpr_mappings GROUP BY ALL  -> U1 ZSDR01 22, U1 ZSDR02 21
  -- v4_adso.sql: bw_adso_settings flags (ZT133E1);  v4_trfn_rules.sql: rule_type,count(*) GROUP BY ALL
  -- v4_unknown.sql: path FROM bw_unknown_parts ORDER BY ordinal  (ZTRFN_COMPLEX)
  ```

### V5 — Entity rail (`components/entity/rail*`) — after C3
300px: PROVENANCE, DEPENDS ON (`edgesFrom`), USED BY (`whereUsed`, first 20 + "Show all N"), DOWNSTREAM (`lineage`
≤ 3), DRIVERS (hidden when empty); names from the edge name fields, no per-row `getEntity`.
- Red: labels; DRIVERS hidden; navigation; `v5_rail.dod.test.ts`.
- SQL DoD (L1+L2+L3): `c3_used_by.sql` (0CALDAY, 0CURRENCY), `c3_depends_on.sql` (0D_FC_PRICE), `v5_provenance.sql`
  (`system_sid, package_or_infoarea, changed_by, changed_at, extracted_at`), `v5_drivers.sql` (fields with non-empty
  formula; empty set on the fixture), `downstream.sql` (C2's recursive CTE over the data-flow kinds; ZSDR01 → ZSDC01
  @ 1).

### V6 — Sync status (`components/sync/**`)
`<erpl-page-header>` with last run, pill only when not ok; stat strip (Entities · Fields · Edges · Unresolved ·
Curated); runs as divided rows with `changeLabel`; no cards, no green icons.
- Red: label rule table; `v6_sync.dod.test.ts`.
- SQL DoD (L1+L2+L3): `run_labels.sql` (T0; '2 changed · 11 unchanged' | '13 unchanged' | '59 added') and `stats.sql`
  (T0; same predicates as `DuckDbCatalogStore::Stats()`: unresolved = `resolution != 'resolved'`, curated =
  `biz_definition IS NOT NULL`).

### V7 — Relationships (`components/relationships/**`) — after C3
Inside the shell; toolbar tabs Used by · Depends on · Downstream · Drivers; divided rows; unresolved edges muted
italic (synthetic payload, R4); paging via `next_cursor`.
- SQL DoD: `c3_used_by.sql` (0CALDAY), `c3_depends_on.sql` (0D_FC_PRICE), `downstream.sql` (ZSDR01);
  `SELECT count(*) FROM edges WHERE to_id=$id` == total after paging.

### V8 — Feed export (`components/export/**`)
Scope list from the catalog (`--infoarea` for BW, `--package` otherwise), format tiles (JSON feed, OpenMetadata,
Mermaid), mono command bar with Copy. No step circles, no "not tracked yet".
- SQL DoD (L1+L2): `v8_scopes.sql` = `SELECT domain, package_or_infoarea scope, count(*) n FROM entities WHERE
  package_or_infoarea IS NOT NULL GROUP BY ALL ORDER BY ALL` (BW ZFIXTURES 6); run the copied command (+ fake server
  host/port) against `fake_bw_sap` and assert the feed holds the six `ZFIXTURES` names. If `catalog build` rejects
  `--infoarea` with `--format`, stop and report (R11).

### V9 — Curate (`components/curate/**`)
Labels above inputs; confidentiality select with canonical values, mapping a stored lowercase value to the canonical
item; "Unsaved changes" warning pill; Cancel + Save bottom-right; after Save back to the entity (Curated pill).
- SQL DoD (L1, on a DB copy):
  ```sql
  -- v9_curated.sql ($name)
  SELECT biz_definition, biz_owner, biz_lob, biz_confidentiality,
         (biz_curated_by IS NOT NULL OR biz_curated_at IS NOT NULL) curated FROM entities WHERE technical_name=$name;
  ```
  After `catalog_annotate` with UC7 values the row equals them; `catalog_stats.curated_entity_count` ==
  `SELECT count(*) FROM entities WHERE biz_definition IS NOT NULL` (1).

---

## 9. Wave 3

### M1–M4 — MCP apps from the same components
Each owns `src/mcp-apps/<name>-app.ts`, `test/mcp-apps/<name>.test.ts`, its cases/queries/`test_dod_m<n>.py`. The entry
creates `McpAppTransport`, awaits `tool-result` (or `tool-input` then calls itself), mounts the components in a compact
one-column layout (no sidebar). Common red: L2 from payloads; built HTML single file < 250 KiB, no external URL; L3 in
`host.html?app=<name>&tool=…&args=…`.
- **M1 search** (`catalog_search`, `catalog_object_types`, `catalog_object_subtypes`) — Discover left column. DoD
  `v2_type_tree.sql`, `v2_rows_by_type.sql` (BW, HCPR), `v2_search_top.sql`.
- **M2 entity** (`catalog_get`) — V3+V4+V5 in one column; USED BY click loads that entity in-app. DoD `v3_header.sql`,
  `v4_iobj.sql` (0D_FC_PRICE, 0D_FC_N_STK), `v4_hcpr_mapping_counts.sql`, `v4_unknown.sql`, `c3_used_by.sql`,
  `c3_depends_on.sql`.
- **M3 lineage** (`catalog_where_used`, `catalog_lineage`, `catalog_driver_tree`, `catalog_edges`) — V7. DoD
  `c3_used_by.sql` (0CURRENCY), `downstream.sql` (ZSDR01).
- **M4 sync** (`catalog_sync_status`, `catalog_stats`) — V6. DoD `stats.sql`, `run_labels.sql`.

### D1 — Desktop integration (`ui/d1-desktop-kit`)
Owns `packages/erpl-adt-ui/src/desktop-entry.ts`, `apps/erpl-adt-desktop/ui/{index.html,app.css}`, desktop
status/tray wiring in `apps/erpl-adt-desktop/src/**`, `scripts/ci/ui_dod/test_dod_d1_desktop.py`. L3: the desktop
bundle in chromium with `__ERPL_MOCK_TAURI__.invoke` forwarding `mcp_call_cmd` to the real `/mcp`; shell counts and
the 0D_FC_PRICE page == SQL; assert page JS makes no direct HTTP request to the server. Footer shows the catalog file
name. Optional `tauri-driver` smoke (R6). Red: the mock-invoke L3 test; Rust test that `copy_claude_config_cmd`
names the open catalog.

### V10 — Polish + full L3 sweep (`ui/v10-polish`)
Owns `src/theme/**` after K0 (dark scheme via `prefers-color-scheme`, derived by the generator from the accent), focus
rings, `scripts/ci/ui_dod/test_dod_v10_browser.py` (every L3 case of V1–V9 in one session on the **embedded**
`catalog webui` after the integration rebuild); dark contrast tests.

---

## 10. Waves 4–6

- **Q1 (wave 4) agent-crew review** on `git diff feat/bw-rich-metadata...feat/ui-escurel`, **backends codex, claude
  only** (muse has a billing error). Personas: correctness; security (postMessage source/origin, no `unsafeHTML`, CSP,
  bearer never in page JS/argv, CMakeRC resources, Tauri capabilities); design/usability vs Escurel screenshots;
  testing (are the SQL DoD comparisons real, not tautologies); maintainability. Give it this plan, the approved
  high-level plan, the before screenshots.
- **X1…Xn (wave 5)** one worktree per owning file group, red test first, DoD re-run. Then rebase `feat/ui-escurel` on
  the latest `feat/bw-rich-metadata`, `make ui-dod-fixtures`; expected values follow the data, tests stay green
  without edits.
- **S1 (wave 6):** `make ui` (commit assets) → `erpl-build.sh "S1: release" make release` → `erpl-build.sh "S1:
  desktop" cargo build --release -j 6 --manifest-path apps/erpl-adt-desktop/Cargo.toml`. Gate: `erpl-build.sh "S1:
  ctest" ctest --test-dir build --output-on-failure -j 6`; `npm test && npm run typecheck && npm run build && git diff
  --exit-code -- packages/erpl-adt-ui/dist apps/erpl-adt-desktop/ui/vendor`; cargo test (+ `--ignored` with the
  fixture) via wrapper; `make ui-dod`, `make ui-dod-browser`; `webui_smoke.py`; `test_no_flutter.py`. Stdio MCP check:
  `initialize` → `tools/list` `_meta` → `resources/read ui://erpl-adt/entity` byte-identical to
  `dist/mcp-apps/entity.html`. After screenshots (§11) + before/after contact sheets. `git rm` this plan. PR text in
  `/tmp/claude-1000/s/099929856765/scratchpad/ui-pr-body.md` (no AI attribution). No push.

## 11. Screenshots (1440×900, `/tmp/claude-1000/s/099929856765/scratchpad/ui-shots/{before,after}/`)
Before (Flutter, already captured) and after: discover-empty, discover-search-0D_FC_PRICE, discover-bw-hcpr,
entity-iobj-0D_FC_PRICE, entity-iobj-0D_FC_N_STK, entity-iobj-0CALDAY, entity-hcpr-ZSDC01, entity-adso-ZT133E1,
entity-trfn-ZTRFN_COMPLEX, relationships-0CALDAY, relationships-ZSDR01-downstream, sync-status, export-ZFIXTURES,
curate-0D_FC_PRICE-dirty. After only: entity-dark-ZSDC01, app-search-hcpr, app-entity-0D_FC_PRICE, app-entity-ZSDC01,
app-lineage-0CURRENCY, app-sync, desktop-window-discover (real Tauri window), desktop-tray-menu.

---

## 12. File ownership

| path | owner |
|---|---|
| `scripts/ci/ui_dod/` core, `queries/{stats,sync_runs,run_labels}.sql`, `fake_bw_sap.py`, Makefile `ui-dod`/`ui-dod-fixtures` | T0 (merged) |
| `packages/erpl-adt-ui/` scaffold, `src/{index.ts,theme,components/shared,shell/router.ts}`, stubs, `test/e2e`, `scripts/gen_ui_tokens.py`, `test_dod_t1_tokens.py`, `export_fixtures.py`/`test_dod_harness.py` (`FIXTURES_DIR` only), `devserve.py`, `browser.py`, Makefile `ui-dod-browser`, `mcp-apps/` (delete) | K0 |
| `packages/erpl-adt-ui/src/{models,transport}/**`, `test/support/replay.ts`, `test/fixtures/legacy/**` | K1 |
| `include/erpl_adt/mcp/ui_resources.hpp`, `src/mcp/ui_resources.cpp`, `src/mcp/mcp_server.cpp`, MCP-apps CMakeRC block, `dist/mcp-apps/*` stubs | C1 |
| `src/mcp/catalog_tool_handlers.cpp` | C2 (`kDataFlow`), then C3 (rest) |
| `src/mcp/tool_metadata.cpp`, `ui_resources.cpp` mapping line, `queries/c3_*.sql` | C3 |
| `flutter/**`, Makefile `webui`→`ui`, CMake webui block, `.github/workflows/*`, `webui_smoke.py`, `mcp_http_server.{cpp,hpp}` comments, `command_executor.cpp` help text, `test_mcp_http_server.cpp`, README, CLAUDE.md, AGENTS.md, concept doc §8.6, CHANGELOG, `.gitignore`, `test_no_flutter.py` | R0 |
| `apps/erpl-adt-desktop/**` (not `ui/vendor`) | D0, then D1 |
| `src/components/<area>/**` | V1 shell · V2 discover · V3 entity page · V4 bw · V5 entity rail · V6 sync · V7 relationships · V8 export · V9 curate |
| `src/web-entry.ts` / `src/desktop-entry.ts` | V1 / D1 |
| `src/mcp-apps/<name>-app.ts` | M1–M4 |
| `packages/erpl-adt-ui/dist/**`, `apps/erpl-adt-desktop/ui/vendor/**` | coordinator asset-rebuild commits (K0/C1 stubs) |
| `src/adt/**`, `src/storage/**`, `include/erpl_adt/{adt,storage}/**`, `test/adt/**`, `test/testdata/**` | nobody (BW agents) |

## 13. Rev. 2 decisions carried over

- **DEPENDS ON (item 2):** C3's `catalog_edges` stays; the client side is K1's `edgesFrom` (the Dart client part is dropped).
- **schema_version (item 5, adapted):** K1's `CatalogStats` carries `schemaVersion`/`cacheSyncedAt`/`cacheLastRun` for the V1 footer.
- **Rail names (item 6):** resolved server-side by C3 on every edge payload.
- **Curated (item 7):** counts use the server's `biz_definition IS NOT NULL`; the pill uses `isCurated`
  (`biz_curated_by/at`); see R12.
- **Builds (item 9):** all C++ and cargo runs through `erpl-build.sh`, `-j 6`.
- Moot with Flutter gone: `flutter analyze` gate (→ strict `tsc`), DiscoveryScreen crash (→ router test covers `/`),
  Dart BW tests (→ V4 ports their behaviour). Kept from item 8: `inkSubtleOnSidebar`, palette-only tokens,
  case-insensitive confidentiality.

## 14. Risks and open decisions

- **R1 (decision) BW lineage:** C2 adds `hcpr_input` to `catalog_lineage` data flow for every client. If rejected,
  DOWNSTREAM shows an empty state and the DoD expects the empty set.
- **R2 (decided) assets committed:** `dist/` and `ui/vendor/` in git; the `ui` CI job fails on drift; the
  generated-assets rule prevents merge conflicts between parallel tasks.
- **R3 (decided) Lit,** as Escurel; ~20 KiB per MCP app, cap 250 KiB.
- **R4 fixture gaps:** no unresolved edges, curated entities, formulas, ABAP/DDIC/CDS. Curation tested on a DB copy;
  unresolved/DRIVERS via `synthetic_*` L2 payloads while SQL asserts the empty set on the fixture.
- **R5 (decision) CI:** new `ui` job (ubuntu, Node 22: `npm ci`, test, typecheck, build, `git diff --exit-code`
  assets); `make ui-dod` on the linux C++ job after `webui_smoke.py` (needs the `duckdb` CLI); `desktop` job (ubuntu,
  apt `libwebkit2gtk-4.1-dev libayatana-appindicator3-dev librsvg2-dev`; `cargo build --locked`, test, clippy) if
  cheap; no desktop packaging in release.yaml yet. The four C++ platform jobs need neither Flutter nor Node.
- **R6 Tauri webview in L3:** playwright cannot drive WebKitGTK; L3 runs the desktop bundle in chromium with a mock
  invoke; `tauri-driver` is best effort in D1; screenshots 21–22 are the real-window check.
- **R7 moving fixture:** BW reader branches may change data; SQL-driven DoD absorbs it; regenerate fixtures in wave 5.
- **R8 DuckDB CLI** used because the Python module crashes here; version skew was checked by T0.
- **R9 machine load:** C++ and cargo one at a time via `erpl-build.sh` (`-j 6`); the first Tauri build compiles
  ~400 crates — run once in D0 and share `CARGO_TARGET_DIR`.
- **R10 Claude Desktop rendering:** gated by the scripted host; a manual Claude Desktop check is reported in S1, not gated.
- **R11 export command:** `--infoarea` exists in the CLI; V8 confirms it with `catalog build --format` on `fake_bw_sap`.
- **R12 two meanings of curated:** stats count `biz_definition`, the pill `biz_curated_by/at`; recorded only (store change).
- **R13 gap during removal:** between R0 and the V merges, `catalog webui` serves the K0 stub shell — fine on the
  integration branch; the PR is reviewed as a whole.
- **R14 new product surface:** the desktop app (proposed id `io.erpl.adt.desktop`, generic icon). Signed/notarised
  bundles are out of scope for this PR; only `cargo build` is gated.
