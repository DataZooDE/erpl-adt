# Catalog UI rework (Escurel Solo style) + MCP apps: task plan

Status: plan for implementers. Not committed. Base: `feat/bw-rich-metadata` at `8a3dc6c`.
Approved high-level plan: `~/.claude/plans/c272bf29-…-drafts/plan-for-review.md` (tokens, sidebar shell,
three-column Discover, one-page entity + rail, other screens, MCP apps, verification).

Everything lands in **one PR** from the integration branch `feat/ui-escurel`. Tasks run in their own git worktrees,
red/green, and are merged into `feat/ui-escurel` in the order given per wave.

---

## 0. How to read this plan

Each task has: **ID**, **wave**, **branch / worktree**, **owns** (the only files the task may create, edit or delete),
**use case** (a real one, on fixture data), **red first** (the failing tests to write before any implementation),
**SQL DoD** (queries against the fixture catalog whose results must equal what the UI or MCP app shows), **done when**.

A task that needs to change a file it does not own stops and reports back to the coordinator. It does not edit it.

### 0.1 Worktrees and branches

```bash
# once, by the coordinator
cd /home/jr/Projects/datazoo/erpl-adt-bwmeta
git worktree add -b feat/ui-escurel ../erpl-adt-ui feat/bw-rich-metadata          # integration worktree
# per task
git -C ../erpl-adt-ui worktree add -b ui/<id>-<slug> ../erpl-adt-ui-<id> feat/ui-escurel
```

Merge a task: in its worktree `git rebase feat/ui-escurel`, run its tests again, then in `../erpl-adt-ui`
`git merge --ff-only ui/<id>-<slug>`. Linear history, one PR.

Do not create worktrees or touch files in `erpl-adt-bw-ia`, `erpl-adt-bw-hrt`, `erpl-adt-bw-qd` (other agents change
`src/adt/**`, `include/erpl_adt/adt/**`, `src/storage/**`, `test/adt/**`, `test/testdata/bw/schema/**`,
`scripts/gen_bw_known_names.py`). No UI task owns any of those files. Never touch `/home/jr/Projects/datazoo/erpl-adt`.

### 0.2 Constraints block (copy verbatim into every implementer prompt)

```
- C++17, -Werror, errors via Result<T,E> (core/result.hpp); no exceptions across module boundaries.
- Builds: EVERY C++ configure/build/test run (cmake, ninja, ctest, make release, the test binary) goes through
    /tmp/claude-1000/s/099929856765/scratchpad/erpl-build.sh "<task-id>: <what>" <command...>
  e.g. /tmp/claude-1000/s/099929856765/scratchpad/erpl-build.sh "C1: build tests" cmake --build build --target erpl_adt_tests -j 6
  The script takes a session-wide flock and sets VCPKG_MAX_CONCURRENCY=6 CMAKE_BUILD_PARALLEL_LEVEL=6. Never pass
  more than -j 6, never build C++ outside the script. The machine is overloaded and A4H must stay responsive.
- The unit test binary (erpl_adt_tests) refuses SAP connects. Never weaken or bypass that guard.
- No SAP system is needed or allowed for any UI task: all data comes from the fixture catalog (fake_bw_sap.py).
- Flutter: cd flutter/erpl_catalog_kit && flutter test (must be green) and
  flutter analyze --no-fatal-infos (exit 0: no errors, no warnings). Info-level lints are allowed, including the
  Flutter 3.50 deprecation infos for package:flutter/material.dart that the base already has; do not add other
  infos in code you write. Do not mass-migrate imports (F10 does that if cheap).
  Revert churn in flutter/erpl_catalog_kit/analysis_options.yaml and example/pubspec.lock before committing
  (git checkout -- <file>), unless your task explicitly owns a dependency change.
- Red/green: commit (or at least run and show) the failing test before the implementation.
- Commits: local only, conventional style (feat(ui): …, test(ui): …, fix(mcp): …). NO Co-Authored-By, NO
  "Generated with" or any AI attribution line. No push, no PR.
- Fixture/demo object names only (0D_FC_PRICE, ZSDC01, ZT133E1, ZTRFN_COMPLEX, A4H, ZFIXTURES …). No customer names.
- Only edit files your task owns. Need another file changed? Stop and report.
- Do not touch /home/jr/Projects/datazoo/erpl-adt or the erpl-adt-bw-* worktrees.
```

### 0.3 Decisions after wave 0 (T1, F0 merged at d23d43b; T0, C1, C2 running)

These override anything below that says otherwise.

1. **`flutter analyze` gate.** `flutter analyze --no-fatal-infos` must exit 0: no errors, no warnings. Info level is
   allowed. The base already has ~40 info-level deprecations from `package:flutter/material.dart` (Flutter 3.50),
   and the count may grow with new files that import it. New code adds no other kinds of info. F10 migrates the
   imports if that is cheap. Otherwise it stays as it is.
2. **DEPENDS ON needs an outgoing-edges source.** `catalog_get` returns no edges, `catalog_where_used` is incoming
   only, and `catalog_lineage` follows data flow only, so `unit_of`/`exception_ref` never reached the UI. New task
   **C3** (wave 1, below) adds the tool `catalog_edges` and the Flutter client method. F5, F7, M2 and M3 depend on C3.
3. **`/` crashes in debug/test.** `DiscoveryScreen.initState` calls `GoRouterState.of(context)`. **F2** fixes it:
   read the router state in `didChangeDependencies`, or take `selectedId`/query from the route builder. F2's first
   red test is `pumpApp(tester, '/')` building without an exception. Until F2 merges, **T0** must not use `/`:
   `dod_harness.dart`'s self-test pumps `/admin/sync` and `/entity/<id>`. `pumpApp(tester, '/')` exists but its
   one test is `skip: 'until F2 fixes DiscoveryScreen.initState'`. F2 removes the skip.
4. **`bw_tab_iobj_test.dart` (4 Tabs, Chip field badges).** It stays with **F4**. F4 merges **before** F3 and
   replaces the tab-count and Chip-badge assertions with section-label and plain-text assertions that hold with
   or without tabs (F0's tolerant `openTab`). F3 does not edit BW tests. If F3 still breaks one after F4 merged,
   F3 reports it and F4 (or a fix task) adapts it.
5. **`CatalogStats` drops `schema_version` and the cache meta.** **C3** owns `lib/client/catalog_models.dart`,
   `catalog_client.dart` and `mcp_http_catalog_client.dart`. It adds `CatalogStats.schemaVersion`,
   `cacheSyncedAt` and `cacheLastRun` (from `AttachCacheMeta`, which every catalog tool already emits) for the
   F1 footer.
6. **Rail names.** Resolve them on the server. C3 adds `from_technical_name`, `from_object_type`,
   `from_display_name` and the same three `to_*` fields to every edge it emits: `catalog_edges`,
   `catalog_where_used` and the `catalog_lineage` chain. Each is null when that side is unresolved. The fields are
   additive, so existing JSON keys stay. F5, F7, M2 and M3 do not call `getEntity` per row.
7. **Curated** has two meanings in the code base. `catalog_stats.curated_entity_count` counts
   `biz_definition IS NOT NULL`. The pill uses `CatalogEntity.isCurated` (`biz_curated_by` or `biz_curated_at`
   set). The SQL in this plan now uses those exact predicates. Unifying the two is out of scope (R12).
8. **T1 notes for all F tasks.**
   - `CatalogTokens` now holds only the palette.
   - `domainColor` returns ink-muted, so no per-domain colours.
   - Text on the sidebar background uses `inkSubtleOnSidebar` (#606F85), never `inkSubtle`.
   - Confidentiality values are canonically `Public | Internal | Confidential` (the tool schema and the dropdown).
     `confidentialityColor` matches only those values exactly, but `catalog_annotate` does not validate, so
     lowercase values exist.
   - **F3** owns `confidentialityColor` in `lib/theme/catalog_theme.dart` (that one function only). It makes the
     match case-insensitive and renders the stored text unchanged, with a red test for "internal".
   - **F9** maps a stored lowercase value to the canonical dropdown item when it prefills the form, with a red test.
9. **Builds** go through `/tmp/claude-1000/s/099929856765/scratchpad/erpl-build.sh` (session flock, -j 6); see
   §0.2.

#### Wave-1 launch list

- **Start now** (at most 5 at once): **C3, F4, F2, F1, F3**.
- **Then, as slots free:** **F6, F9, F8**.
- **After T0 merges:** **M0**. T0 owns `mcp-apps/package.json` (stub) and `test/e2e/driver.mjs`, which M0 extends.
- **After C3 merges:** **F5, F7**. They need `catalog_edges` and the edge name fields.
- **Wave 2 is unchanged:** M2 and M3 also need C3, which is merged by then.

The F tasks that start before T0 merges (F1, F2, F3, F4, F6, F8, F9) do their red/green with widget tests and
local fake clients first. After T0 merges they rebase and add their `cases/<id>.py`, `queries/<id>_*.sql`,
`test_dod_<id>.py` and `test/dod/<id>_*_dod_test.dart`. A task is not done, and does not merge, until its SQL DoD
is green. C3's L1 DoD also waits for T0; its Catch2 and Dart client tests do not.

---

## 1. Fixture catalog and the SQL DoD harness (built by T0)

### 1.1 Fixture catalog

Built from `test/testdata/bw` by the fake BW server (`scripts/ci/fake_bw_sap.py`, InfoArea `ZFIXTURES`) and
`erpl-adt catalog sync`, exactly like `scripts/ci/webui_smoke.py::seed_catalog`. T0 makes it a library function
`scripts/ci/ui_dod/fixture_catalog.py::build(binary, out_dir) -> Path` that runs **three** syncs:

| run | fake server serves | expected `sync_runs` row (today's fixture) |
|---|---|---|
| 1 | the 6 listed objects + all `live_iobj_*.xml` | `added=50`, rest 0 |
| 2 | the same, unchanged | `unchanged=8` |
| 3 | 2 objects mutated in memory (description text of `0D_FC_PRICE` and `ZSDC01` changed) | `changed=2, unchanged=6` |

Run 3 needs `fake_bw_sap.serve(overrides: dict[str, bytes] | None = None)` (route path fragment -> body). T0 owns
that small change; the default behaviour stays byte-identical so `webui_smoke.py` keeps passing.

Each sync: `erpl-adt --host 127.0.0.1 --port <fake> --user DOD --password dod --client 001 catalog sync <db>
--sid A4H --infoarea ZFIXTURES`, env `DATAZOO_DISABLE_TELEMETRY=1`, cwd = db directory.

Today's fixture content (from a sync on 2026-12-24; the SQL is the authority, these numbers are only for orientation
and may move when the BW reader branches merge):

- `entities`: 50 rows, all `domain='BW'`: IOBJ 45, ADSO 3 (ZT133E1, ZSDR01, ZSDR02), HCPR 1 (ZSDC01 "Sales: orders
  and billing"), TRFN 1 (ZTRFN_COMPLEX). `package_or_infoarea='ZFIXTURES'` for 6, NULL for 44.
- `0D_FC_PRICE`: KYF, CURR, aggregation SUM, exception aggregation AV0 by 0CALDAY, unit 0CURRENCY.
- `0D_FC_N_STK`: KYF, INT4, LAS, inflow 0D_FC_K_IN, outflow 0D_FC_K_OUT.
- `edges` (all `resolution='resolved'`): uses_iobj 32, attribute 8, noncumulative_flow 2, hcpr_input 2
  (ZSDR01→ZSDC01, ZSDR02→ZSDC01), exception_ref 1 (0D_FC_PRICE→0CALDAY), unit_of 1 (0D_FC_PRICE→0CURRENCY),
  trfn_lookup 1 (ZTRFN_COMPLEX→0MATERIAL).
- `0CALDAY` is used by 0D_FC_PRICE (exception_ref), ZSDC01 and ZT133E1 (uses_iobj).
  `0CURRENCY` is used by 0D_FC_PRICE (unit_of) and ZSDC01 (uses_iobj).
- `bw_hcpr_mappings` for ZSDC01: union node U1, input ZSDR01 22 rows, ZSDR02 21 rows.
- `bw_unknown_parts` for ZTRFN_COMPLEX: `newerFlag`, `source.segment.element@newAttr` (→ "Incomplete").
- `fields`: ZSDC01 36, 0CALMONTH 6, ZT133E1 3. No field has a formula (DRIVERS is empty on this fixture).
- No curated entity. No unresolved edge (see risk R4).

T0 also builds a second, **pinned** copy for checked-in Flutter fixtures: the same DB with every timestamp rewritten
by `scripts/ci/ui_dod/pin_clock.sql` (`extracted_at = TIMESTAMP '2026-12-24 09:00:00'`, `sync_runs` started/finished
at 09:00/09:05/09:10 in run order, `schema_version.applied_at` 09:00). Payloads and expected values both come from the
pinned DB, so they stay consistent and regenerate without diff noise.

### 1.2 Running SQL

The Python `duckdb` module in this environment crashes on import (nanobind error); use the CLI:
`duckdb -readonly -json <db> -c "<sql>"`. `sqlq.py::query(db, sql, **params) -> list[dict]` wraps it, substitutes
named parameters safely (quoted literals, no string concatenation of untrusted input — values are fixture names
only), and skips any non-JSON line the CLI prints first (`AI_AGENT` "agent mode" banner). T0 verifies the CLI reads the
file version the linked DuckDB writes; if not, it falls back to a tiny `erpl-adt`-independent DuckDB binary pinned in
`scripts/ci/ui_dod/requirements.txt` (decision recorded in the T0 commit message).

### 1.3 Three DoD layers

Every task's DoD names which layers it uses. All three compare against SQL, never against hard-coded numbers.

| layer | what is compared | runs where | needs |
|---|---|---|---|
| **L1 payload** | SQL result == the MCP tool / resource payload the UI or app renders (`catalog_*` tools, `resources/read`) | pytest `scripts/ci/ui_dod/test_dod_*.py` | binary (`ERPL_ADT_BINARY`, default `build/erpl-adt`) |
| **L2 widget** | SQL result (exported as `*.expected.json`) == text the Flutter widget / MCP app view renders from recorded payloads (`*.payload.json`) | `flutter test test/dod/`, `npm test` in `mcp-apps/` | nothing (checked-in fixtures) |
| **L3 browser** | SQL result == text in the running app (Flutter web with semantics on; MCP app in a test host iframe), plus screenshots | pytest `-m browser` | binary + `flutter build web` + `mcp-apps` node deps + chromium |

### 1.4 Harness layout (T0 creates; later tasks only add their own `cases/` and `test_dod_` files)

```
scripts/ci/ui_dod/
  conftest.py              fixtures: erpl_binary, fixture_db (session, built once into tmp), pinned_db,
                           sql (sqlq bound to fixture_db), mcp (starts `catalog webui <copy> --port <free>`;
                           .tool(name, args) -> structuredContent, .rpc(method, params)), browser (marker)
  fixture_catalog.py       build(binary, out_dir) — the three syncs above
  pin_clock.sql
  sqlq.py
  queries/<name>.sql       one named DoD query per file, parameters as $name; reused by L1, L2 export, L3
  cases/<task>.py          CASES = [Case(name, calls=[(tool, args)…], queries=[(query_name, params)…])]
  export_fixtures.py       for every Case: record calls against pinned_db -> flutter test/dod/fixtures/<case>.payload.json
                           and mcp-apps/test/fixtures/<case>.payload.json; run queries -> <case>.expected.json
  devserve.py              serves flutter/erpl_catalog_kit/example/build/web statically and proxies /mcp and
                           /healthz to a running `catalog webui` — lets Flutter tasks run L3 without a C++ rebuild
  browser.py               drives mcp-apps/test/e2e/driver.mjs (playwright-core, system /usr/bin/chromium):
                           text(url, selector?) -> list[str]; screenshot(url, path, viewport=1440x900)
  test_dod_harness.py      self-test: fixture builds, three sync_runs rows, sql() works, mcp.tool works,
                           export is deterministic (two exports byte-identical)
  test_dod_<task>.py       one per task
flutter/erpl_catalog_kit/test/dod/
  dod_harness.dart         ReplayCatalogClient (McpHttpCatalogClient(dio: …) already takes a Dio; a replay
                           HttpClientAdapter answers JSON-RPC from *.payload.json, so the real parsing code runs), expected(case), pumpApp(location,
                           {now}), visibleTexts(tester)
  fixtures/*.json          generated, checked in
```

Make targets (T0 adds all of them, so no later task edits the Makefile):
`make ui-dod` (pytest `scripts/ci/ui_dod -m "not browser"`), `make ui-dod-browser`, `make ui-dod-fixtures`
(export), `make mcp-apps` (`cd mcp-apps && npm ci && npm run build`; a no-op echo until M0 lands).

Flutter web text in L3: `example/lib/main.dart` calls `SemanticsBinding.instance.ensureSemantics()` when the URL has
`?semantics=1`; `browser.py` reads `flt-semantics` nodes (aria-label and text). T0 proves this on the current UI
(e.g. the Sync screen shows "8" for the run-2 unchanged count) before anyone relies on it.

### 1.5 Worked DoD example (what a task's `test_dod_*.py` looks like)

```python
# scripts/ci/ui_dod/test_dod_f5_rail.py
def test_used_by_0calday(sql, mcp):
    want = sql("used_by", name="0CALDAY")            # queries/used_by.sql
    got  = mcp.tool("catalog_where_used", {"id": sql.id_of("0CALDAY")})["edges"]
    assert sorted((e["from_technical_name"], e["kind"]) for e in got) == \
           sorted((r["technical_name"], r["kind"]) for r in want)
```
```dart
// flutter/erpl_catalog_kit/test/dod/entity_rail_dod_test.dart
testWidgets('USED BY of 0CALDAY equals SQL', (t) async {
  await pumpApp(t, '/entity/${expected('rail_0calday')['id']}');
  final rows = expected('rail_0calday')['used_by'] as List;        // from queries/used_by.sql
  for (final r in rows) { expect(find.text(r['technical_name']), findsWidgets); }
  expect(railSection(t, 'USED BY').rowCount, rows.length);
});
```

(The exact edge JSON keys are whatever `EdgeToJson` emits; T0 writes `test_dod_harness.py` against the real keys.)

---

## 2. Use cases (they drive the tasks; all on the fixture)

- **UC1 BW developer, key figure.** Searches `0D_FC_PRICE`, opens it: header "Price per Unit of Measure (Analytic
  Engine - Demo)", subtitle `BW · IOBJ · 0D_FC_PRICE · extracted today`. BW section: Key figure, CURR, aggregation SUM,
  exception aggregation AV0 by 0CALDAY, unit 0CURRENCY. Clicks 0CALDAY in the rail (DEPENDS ON / exception ref), sees
  its USED BY: 0D_FC_PRICE, ZSDC01, ZT133E1, follows ZSDC01 to the CompositeProvider.
- **UC2 BW developer, currency.** Opens `0CURRENCY`: USED BY shows ZSDC01 (uses) and 0D_FC_PRICE (unit of).
- **UC3 Analyst, CompositeProvider.** Sidebar DOMAINS → BW (50) → type HCPR (1) → ZSDC01. Middle: union node U1 with
  inputs ZSDR01 (22 mappings) and ZSDR02 (21 mappings), mapping table target ← source. Fields table: 36 rows.
  Rail UPSTREAM/USED BY shows ZSDR01, ZSDR02.
- **UC4 Data engineer, non-cumulative.** Opens `0D_FC_N_STK`: LAS, inflow 0D_FC_K_IN, outflow 0D_FC_K_OUT.
- **UC5 Reviewer, incomplete object.** Opens `ZTRFN_COMPLEX`: header pill "Incomplete"; BW section one muted line
  "2 parts not read"; expand shows `newerFlag`, `source.segment.element@newAttr`.
- **UC6 Admin, sync health.** Sync status: stat strip (entities 50, fields, edges, unresolved 0, curated 0); runs read
  "2 changed · 6 unchanged", "8 unchanged", "50 added" newest first.
- **UC7 Steward, curation.** Curates 0D_FC_PRICE: definition "Price per base unit, averaged per calendar day (AV0)",
  owner "Sales Controlling", LOB "Sales", confidentiality "Internal" (the canonical values are `Public | Internal | Confidential`, as the
  `catalog_annotate` schema and the curate dropdown write them). Save → pill "Curated", business context shows it.
- **UC8 Integrator, feed export.** Export → scope InfoArea ZFIXTURES → format OpenMetadata → copies
  `erpl-adt catalog build --sid A4H --infoarea ZFIXTURES --format openmetadata` (today the screen always writes
  `--package`, wrong for BW scopes).
- **UC9 Claude Desktop.** `erpl-adt mcp --catalog-db fixture.duckdb` registered in Claude Desktop. "Show me
  0D_FC_PRICE" → model calls `catalog_get` → host reads `_meta.ui.resourceUri = ui://erpl-adt/entity`, fetches it via
  `resources/read`, renders the entity app (header, BW section, USED BY loaded via `tools/call catalog_where_used`).
  Likewise `catalog_search` → search app, `catalog_lineage`/`catalog_where_used` → lineage app, `catalog_sync_status`
  → sync app.
- **UC10 Lineage.** From ZSDR01, DOWNSTREAM shows ZSDC01 (needs C2, see R1).

---

## 3. Waves overview

| wave | tasks (parallel inside a wave) | merge order |
|---|---|---|
| 0 foundation | T0 harness · T1 tokens+primitives · F0 Flutter contracts · C1 MCP ui:// resources · C2 BW data-flow kinds | T0, T1, F0, C1, C2 |
| 1 screens + app toolchain | C3 edges/client · F1 shell · F2 Discover · F3 entity page · F4 BW section · F5 rail (after C3) · F6 sync · F7 relationships (after C3) · F8 export · F9 curate · M0 mcp-apps toolchain (after T0) | C3, F4, F3, F2, F1, F6, F8, F9, F5, F7, M0 (see §0.3 launch list) |
| 2 MCP apps + integration | M1 search · M2 entity · M3 lineage · M4 sync · F10 integration/polish | M0 already in; M1, M2, M3, M4, F10 |
| 3 review | R1 agent-crew review (backends codex, claude) | — |
| 4 fixes | X1…Xn from R1, grouped by file ownership | per finding |
| 5 close | S1 after screenshots + full verification + PR text (not pushed) | — |

Concurrency cap: run at most 5 implementers at once in wave 1 (Flutter tasks are light; only C1/C2/S1/F10 build C++,
and every C++ build goes through `erpl-build.sh`). After each wave the coordinator rebuilds the integration binary once
(`erpl-build.sh "integration: release" make release` after `make webui`) and exports `ERPL_ADT_BINARY=/home/jr/Projects/datazoo/erpl-adt-ui/build/erpl-adt`
for the next wave. Flutter-only and M tasks never build C++; they use that binary for L1/L3 and `devserve.py` for the
Flutter web build.

---

## 4. Wave 0 — foundation

### T0 — SQL DoD harness, fixture catalog, before screenshots
- **Branch/worktree:** `ui/t0-dod-harness`, `../erpl-adt-ui-t0`
- **Owns:** `scripts/ci/ui_dod/**` (all files in 1.4 except later tasks' `cases/*` and `test_dod_*`),
  `scripts/ci/fake_bw_sap.py` (add `overrides`), `flutter/erpl_catalog_kit/test/dod/dod_harness.dart`,
  `flutter/erpl_catalog_kit/test/dod/fixtures/` (generator output), `flutter/erpl_catalog_kit/test/dod/harness_dod_test.dart`,
  `flutter/erpl_catalog_kit/example/lib/main.dart` (only: `?semantics=1`), `Makefile` (targets in 1.4),
  `mcp-apps/test/e2e/driver.mjs` + `mcp-apps/package.json` stub holding only `playwright-core` devDependency (M0 extends it).
- **Use case:** every other task's DoD; UC6 numbers prove the three-sync fixture.
- **Red first:**
  - `test_dod_harness.py::test_three_sync_runs` — fails (no harness).
  - `test_dod_harness.py::test_tool_matches_sql_entity_count` — `catalog_stats.entity_count == SELECT count(*) FROM entities`.
  - `test_dod_harness.py::test_export_is_deterministic`.
  - `harness_dod_test.dart` — replay client returns the recorded `catalog_stats`; the current Sync screen shows the
    entity count from `stats.expected.json`.
  - `test_dod_harness.py::test_browser_reads_flutter_text` (`-m browser`) — the current Sync screen at `?semantics=1`
    contains the SQL `unchanged` of run 2.
- **SQL DoD:**
  ```sql
  -- queries/sync_runs.sql
  SELECT id, status, added, changed, removed, unchanged FROM sync_runs ORDER BY started_at DESC, id DESC;
  -- expect 3 rows; newest has changed=2
  -- queries/stats.sql
  SELECT (SELECT count(*) FROM entities) AS entity_count, (SELECT count(*) FROM fields) AS field_count,
         (SELECT count(*) FROM edges) AS edge_count,
         (SELECT count(*) FROM edges WHERE resolution != 'resolved') AS unresolved_edge_count,
         (SELECT count(*) FROM entities WHERE biz_definition IS NOT NULL) AS curated_entity_count;
  -- same predicates as DuckDbCatalogStore::Stats() (duckdb_catalog_store.cpp ~l.1283-1289)
  ```
- **Also:** capture **before** screenshots of the baseline UI (current `feat/bw-rich-metadata`, `flutter build web`
  in the T0 worktree before any UI change, served by `devserve.py`) into
  `/tmp/claude-1000/s/099929856765/scratchpad/ui-shots/before/` (not committed), 1440×900, one PNG per entry of the
  screen list in §9.
- **Done when:** `make ui-dod` green (harness tests only), `flutter test` green, browser self-test green locally,
  `python3 scripts/ci/webui_smoke.py --binary build/erpl-adt` still passes, before screenshots exist.

### T1 — Design tokens, type scale, primitives
- **Branch/worktree:** `ui/t1-tokens`, `../erpl-adt-ui-t1`
- **Owns:** `design/tokens.json` (new, single source), `scripts/gen_ui_tokens.py` (new; emits the two files below),
  `flutter/erpl_catalog_kit/lib/theme/escurel_tokens.g.dart` (generated), `mcp-apps/src/styles/tokens.css` (generated),
  `flutter/erpl_catalog_kit/lib/theme/catalog_theme.dart`, `lib/theme/catalog_tokens.dart`,
  `lib/widgets/ui/` (new: `status_pill.dart`, `section_label.dart`, `divided_table.dart`, `page_header.dart`,
  `meta_text.dart`, `kv_table.dart`, `relative_time.dart`), `test/theme_tokens_test.dart`, `test/ui_primitives_test.dart`,
  `test/contrast_test.dart`.
- **Tokens** (from Escurel `apps/escurel-desktop/ui/styles.css` :root): canvas #FFFFFF, sidebar #F0F4F8, inset #F7FAFC,
  line rgba(9,29,46,.08), line-strong .14, ink #091D2E, ink-muted #4A6073, ink-subtle #64748B, primary #0B5D56
  (hover #084742, soft #E6F2F0, border #B8DDD9, nav rgba(11,93,86,.11)), success #047857/dot #10B981/soft/border,
  warning #B45309/dot #F59E0B/ink #92400E/soft/border, danger #B91C1C/soft/border, neutral-soft #EDF2F7, shadow-xs
  only, radii 5/7/10/12, sans + mono stacks. Type at 13px base: page title 16/600, entity title 18/700, section label
  11/600 caps +0.06em, field label 13/400 ink-muted, meta 11 ink-subtle, mono 12. Spacing: page padding 24–32,
  24 between sections. Remove mint secondary, extra teals, blue dark seed, per-domain colours. Dark mode derived from
  the same accent (generator computes it; F10 checks contrast).
- **Primitives:** `StatusPill(kind: success|warning|danger|neutral|primary, label)` (soft fill, 1px border, dot, like
  Escurel `.topbar-activity`), `SectionLabel`, `DividedTable` (1px dividers, dense, expandable rows), `KvTable`
  (muted keys, primary values), `PageHeader(title, subtitle, pill?, actions?)`, `MetaText`, `formatRelative(DateTime,
  DateTime now)` ("today", "yesterday", "3 days ago", date after 7 days).
- **Red first:** `theme_tokens_test.dart` (ColorScheme.primary == #0B5D56, surface white, no secondary mint),
  `ui_primitives_test.dart` (pill renders dot + label, DividedTable row count and dividers, formatRelative table),
  `contrast_test.dart` (ink-subtle on canvas and on sidebar ≥ 4.5:1 WCAG AA; fails today if any muted token is too
  light — #64748B on #F0F4F8 is ~4.3:1, so the generator darkens subtle-on-sidebar or the sidebar uses ink-muted for
  counts: decide in this task and record), a Python test `scripts/ci/ui_dod/test_dod_t1_tokens.py` asserting the Dart
  and CSS outputs are what `gen_ui_tokens.py` produces from `tokens.json` (no hand edits).
- **SQL DoD:** none (pure presentation). DoD = generator round-trip + contrast test.
- **Done when:** existing screens still build and their tests pass with the new theme (adapt only owned files; if an
  existing test asserts an old colour, report it to the owning wave-1 task instead of editing it).

### F0 — Flutter contracts and stubs
- **Branch/worktree:** `ui/f0-contracts`, `../erpl-adt-ui-f0`
- **Owns:** `lib/erpl_catalog_kit.dart` (exports for every new file of waves 1–2, final list below),
  stub files: `lib/shell/catalog_sidebar.dart`, `lib/inspector/entity_page.dart`, `lib/inspector/entity_rail.dart`,
  `lib/inspector/bw/bw_section.dart`, `lib/screens/discover_layout.dart`; new state files (empty providers with final
  names): `lib/state/clock.dart` (`nowProvider`), `lib/state/shell_providers.dart`, `lib/state/discover_providers.dart`,
  `lib/state/rail_providers.dart`; `test/bw_view_harness.dart` (make `openTab` tolerant: tap the tab if a `Tab` with
  that label exists, else `ensureVisible` the section label — so BW tests survive F3 removing tabs),
  `test/contracts_test.dart`.
- **Contracts (signatures fixed here, filled by wave 1):**
  - `EntityPage({required String entityId})` — middle column (F3); composes `BwSection(entity)` (F4).
  - `EntityRail({required String entityId})` — right column (F5).
  - `BwSection({required CatalogEntity entity})` — stub delegates to today's `BwTab` body (F4 replaces).
  - `DiscoverScreen({String? selectedId})` and `DiscoverLayout({left, middle, right})` (F2).
  - `CatalogSidebar()` (F1). `PageHeader` comes from T1.
  - `nowProvider = Provider<DateTime Function()>((_) => DateTime.now)`; DoD tests override it.
- **Red first:** `contracts_test.dart` pumps each stub with the replay client and finds a `Key('entity-page')`,
  `Key('entity-rail')`, `Key('bw-section')`, `Key('catalog-sidebar')`, `Key('discover-layout')`.
- **SQL DoD:** none.
- **Done when:** all existing tests green; stubs exported; no behaviour change visible.

### C1 — MCP ui:// resources, capabilities, tool `_meta`
- **Branch/worktree:** `ui/c1-mcp-resources`, `../erpl-adt-ui-c1` (C++ build via `erpl-build.sh`)
- **Owns:** `include/erpl_adt/mcp/ui_resources.hpp` (new), `src/mcp/ui_resources.cpp` (new), `src/mcp/mcp_server.cpp`,
  `include/erpl_adt/mcp/mcp_server.hpp`, `CMakeLists.txt` (only: an always-on `cmrc_add_resource_library(mcp_app_resources
  ALIAS mcp_apps::rc NAMESPACE mcp_apps WHENCE mcp-apps/dist mcp-apps/dist/*.html)` linked into `erpl_adt_lib`, same
  /MT handling as `webui_resources`), `mcp-apps/dist/{search,entity,lineage,sync}.html` (stub: valid single-file
  HTML, tokens inline, "erpl-adt <name> view" text, no external URL), `test/mcp/test_mcp_ui_resources.cpp` (new),
  `test/CMakeLists.txt` only if sources are listed explicitly (check; prefer the existing glob), `scripts/ci/ui_dod/cases/c1.py`,
  `scripts/ci/ui_dod/test_dod_c1_resources.py`, `scripts/ci/mcp_client_acceptance.py` only if it asserts the exact
  capability object (check first).
- **Behaviour (mirror Escurel `crates/escurel-server/src/mcp/ui_resources.rs`):**
  - URIs `ui://erpl-adt/search`, `ui://erpl-adt/entity`, `ui://erpl-adt/lineage`, `ui://erpl-adt/sync`;
    MIME `text/html;profile=mcp-app`.
  - `initialize` capabilities gain `"resources": {"subscribe": false, "listChanged": false}` and
    `"extensions": {"io.modelcontextprotocol/ui": {"mimeTypes": ["text/html;profile=mcp-app"]}}`.
  - `resources/list` → the four, each `{uri, name, description, mimeType}`; listed only when the server has at least
    one tool the resource links to (a plain `erpl-adt mcp` without `--catalog-db` lists none).
  - `resources/read {uri}` → `{contents:[{uri, mimeType, text: <html>, _meta:{ui:{csp:{connectDomains:[],
    resourceDomains:[]}, prefersBorder:true}}}]}`; missing/empty uri → -32602; unknown → -32002 with `data.uri`.
  - `resources/templates/list` → `{resourceTemplates: []}`.
  - `tools/list`: tools with a linked app get `"_meta": {"ui": {"resourceUri": …}}`. Mapping (in ui_resources.cpp):
    `catalog_search`, `catalog_object_types`, `catalog_object_subtypes` → search; `catalog_get` → entity;
    `catalog_where_used`, `catalog_lineage`, `catalog_driver_tree` → lineage; `catalog_sync_status`, `catalog_stats` → sync.
  - Works on stdio (`erpl-adt mcp --catalog-db`) and HTTP (`catalog webui` `/mcp`), since both use `McpServer`.
    Check `mcp_http_server.cpp`/`http_security.cpp` for a method allowlist; extend only if one exists (then it is owned too).
- **Red first (Catch2):** `[mcp][ui]` cases: initialize advertises resources + extension; list returns 4 with MIME;
  read returns HTML containing `<html` and no `http://`/`https://` substring; unknown uri → -32002; tools/list
  `catalog_get._meta.ui.resourceUri == "ui://erpl-adt/entity"`; registry without catalog tools → empty list.
- **SQL DoD (L1):** `test_dod_c1_resources.py`: for every tool in the mapping, `tools/list` `_meta` URI is listed by
  `resources/list`; `resources/read` of each returns non-empty HTML. Plus one data check that the server under test is
  the fixture: `catalog_get(id_of('0D_FC_PRICE')).bw.infoobject.exception_aggregation ==
  SELECT exception_aggregation FROM bw_infoobjects JOIN entities … WHERE technical_name='0D_FC_PRICE'` ('AV0').
- **Done when:** `ctest -R ui` green, full `ctest` green, `webui_smoke.py` green, `make ui-dod` green.

### C2 — BW data flow in `catalog_lineage` (decision-gated, see R1)
- **Branch/worktree:** `ui/c2-bw-dataflow`, `../erpl-adt-ui-c2`
- **Owns:** `src/mcp/catalog_tool_handlers.cpp` (only the `kDataFlow` set and its description string),
  `test/mcp/test_catalog_tool_handlers.cpp` (new cases only, appended), `scripts/ci/ui_dod/cases/c2.py`,
  `scripts/ci/ui_dod/test_dod_c2_lineage.py`.
- **Use case:** UC10 — DOWNSTREAM of ZSDR01 shows ZSDC01. Today `kDataFlow = {lineage, field_mapping, uses, xref,
  elem-provider}` drops `hcpr_input`, so the BW rail and lineage app are empty on BW data.
- **Change:** add `hcpr_input` (and, after reading `src/adt/catalog_bw.cpp` read-only, whichever DTP/TRFN data-flow
  kinds are emitted as edge `kind`s rather than as `detail`). Do not add `uses_iobj`, `attribute`, `unit_of`,
  `exception_ref`, `compounding`, `trfn_lookup` (structure, not data flow).
- **Red first:** Catch2 `catalog_lineage follows hcpr_input` with an in-memory store (two ADSOs → HCPR).
- **SQL DoD (L1):**
  ```sql
  -- queries/downstream.sql   ($id, $kinds = the kDataFlow list, $max_depth = 5)
  WITH RECURSIVE flow(from_id, to_id, depth) AS (
    SELECT from_id, to_id, 1 FROM edges WHERE from_id = $id AND list_contains($kinds, kind)
    UNION
    SELECT e.from_id, e.to_id, f.depth + 1 FROM edges e JOIN flow f ON e.from_id = f.to_id
     WHERE list_contains($kinds, e.kind) AND f.depth < $max_depth)
  SELECT DISTINCT t.technical_name, min(depth) AS depth FROM flow JOIN entities t ON t.id = flow.to_id GROUP BY 1 ORDER BY 2, 1;
  -- ZSDR01 -> [ZSDC01 @ 1]
  ```
  equals `catalog_lineage(id_of('ZSDR01')).chain` (technical names, depths).
- **Done when:** decision R1 approved by the coordinator/user; tests green. If R1 is rejected, drop C2 and F5/M3 show
  "No downstream data flow recorded" for BW, with SQL DoD expecting the empty set.

### C3 — Outgoing edges and endpoint names (`catalog_edges`), Flutter client contract (wave 1)
- **Branch/worktree:** `ui/c3-edges`, `../erpl-adt-ui-c3` (C++ build via `erpl-build.sh`). Starts now, rebases onto
  C2 and C1 before merging, and merges after them.
- **Owns:**
  - `src/mcp/catalog_tool_handlers.cpp`: the new tool, the name enrichment in `EdgeToJson`'s callers. Not
    `kDataFlow`, which belongs to C2.
  - `src/mcp/tool_metadata.cpp`: one row, `{"catalog_edges", "Read catalog edges", Reads()}`.
  - `src/mcp/tool_output_schemas.cpp`: only if the catalog tools declare output schemas there.
  - `src/mcp/ui_resources.cpp`: one mapping line, `catalog_edges` → `ui://erpl-adt/lineage`, after C1 merged.
  - `test/mcp/test_catalog_tool_handlers.cpp`: new cases, appended.
  - `flutter/erpl_catalog_kit/lib/client/{catalog_models,catalog_client,mcp_http_catalog_client}.dart`.
  - `flutter/erpl_catalog_kit/test/client_contract_test.dart`.
  - `scripts/ci/ui_dod/{cases/c3.py,queries/c3_*.sql,test_dod_c3_edges.py}`, added after T0 merges.
  - Uses only the existing `ICatalogStore::GetEdgesFrom`/`GetEdgesTo` and entity lookups. No storage change (those
    files belong to the BW agents).
- **Tool:** `catalog_edges {id, direction: "out"|"in" (default "out"), kinds?: [string], max_results (50), cursor}` →
  `{edges:[…EdgeToJson + names], has_more, next_cursor}` + cache meta. Read-only, no SAP call.
  - Name enrichment (decision 6): `from_/to_technical_name`, `from_/to_object_type`, `from_/to_display_name`. These
    are null when that side is not in `entities`. Resolve each distinct id once per call.
  - The enrichment also applies to `catalog_where_used` and to `catalog_lineage` chain entries.
- **Flutter client:**
  - `CatalogEdgeRef` gains the six name fields, all nullable.
  - `CatalogStats` gains `schemaVersion`, `cacheSyncedAt` and `cacheLastRun` (decision 5).
  - `CatalogClient.edgesFrom(String id, {int maxResults = 50, List<String>? kinds})` is added as a concrete method
    on the abstract class that throws `UnimplementedError`, so existing fakes keep compiling. The MCP client
    implements it.
- **Use cases:** UC1 (0D_FC_PRICE DEPENDS ON 0CALDAY "exception ref", 0CURRENCY "unit of"), UC2/UC3 names in USED BY
  without extra calls.
- **Red first:**
  - Catch2 `[catalog][edges]`: direction out/in; the kinds filter; paging; names filled for resolved ends and null
    for a dangling `to_id`.
  - `catalog_where_used` carries the names.
  - `tools/list` contains `catalog_edges` with read-only annotations.
  - `client_contract_test.dart`: parses names and `schema_version`, and `edgesFrom` sends the right JSON-RPC.
- **SQL DoD (L1):** `f5_depends_on.sql` (0D_FC_PRICE → `0CALDAY exception_ref`, `0CURRENCY unit_of`) equals
  `catalog_edges {direction:"out"}` (`to_technical_name`, `kind`). `f5_used_by.sql` (0CALDAY) equals
  `catalog_where_used` (`from_technical_name`, `kind`), both deduplicated by (name, kind). `SELECT max(version) FROM
  schema_version` equals `catalog_stats.schema_version`.
- **Done when:** all Catch2 tests pass via `erpl-build.sh`, `flutter test` is green, and the L1 DoD is green after T0.

---

## 5. Wave 1 — screens and the MCP app toolchain

All F tasks: Flutter only, tests in `flutter/erpl_catalog_kit/test/`, DoD via the replay client (L2) and, where
listed, L1/L3 with `ERPL_ADT_BINARY` from the integration build. Each owns its own `scripts/ci/ui_dod/cases/<id>.py`,
`scripts/ci/ui_dod/queries/<id>_*.sql` (prefix the file names with the task ID to avoid collisions),
`scripts/ci/ui_dod/test_dod_<id>.py`, `flutter/erpl_catalog_kit/test/dod/<id>_*_dod_test.dart`, and runs
`make ui-dod-fixtures` to add its own `fixtures/<case>.*.json` (only its own cases; the export is per case so files
do not collide).

### F1 — Escurel sidebar shell, page header, everything inside the shell
- **Branch/worktree:** `ui/f1-shell`, `../erpl-adt-ui-f1`
- **Owns:** `lib/shell/app_shell.dart`, `lib/shell/catalog_sidebar.dart`, `lib/state/shell_providers.dart`,
  `test/shell_test.dart`, `test/deep_link_routing_test.dart`, `test/erpl_catalog_kit_test.dart`.
- **Behaviour:** no AppBar, no NavigationRail. 220px sidebar (#F0F4F8, 1px right divider): app name; NAVIGATE —
  Discover (count = entities), Sync status (status dot: warning if the latest run is `partial`/`interrupted`), Export;
  DOMAINS — ABAP, DDIC, CDS, BW with counts (0 shown muted), click sets the Discover domain filter and goes to `/`;
  footer one meta line `A4H · schema v4 · synced 09:10` (from `CatalogStats.schemaVersion`/`cacheLastRun`, added by C3; until C3 merges, F1 renders the footer without the schema part and adds it on rebase). Routes: `/` and `/entity/:id` → `DiscoverScreen(selectedId)`;
  `/entity/:id/relate`, `/curate/:id`, `/admin/sync`, `/admin/feed` all inside the `ShellRoute`, so the sidebar never
  disappears. Selected nav item: primary-nav fill.
- **Use case:** UC3 first step (DOMAINS → BW (50)).
- **Red first:** `shell_test.dart` (no `AppBar`, no `NavigationRail`; sidebar shows NAVIGATE/DOMAINS labels; BW count
  from replay payload); `deep_link_routing_test.dart` updated: `/curate/<id>` and `/entity/<id>/relate` render
  `CatalogSidebar`; `f1_sidebar_dod_test.dart` against expected JSON.
- **SQL DoD (L2 + L3):**
  ```sql
  -- queries/f1_domain_counts.sql
  SELECT d.domain, coalesce(n, 0) AS n
  FROM (VALUES ('ABAP'),('DDIC'),('CDS'),('BW')) d(domain)
  LEFT JOIN (SELECT domain, count(*) n FROM entities GROUP BY domain) c USING (domain);   -- BW 50, others 0
  -- queries/f1_nav_counts.sql
  SELECT count(*) AS discover FROM entities;                                              -- 50
  -- queries/f1_footer.sql
  SELECT (SELECT max(version) FROM schema_version) AS schema_version,
         (SELECT strftime(finished_at, '%H:%M') FROM sync_runs ORDER BY started_at DESC, id DESC LIMIT 1) AS synced;
  ```
- **Done when:** every route shows the sidebar; counts equal SQL in L2 and in L3 (`/?semantics=1`).

### F2 — Discover: three-column explorer
- **Branch/worktree:** `ui/f2-discover`, `../erpl-adt-ui-f2`
- **Owns:** `lib/screens/discovery_screen.dart`, `lib/screens/discover_layout.dart`, `lib/state/discover_providers.dart`,
  `lib/widgets/catalog_widgets.dart` (shrink to what is still used; remove chips/cards/chevrons/curated icons/
  "Smart match"), `lib/state/catalog_providers.dart` (only the Discover filter/search providers it already holds),
  `test/discover_test.dart`.
- **Behaviour:** left column (280px, inset bg): "Search catalog…" box; domain → type tree with counts
  (`catalog_object_types`, BW subtypes via `catalog_object_subtypes` where present); flat result rows (mono technical
  name, muted display name, one line each, selected row primary-nav fill), paging by scroll. Middle: `EntityPage` of
  the selected id (empty state "Select an object" when none). Right: `EntityRail`. Selecting a row does
  `context.go('/entity/<id>')`. Below 1100px width the rail collapses under the page.
- **Use cases:** UC1 (search 0D_FC_PRICE → first row), UC3 (BW → HCPR → ZSDC01).
- **Red first:** `pumpApp(tester, '/')` builds without exception (decision 3; remove T0's skip); `discover_test.dart` (three columns present; no `FilterChip`, no `Card` in results; tree shows
  BW/IOBJ 45; tapping a row navigates); `f2_discover_dod_test.dart`.
- **SQL DoD (L1 + L2 + L3):**
  ```sql
  -- queries/f2_type_tree.sql
  SELECT domain, object_type, count(*) AS n FROM entities GROUP BY ALL ORDER BY domain, object_type;
  -- BW ADSO 3, HCPR 1, IOBJ 45, TRFN 1   (L1: == catalog_object_types)
  -- queries/f2_rows_by_type.sql  ($domain, $type)
  SELECT technical_name, display_name FROM entities WHERE domain = $domain AND object_type = $type ORDER BY technical_name;
  -- BW/HCPR -> ZSDC01 | Sales: orders and billing
  -- queries/f2_search_top.sql   ($name)
  SELECT id, technical_name FROM entities WHERE technical_name = $name;
  -- the first result row for query '0D_FC_PRICE' has this id (L1: catalog_search hits[0].id)
  ```
- **Done when:** L2 rows equal SQL for BW/HCPR and BW/ADSO; L3 at `/?semantics=1` shows `ZSDC01` after clicking BW → HCPR.

### F3 — Entity page (middle column): header, business context, fields, menu
- **Branch/worktree:** `ui/f3-entity-page`, `../erpl-adt-ui-f3`
- **Owns:** `confidentialityColor` in `lib/theme/catalog_theme.dart` (decision 8), `lib/inspector/entity_page.dart`, `lib/inspector/entity_detail_view.dart` (delete once `EntityPage`
  replaces it; keep the export name only if a host app uses it — check `example/`), `lib/md/curated_text.dart`,
  `test/entity_page_test.dart`.
- **Behaviour:** one scrolling page, no tabs. Header: entity title (display name, 18/700) + mono subtitle
  `BW · HCPR · ZSDC01 · extracted today`, one pill: Incomplete (warning) > Curated (success) > none. Actions: Curate
  (single primary button), `…` menu with Export (→ `/admin/feed` with scope) and Relationships. Removed: System-extracted
  badge, sparkle icons, Fresh dot (only a warning pill "Stale" when `extracted_at` is older than 7 days), "N fields —
  see tab", Entity ID / Domain / Type rows. Sections in order: Business context (one untinted section; "Not curated
  yet" muted line + Curate link when empty), BW (`BwSection`, F4), Fields (`DividedTable`: name mono, role, type
  `CURR(17,2)`, description; chips become muted text; row expands to check table, fixed values, annotations).
- **Use cases:** UC1 header, UC3 fields table, UC5 pill, UC7 curated state.
- **Red first:** `entity_page_test.dart` (no `TabBar`; exactly one pill; subtitle format; fields row count;
  "Curated" pill when `CatalogEntity.isCurated`, i.e. `biz_curated_by` or `biz_curated_at` set); `f3_entity_dod_test.dart`.
- **SQL DoD (L2 + L3):**
  ```sql
  -- queries/f3_header.sql  ($name)
  SELECT display_name, domain, object_type, technical_name, extracted_at,
         EXISTS (SELECT 1 FROM bw_unknown_parts u WHERE u.entity_id = e.id) AS incomplete,
         (biz_curated_by IS NOT NULL OR biz_curated_at IS NOT NULL) AS curated   -- = CatalogEntity.isCurated (pill)
  FROM entities e WHERE technical_name = $name;
  -- 0D_FC_PRICE: 'Price per Unit of Measure (Analytic Engine - Demo)', BW, IOBJ, incomplete=false, curated=false
  -- ZTRFN_COMPLEX: incomplete=true  -> pill 'Incomplete'
  -- queries/f3_fields.sql  ($name)
  SELECT f.name, f.role, f.data_type, f.length, f.decimals, f.description
  FROM fields f JOIN entities e ON e.id = f.entity_id WHERE e.technical_name = $name ORDER BY f.name;   -- ZSDC01: 36 rows
  ```
  Test: subtitle == `domain · object_type · technical_name · formatRelative(extracted_at, pinned now)`; field table
  row names == SQL names in order.
- **Done when:** UC1/UC3/UC5 L2 tests green; L3 ZSDC01 page lists 36 field rows (scroll and count).

### F4 — BW section (no cards)
- **Branch/worktree:** `ui/f4-bw-section`, `../erpl-adt-ui-f4`
- **Owns:** `lib/inspector/bw/**` (incl. `bw_section.dart`; delete `bw_card.dart`/`bw_tab.dart` when unused),
  `test/bw_tab_iobj_test.dart`, `test/bw_tab_providers_test.dart`, `test/bw_view_harness.dart`,
  `test/catalog_bw_models_test.dart`, `test/fixtures/*.json` (existing ones), `lib/client/catalog_bw_models.dart`
  (only if a getter is missing; no JSON contract change).
- **Behaviour:** caps section labels (`INFOOBJECT`, `ATTRIBUTES`, `UNION U1`, `MAPPINGS`, `RULES`, `SETTINGS`),
  full-width `KvTable`/`DividedTable`, no `Card`. Keys muted, values primary, InfoObject references rendered as links
  to `/entity/<id>` when the target is in the catalog. IOBJ KYF: type, data type, aggregation, exception aggregation
  "AV0 by 0CALDAY", unit "0CURRENCY", non-cumulative inflow/outflow. CHA: master data / texts / hierarchies,
  attributes table. ADSO: model type + settings flags as text ("Activate data · Write change log"). HCPR: per node the
  inputs (provider, type) and a mappings table target ← source (≤200 rows drawn, filter for the rest — keep the §8.6
  rule). TRFN: rules table (type, source → target, formula/constant/lookup), routines. Incomplete: one muted line
  "N parts not read" on the section, expand lists the paths.
- **Use cases:** UC1, UC3, UC4, UC5.
- **Red first:** update existing BW tests to section labels (no `Card` found inside `BwSection`); new
  `f4_bw_dod_test.dart` cases per object.
- **SQL DoD (L1 + L2 + L3):**
  ```sql
  -- queries/f4_iobj.sql ($name)
  SELECT i.iobj_type, i.data_type, i.aggregation, i.exception_aggregation, i.exception_ref_iobj, i.unit_iobj,
         i.inflow_iobj, i.outflow_iobj, i.fixed_unit, i.fixed_currency
  FROM bw_infoobjects i JOIN entities e ON e.id = i.entity_id WHERE e.technical_name = $name;
  -- 0D_FC_PRICE: KYF, CURR, SUM, AV0, 0CALDAY, 0CURRENCY ; 0D_FC_N_STK: LAS, 0D_FC_K_IN, 0D_FC_K_OUT
  -- queries/f4_hcpr_inputs.sql ($name)
  SELECT node, input, provider, provider_type FROM bw_hcpr_inputs h JOIN entities e ON e.id = h.entity_id
  WHERE e.technical_name = $name ORDER BY node, ordinal;                     -- U1 ZSDR01 ADSO, U1 ZSDR02 ADSO
  -- queries/f4_hcpr_mapping_counts.sql ($name)
  SELECT node, input, count(*) AS n FROM bw_hcpr_mappings m JOIN entities e ON e.id = m.entity_id
  WHERE e.technical_name = $name GROUP BY ALL ORDER BY ALL;                  -- U1 ZSDR01 22, U1 ZSDR02 21
  -- queries/f4_adso.sql ($name)
  SELECT model_type, activate_data, write_changelog, unique_records, direct_update, is_ncum, snapshot
  FROM bw_adso_settings s JOIN entities e ON e.id = s.entity_id WHERE e.technical_name = $name;      -- ZT133E1
  -- queries/f4_trfn_rules.sql ($name)
  SELECT rule_type, count(*) n FROM bw_trfn_rules r JOIN entities e ON e.id = r.entity_id
  WHERE e.technical_name = $name GROUP BY ALL ORDER BY ALL;
  -- queries/f4_unknown.sql ($name)
  SELECT path FROM bw_unknown_parts u JOIN entities e ON e.id = u.entity_id WHERE e.technical_name = $name ORDER BY ordinal;
  ```
  L1: each equals the matching key in `catalog_get(...).bw`. L2: rendered value next to each key label == SQL value.
- **Done when:** all BW tests green with no `Card`; UC1/3/4/5 L2 green; L3 shows "AV0" and "0CALDAY" on 0D_FC_PRICE.

### F5 — Entity rail: PROVENANCE, DEPENDS ON, USED BY, DOWNSTREAM, DRIVERS
- **Branch/worktree:** `ui/f5-rail`, `../erpl-adt-ui-f5`
- **Owns:** `lib/inspector/entity_rail.dart`, `lib/state/rail_providers.dart`, `test/entity_rail_test.dart`.
- **Depends on C3:** DEPENDS ON = `edgesFrom`; all row names come from the edge name fields (no per-row `getEntity`).
- **Behaviour:** 300px right column, caps labels, rows like Escurel BACKLINKS (mono name, muted kind text e.g.
  "unit of", "exception ref", "uses", "input"), click navigates. PROVENANCE: system, InfoArea/package, changed by/at,
  extracted at, last sync run. DEPENDS ON: outgoing edges. USED BY: `catalog_where_used` (first 20 + "Show all N" →
  Relationships). DOWNSTREAM: `catalog_lineage` depth ≤ 3. DRIVERS: `catalog_driver_tree` (hidden when empty).
  Replaces the summary cards and the Relationships tab.
- **Use cases:** UC1 (0CALDAY USED BY), UC2, UC3, UC10.
- **Red first:** `entity_rail_test.dart` (labels present; DRIVERS hidden on empty; row tap navigates);
  `f5_rail_dod_test.dart`.
- **SQL DoD (L1 + L2 + L3):**
  ```sql
  -- queries/f5_used_by.sql ($name)
  SELECT DISTINCT f.technical_name, x.kind FROM edges x
  JOIN entities f ON f.id = x.from_id JOIN entities t ON t.id = x.to_id
  WHERE t.technical_name = $name ORDER BY 1, 2;
  -- 0CALDAY:   0D_FC_PRICE exception_ref | ZSDC01 uses_iobj | ZT133E1 uses_iobj
  -- 0CURRENCY: 0D_FC_PRICE unit_of | ZSDC01 uses_iobj
  -- queries/f5_depends_on.sql ($name)
  SELECT DISTINCT t.technical_name, x.kind FROM edges x
  JOIN entities f ON f.id = x.from_id LEFT JOIN entities t ON t.id = x.to_id
  WHERE f.technical_name = $name ORDER BY 1, 2;          -- 0D_FC_PRICE: 0CALDAY exception_ref | 0CURRENCY unit_of
  -- queries/f5_provenance.sql ($name)
  SELECT system_sid, package_or_infoarea, changed_by, changed_at, extracted_at FROM entities WHERE technical_name = $name;
  -- queries/f5_drivers.sql ($name)
  SELECT f.name, f.formula FROM fields f JOIN entities e ON e.id = f.entity_id
  WHERE e.technical_name = $name AND coalesce(f.formula, '') <> '' ORDER BY f.name;     -- empty on this fixture
  -- DOWNSTREAM: queries/downstream.sql from C2
  ```
  (Duplicate edges: ZSDC01 has two `uses_iobj` edges into 0CALDAY's neighbourhood; the rail shows one row per
  (entity, kind), hence DISTINCT.)
- **Done when:** UC1/UC2 L2 and L3 green; the rail's USED BY row count == SQL row count.

### F6 — Sync status
- **Branch/worktree:** `ui/f6-sync`, `../erpl-adt-ui-f6`
- **Owns:** `lib/screens/sync_status_screen.dart`, `test/sync_status_test.dart`.
- **Behaviour:** `PageHeader('Sync status', subtitle 'Last run 09:10 · infoarea:ZFIXTURES', pill ok|partial|interrupted)`;
  one stat strip (Entities · Fields · Edges · Unresolved · Curated, numbers 16/600, labels meta); runs as divided
  rows: time, mode, scope, change label, status pill only when not ok; warnings expandable. No cards, no green icons,
  zero counts omitted from the label.
- **Change label rule:** non-zero parts in the order changed, added, removed, unchanged, joined by " · ";
  "No changes" when all are 0.
- **Use case:** UC6.
- **Red first:** `sync_status_test.dart` (no `Card`, no `Icons.check_circle`; label rule table test);
  `f6_sync_dod_test.dart`.
- **SQL DoD (L1 + L2 + L3):** the SQL builds the exact label string the UI must show.
  ```sql
  -- queries/f6_run_labels.sql
  SELECT id, status, scope,
         coalesce(nullif(concat_ws(' · ',
           CASE WHEN changed   > 0 THEN changed   || ' changed'   END,
           CASE WHEN added     > 0 THEN added     || ' added'     END,
           CASE WHEN removed   > 0 THEN removed   || ' removed'   END,
           CASE WHEN unchanged > 0 THEN unchanged || ' unchanged' END), ''), 'No changes') AS label
  FROM sync_runs ORDER BY started_at DESC, id DESC;
  -- '2 changed · 6 unchanged' | '8 unchanged' | '50 added'
  -- strip: queries/stats.sql (T0)
  ```
- **Done when:** labels and strip equal SQL in L2 and L3.

### F7 — Relationships
- **Branch/worktree:** `ui/f7-relationships`, `../erpl-adt-ui-f7`
- **Depends on C3** (edge name fields; a Depends-on toolbar tab via `edgesFrom`).
- **Owns:** `lib/screens/relationship_screen.dart`, `lib/widgets/relationship_lens_view.dart`,
  `lib/widgets/dashed_border.dart` (delete if unused after this task), `test/relationship_screen_test.dart`.
- **Behaviour:** inside the shell; `PageHeader('Relationships', subtitle 'BW · IOBJ · 0CALDAY')`; toolbar tabs
  Used by · Downstream · Drivers (Escurel toolbar style, not Material TabBar look); divided rows; unresolved edges as
  muted italic text (no dashed boxes, no banners); paging via `next_cursor`.
- **Use case:** UC1 ("Show all" from the rail), UC10.
- **Red first:** `relationship_screen_test.dart` (no `DashedBorder`; unresolved row italic + ink-subtle, using a
  synthetic payload because the fixture has none, see R4); `f7_relationships_dod_test.dart`.
- **SQL DoD (L1 + L2):** `f5_used_by.sql` for 0CALDAY and `downstream.sql` for ZSDR01 equal the lists shown;
  `SELECT count(*) FROM edges WHERE to_id = $id` == total shown after paging.
- **Done when:** lists equal SQL; the screen renders inside the shell (sidebar visible).

### F8 — Feed export
- **Branch/worktree:** `ui/f8-export`, `../erpl-adt-ui-f8`
- **Owns:** `lib/screens/feed_export_screen.dart`, `test/feed_export_test.dart`.
- **Behaviour:** `PageHeader('Export')`; scope picker filled from the catalog (`catalog_search` facets or a distinct
  scope list; InfoArea for BW, package for ABAP/DDIC/CDS) with free text fallback; three format tiles (JSON feed,
  OpenMetadata, Mermaid); mono command bar with Copy. No step circles, no "not tracked yet". Command uses `--infoarea`
  for BW scopes and `--package` otherwise.
- **Use case:** UC8.
- **Red first:** `feed_export_test.dart` (no step circles; BW scope → `--infoarea ZFIXTURES`; Copy puts the command on
  the clipboard); `f8_export_dod_test.dart`.
- **SQL DoD (L1 + L2):**
  ```sql
  -- queries/f8_scopes.sql
  SELECT domain, package_or_infoarea AS scope, count(*) AS n FROM entities
  WHERE package_or_infoarea IS NOT NULL GROUP BY ALL ORDER BY ALL;        -- BW ZFIXTURES 6
  ```
  L1 extra: run the copied command (plus `--host/--port` of the fake server, `--output <tmp>`) against
  `fake_bw_sap`; the exported feed contains every `SELECT technical_name FROM entities WHERE package_or_infoarea =
  'ZFIXTURES'` (6 names). If `catalog build` has no `--infoarea`, stop and report (the command must be real).
- **Done when:** scope list == SQL; the command runs and covers the scope.

### F9 — Curate
- **Branch/worktree:** `ui/f9-curate`, `../erpl-adt-ui-f9`
- **Owns:** `lib/screens/curate_screen.dart`, `test/curate_screen_test.dart`.
- **Behaviour:** inside the shell; `PageHeader('Curate 0D_FC_PRICE', subtitle mono)`; labels above inputs
  (definition multiline, owner, LOB, confidentiality select); "Unsaved changes" warning pill once dirty; Cancel +
  Save bottom-right; after save → back to the entity, which shows the Curated pill.
- **Use case:** UC7.
- **Red first:** `curate_screen_test.dart` (a stored lowercase `internal` prefills the `Internal` item (decision 8); labels above fields; pill appears on edit; Save calls `annotate` with the
  four values); `f9_curate_dod_test.dart`.
- **SQL DoD (L1, on a throw-away copy of the fixture DB):**
  ```sql
  -- queries/f9_curated.sql ($name)
  SELECT biz_definition, biz_owner, biz_lob, biz_confidentiality,
         (biz_curated_by IS NOT NULL OR biz_curated_at IS NOT NULL) AS curated          -- pill
  FROM entities WHERE technical_name = $name;
  ```
  After `catalog_annotate` with the UC7 values, the row equals those values and `curated = true`; `catalog_stats.
  curated_entity_count` == `SELECT count(*) FROM entities WHERE biz_definition IS NOT NULL` (1; the server's
  definition of curated, see R12).
  L3 (optional, F10 runs it): fill the form at `/curate/<id>?semantics=1`, save, then the SQL above matches.
- **Done when:** L1 green; widget tests green.

### M0 — mcp-apps toolchain, host transport, render kit
- **Branch/worktree:** `ui/m0-mcp-apps-kit`, `../erpl-adt-ui-m0` (no C++ build)
- **Owns:** `mcp-apps/package.json` (extends T0's stub), `mcp-apps/package-lock.json`, `mcp-apps/tsconfig.json`,
  `mcp-apps/build.mjs`, `mcp-apps/vitest.config.ts`, `mcp-apps/src/lib/**`, `mcp-apps/test/lib/**`,
  `mcp-apps/test/e2e/host.html`, `mcp-apps/.gitignore` (`node_modules/`).
- **Decision taken here:** plain TypeScript + DOM, no Lit (four small read-only views; zero runtime dependency).
  devDependencies only: `esbuild`, `typescript`, `vitest`, `happy-dom`, `playwright-core`.
- **Contents:**
  - `build.mjs`: for each `src/apps/<name>.ts` that exists, esbuild IIFE bundle, inline into one HTML with
    `src/styles/tokens.css` (T1) + `src/styles/app.css`; escape `</script`; write `dist/<name>.html`; fail if the output
    contains `http://` or `https://` or `<link`/`<script src`. Deterministic output (no timestamps).
  - `src/lib/host.ts`: SEP-1865 postMessage JSON-RPC like Escurel `packages/escurel-ui/src/transport/mcp-app.ts`:
    `ui/initialize` (appInfo `erpl-adt-<name>`), `ui/notifications/initialized`, listens for
    `ui/notifications/tool-input` and `ui/notifications/tool-result` (reads `structuredContent`, falls back to parsing
    `content[0].text`), `callTool(name, args)` via `tools/call`, answers `ui/resource-teardown`, sends
    `ui/notifications/size-changed` from a ResizeObserver. Ignores messages whose `source` is not `window.parent`.
  - `src/lib/render.ts`: `h()` helper with text-only escaping, `pill`, `sectionLabel`, `kvTable`, `dividedTable`,
    `formatRelative`, `changeLabel` (same rule as F6), `bwSection(bw)` skeleton (M2 fills).
  - `src/styles/app.css`: Escurel layout classes using the T1 variables.
  - `test/e2e/host.html`: a minimal MCP Apps host for L3: loads `dist/<name>.html` (from disk or `resources/read`) in a
    sandboxed iframe, answers `ui/initialize`, forwards `tools/call` to `/mcp` of the running `catalog webui`, pushes a
    `tool-result` for a tool name + args given in the query string.
- **Red first:** `test/lib/host.test.ts` (initialize handshake, tool-result delivery, foreign-source message
  ignored, teardown answered), `test/lib/render.test.ts` (escaping: `<img onerror>` in a display name renders as text;
  `changeLabel` table identical to F6's SQL rule).
- **SQL DoD:** `changeLabel` is checked against `f6_run_labels.sql` output in `test/lib/render.test.ts` using
  `test/fixtures/sync.expected.json` (exported by T0's script).
- **Done when:** `npm test` green, `npm run build` produces no file yet (no apps) and refuses external URLs in a
  deliberately bad test input.

---

## 6. Wave 2 — the four MCP apps, integration

Each M task owns `mcp-apps/src/apps/<name>.ts`, `mcp-apps/test/<name>.test.ts`, `mcp-apps/dist/<name>.html`
(rebuilt, replaces C1's stub), `mcp-apps/test/fixtures/<case>.*` for its cases, `scripts/ci/ui_dod/cases/<id>.py`,
`scripts/ci/ui_dod/queries/<id>_*.sql`, `scripts/ci/ui_dod/test_dod_<id>.py`. No C++ build: L3 loads the dist file in
`host.html` against the integration binary; the `resources/read` round trip is verified once by S1 after the
integration rebuild.

Common red-first for every app: vitest renders the view from `<case>.payload.json` and compares visible text with
`<case>.expected.json` (L2); a size/offline test (`dist/<name>.html` < 150 KiB, no external URL); an L3 pytest
(`-m browser`) that opens `host.html?app=<name>&tool=<tool>&args=<json>` and compares iframe text with SQL.

### M1 — `ui://erpl-adt/search`
- **Branch:** `ui/m1-app-search`. Linked tools: `catalog_search`, `catalog_object_types`, `catalog_object_subtypes`.
- **View:** search box (calls `catalog_search`), type counts as a compact list, result rows (mono name, muted display
  name, type); clicking a row calls `catalog_get` and shows a one-screen summary with "Open in entity view" hint text.
- **Use case:** UC9 ("find BW CompositeProviders" → model calls `catalog_search {object_type:'HCPR'}`).
- **SQL DoD:** `f2_type_tree.sql` == counts shown; `f2_rows_by_type.sql (BW, HCPR)` == rows shown; `catalog_search
  {query:'0D_FC_PRICE'}` first row == `f2_search_top.sql`.

### M2 — `ui://erpl-adt/entity` (incl. BW)
- **Branch:** `ui/m2-app-entity`. Linked tool: `catalog_get`. Uses C3's `catalog_edges` for DEPENDS ON and the edge name fields.
- **View:** same information architecture as F3+F4+F5 in one column: header + pill, business context, BW section
  (IOBJ/ADSO/HCPR/TRFN as in F4, mapping table capped at 200 rows), fields table, USED BY and DEPENDS ON fetched with
  `tools/call catalog_where_used`; a USED BY row click calls `catalog_get` for that id and re-renders (follow-through
  inside the app).
- **Use cases:** UC9 (0D_FC_PRICE), UC1 follow to ZSDC01, UC5 Incomplete.
- **SQL DoD:** `f3_header.sql`, `f4_iobj.sql` (0D_FC_PRICE, 0D_FC_N_STK), `f4_hcpr_mapping_counts.sql` (ZSDC01),
  `f4_unknown.sql` (ZTRFN_COMPLEX), `f5_used_by.sql` (0CALDAY) each equal the text shown.

### M3 — `ui://erpl-adt/lineage`
- **Branch:** `ui/m3-app-lineage`. Linked tools: `catalog_where_used`, `catalog_lineage`, `catalog_driver_tree`, `catalog_edges` (C3).
- **View:** shows whichever tool result arrived: where-used as divided rows grouped by kind; lineage as an indented
  depth list (depth 1, 2, …; no graph library), `truncated_by` shown as a muted line; drivers as name = formula rows.
  Toolbar switches between the three for the same id via `tools/call`.
- **Use cases:** UC2 (0CURRENCY where-used), UC10 (ZSDR01 downstream).
- **SQL DoD:** `f5_used_by.sql` (0CURRENCY), `downstream.sql` (ZSDR01; empty set if R1 rejected), `f5_drivers.sql`.

### M4 — `ui://erpl-adt/sync`
- **Branch:** `ui/m4-app-sync`. Linked tools: `catalog_sync_status`, `catalog_stats`.
- **View:** F6 in small: stat strip (calls `catalog_stats` if the result was `catalog_sync_status` and vice versa),
  runs with change labels, status pill when not ok, warning count.
- **Use case:** UC6 from Claude Desktop ("did last night's sync change anything?").
- **SQL DoD:** `stats.sql`, `f6_run_labels.sql`.

### F10 — Integration, dark mode, contrast, dead code, browser DoD
- **Branch/worktree:** `ui/f10-integration`, `../erpl-adt-ui-f10` (one C++ build via `erpl-build.sh` at the end)
- **Owns:** `lib/theme/*` after T1 (dark-mode derivation only), `lib/widgets/*` deletions of now-unused widgets
  (`ProvenanceBadge`, `TypeIcon`, `EntityChip` if unused, `dashed_border.dart` if F7 left it),
  `test/dark_mode_test.dart`, `scripts/ci/ui_dod/test_dod_f10_browser.py`, `scripts/ci/webui_smoke.py` (add a
  `resources/list` + `resources/read ui://erpl-adt/entity` check and one SQL-vs-`catalog_get` check),
  `.github/workflows/build.yaml` only if R5 is decided "yes" (wire `make mcp-apps` check + `make ui-dod` on linux).
- **Behaviour:** one consistent pass across all screens: header/padding/spacing per tokens, dark theme from the same
  accent, focus rings, keyboard navigation in the Discover list (↑/↓/Enter), empty/loading/error states (muted
  one-liners, no spinners bigger than 16px).
- **Red first:** `dark_mode_test.dart` (primary derived from #0B5D56; muted text contrast ≥ 4.5:1 on dark canvas);
  `test_dod_f10_browser.py` runs every L3 case of F1–F9 in one browser session against the rebuilt binary.
- **Done when:** `flutter test`, `flutter analyze --no-fatal-infos`, `make ui-dod`, `make ui-dod-browser` green on the integration branch.

---

## 7. Wave 3 — agent-crew review (R1)

- Run the `agent-crew` skill in review mode on `git diff feat/bw-rich-metadata...feat/ui-escurel` in
  `../erpl-adt-ui`. **Backends: codex, claude only** (muse has a billing error; antigravity not requested).
  Personas: correctness, security (MCP resources, postMessage origin handling, HTML escaping in the apps, CSP),
  design/usability (against the Escurel screenshots `escurel/docs/assets/ui/desktop-*.png`), testing (are the SQL
  DoD tests real comparisons, not tautologies), maintainability.
- Give the crew: this plan, the approved high-level plan, the before screenshots, the constraints block.
- Output: a ranked findings list. The coordinator assigns each finding to the task whose files it touches.

## 8. Wave 4 — fix wave (X1…Xn)

- One worktree per owning file group (`ui/x<n>-<slug>`), red test first for every correctness finding, DoD queries
  re-run. Design findings get a widget test asserting the corrected structure. Merge in the wave-1/2 order.
- Rebase `feat/ui-escurel` on the latest `feat/bw-rich-metadata` before S1 (BW reader branches may have merged;
  regenerate DoD fixtures with `make ui-dod-fixtures` and review the diff: expected values move with the data, the
  tests must stay green without edits).

## 9. Wave 5 — S1 after screenshots and final verification

- Rebuild in `../erpl-adt-ui`: `make mcp-apps && make webui && erpl-build.sh "S1: release" make release`.
- Full gate: `erpl-build.sh "S1: ctest" ctest --test-dir build --output-on-failure -j 6`, `cd flutter/erpl_catalog_kit && flutter test &&
  flutter analyze --no-fatal-infos`, `cd mcp-apps && npm test && npm run build && git diff --exit-code dist/`, `make ui-dod`,
  `make ui-dod-browser`, `python3 scripts/ci/webui_smoke.py --binary build/erpl-adt`.
- MCP stdio check: `erpl-adt mcp --catalog-db <fixture>` with a scripted client: `initialize` → `tools/list` (`_meta`)
  → `resources/read ui://erpl-adt/entity` → HTML; then L3 loads that exact HTML via `host.html` (proves the embedded
  copy equals `dist/`).
- **After screenshots** into `/tmp/claude-1000/s/099929856765/scratchpad/ui-shots/after/`, same names, 1440×900:
  1. `discover-empty` (`/`), 2. `discover-search-0D_FC_PRICE`, 3. `discover-bw-hcpr` (BW → HCPR selected),
  4. `entity-iobj-0D_FC_PRICE`, 5. `entity-iobj-0D_FC_N_STK`, 6. `entity-iobj-0CALDAY` (rail USED BY),
  7. `entity-hcpr-ZSDC01`, 8. `entity-adso-ZT133E1`, 9. `entity-trfn-ZTRFN_COMPLEX` (Incomplete expanded),
  10. `relationships-0CALDAY`, 11. `relationships-ZSDR01-downstream`, 12. `sync-status`, 13. `export-ZFIXTURES`,
  14. `curate-0D_FC_PRICE-dirty`, 15. `entity-dark-ZSDC01`, and MCP apps (after only): 16. `app-search-hcpr`,
  17. `app-entity-0D_FC_PRICE`, 18. `app-entity-ZSDC01`, 19. `app-lineage-0CURRENCY`, 20. `app-sync`.
  Produce a side-by-side contact sheet (`before | after`) per screen for the user.
- Draft the PR title/body in `/tmp/claude-1000/s/099929856765/scratchpad/ui-pr-body.md` (no AI attribution per
  CLAUDE.md). Do not push or open the PR.

---

## 10. File ownership matrix (conflict check)

| file / dir | owner(s), in wave order |
|---|---|
| `scripts/ci/ui_dod/` core, `Makefile`, `fake_bw_sap.py`, `example/lib/main.dart`, `test/dod/dod_harness.dart` | T0 |
| `design/tokens.json`, `scripts/gen_ui_tokens.py`, `lib/theme/**`, `lib/widgets/ui/**`, `mcp-apps/src/styles/tokens.css` | T1 (F10 dark-mode only, later) |
| `lib/erpl_catalog_kit.dart`, stubs, `lib/state/{clock,shell,discover,rail}_providers.dart` skeletons | F0, then each file's wave-1 owner |
| `include/erpl_adt/mcp/ui_resources.hpp`, `src/mcp/ui_resources.cpp`, `src/mcp/mcp_server.cpp`, `CMakeLists.txt`, `mcp-apps/dist/*` stubs | C1 (dist: M1–M4 later, one file each) |
| `src/mcp/catalog_tool_handlers.cpp` | C2 (`kDataFlow` only), C3 (new tool, name enrichment); C3 merges after C2 |
| `src/mcp/tool_metadata.cpp`, `src/mcp/ui_resources.cpp` one line | C3 (after C1) |
| `lib/client/{catalog_models,catalog_client,mcp_http_catalog_client}.dart` | C3 |
| `confidentialityColor` in `lib/theme/catalog_theme.dart` | F3 |
| `lib/shell/**` | F1 |
| `lib/screens/discovery_screen.dart`, `discover_layout.dart`, `lib/widgets/catalog_widgets.dart`, `lib/state/catalog_providers.dart` | F2 (F10 deletions later) |
| `lib/inspector/entity_page.dart`, `entity_detail_view.dart`, `lib/md/**` | F3 |
| `lib/inspector/bw/**`, BW tests + harness | F4 |
| `lib/inspector/entity_rail.dart`, `rail_providers.dart` | F5 |
| `lib/screens/sync_status_screen.dart` | F6 |
| `lib/screens/relationship_screen.dart`, `lib/widgets/relationship_lens_view.dart`, `dashed_border.dart` | F7 |
| `lib/screens/feed_export_screen.dart` | F8 |
| `lib/screens/curate_screen.dart` | F9 |
| `mcp-apps/{package*.json,tsconfig,build.mjs,src/lib,src/styles/app.css,test/lib,test/e2e}` | T0 (driver + stub pkg), M0 |
| `mcp-apps/src/apps/<name>.ts`, `dist/<name>.html` | M1 search, M2 entity, M3 lineage, M4 sync |
| `scripts/ci/webui_smoke.py`, `.github/workflows/build.yaml` | F10 |
| `src/adt/**`, `src/storage/**`, `include/erpl_adt/adt/**`, `test/adt/**`, `test/testdata/**` | nobody (BW agents) |

The client files are owned by C3. Another task that needs a client change (e.g. a scopes list for F8) reports back;
the coordinator schedules it as a follow-up contract task.

---

## 11. Risks and open decisions

- **R1 (decision) BW lineage.** `catalog_lineage` follows only `lineage, field_mapping, uses, xref, elem-provider`.
  BW `hcpr_input` edges are ignored, so DOWNSTREAM (rail, Relationships, lineage app) is empty on BW data. C2 adds
  `hcpr_input` (and any BW DTP/TRFN flow kinds). This changes the `catalog_lineage` result for every client, CLI
  included if it shares the set. Needs a yes from the user; plan B is listed in C2.
- **R2 (decision) commit `mcp-apps/dist/*.html`.** Proposed: commit the built single-file HTML so C++-only
  contributors and the 4-platform release build need no Node; S1 and CI check `npm run build && git diff
  --exit-code dist/`. Alternative: build in CI before CMake like `make webui` (adds Node to all four release jobs).
- **R3 (decision) no Lit.** Plain TS chosen for size and zero runtime deps. Escurel uses Lit; reusing its components
  is not possible anyway (different data), so the cost is small.
- **R4 fixture gaps.** No unresolved edges, no curated entities, no field formulas (DRIVERS), no ABAP/DDIC/CDS
  entities. Curated is produced by F9's L1 test on a copy. Unresolved/DRIVERS are covered by synthetic payloads in
  L2 only (marked as such in the test name: `synthetic_`), and the SQL DoD asserts the empty set on the fixture. T0
  checks whether omitting a `live_iobj_*` route (e.g. 0CURRENCY) via `overrides` yields `resolution <> 'resolved'`;
  if so, it adds a fourth variant DB and F7's DoD uses it.
- **R5 (decision) CI wiring.** `make ui-dod` needs the `duckdb` CLI and the built binary; the browser layer needs
  chromium + node. Proposed: wire `make ui-dod` (no browser) into the linux job of `build.yaml` after
  `webui_smoke.py`; keep `ui-dod-browser` local/S1 only. F10 does it if approved.
- **R6 Flutter web text in L3.** Relies on the semantics tree (`?semantics=1`). T0 proves it first; if the semantics
  DOM is unreliable for tables, L3 falls back to asserting via `flutter drive` integration tests, and L2 remains the
  binding DoD for rendered text.
- **R7 moving fixture.** The BW reader branches (ia/hrt/qd) may change `bw_*` contents and counts. All DoD tests take
  expected values from SQL; only the worked-example numbers in this plan would move. Regenerate fixtures after rebase
  (wave 4).
- **R8 Python duckdb broken here.** The harness uses the `duckdb` CLI (`/usr/bin/duckdb` 2.0.1 read the current
  catalog file). Version skew with the DuckDB that erpl-adt links is a risk; T0 checks it.
- **R9 build load.** All C++ builds and test runs via `/tmp/claude-1000/s/099929856765/scratchpad/erpl-build.sh` (session flock, -j 6); Flutter/M tasks never build
  C++. A4H must stay responsive; no task talks to it.
- **R10 Claude Desktop rendering.** UC9 can only be verified with the scripted host (`host.html`) in CI; a manual
  check in Claude Desktop (stdio, `--catalog-db`) is part of S1's report but not a gate.
- **R12 Two meanings of curated.** `catalog_stats` counts `biz_definition IS NOT NULL`, while the pill uses
  `biz_curated_by/at`. Annotating only an owner gives a Curated pill that the stat strip does not count. This is
  left as it is and only recorded. Unifying it is a store change, owned by the BW agents' area.
- **R11 Export command.** Today the screen always writes `--package`. The CLI has `--infoarea` (command_executor.cpp
  ~l.3927 / help ~l.9197, 9350); F8 confirms it is accepted by `catalog build` with `--format` and works against
  `fake_bw_sap` before relying on it.
