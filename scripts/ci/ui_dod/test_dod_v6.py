"""V6, UC6: the Sync status view says what SQL says, over the wire and in a browser."""

import shutil
import subprocess

import browser
import devserve
import export_fixtures

KIT = export_fixtures.REPO / "packages" / "erpl-adt-ui"

STRIP = (("ENTITIES", "entity_count"), ("FIELDS", "field_count"), ("EDGES", "edge_count"),
         ("UNRESOLVED", "unresolved_edge_count"), ("CURATED", "curated_entity_count"))

# Bundles a page holding only the view, so the test does not depend on the shell around it.
BUILD = """
import * as esbuild from 'esbuild';
await esbuild.build({
  stdin: {
    contents: `
      import './src/components/sync';
      import { HttpTransport } from './src/transport/http';
      document.querySelector('erpl-sync-status').transport = new HttpTransport();
    `,
    resolveDir: '.', loader: 'ts',
  },
  bundle: true, format: 'esm', outfile: process.argv[1] + '/view.js', logLevel: 'silent',
});
"""


def test_payloads_equal_sql(sql, mcp):
    stats = mcp.tool("catalog_stats", {})
    for key, value in sql("stats")[0].items():
        assert stats[key] == value, key
    runs = mcp.tool("catalog_sync_status", {})["runs"]
    want = sql("v6_runs")
    assert [(r["id"], r["status"], r["scope"], r["mode"], r["finished_at"][:16]) for r in runs] \
        == [(r["id"], r["status"], r["scope"], r["mode"], r["finished"]) for r in want]


def _page(out):
    subprocess.run(["node", "--input-type=module", "-e", BUILD, "--", str(out)],
                   cwd=KIT, check=True, timeout=60)
    theme = KIT / "src" / "theme"
    css = "".join((theme / name).read_text() for name in ("tokens.css", "base.css")
                  if (theme / name).is_file())
    (out / "view.css").write_text(css, encoding="utf-8")
    (out / "index.html").write_text(
        '<!doctype html><meta charset="utf-8"><link rel="stylesheet" href="/view.css">'
        '<erpl-sync-status></erpl-sync-status><script type="module" src="/view.js"></script>',
        encoding="utf-8")


@browser.browser_test
def test_view_in_the_browser_equals_sql(sql, mcp, tmp_path):
    assert shutil.which("node"), "needs node and `npm ci` in packages/erpl-adt-ui"
    _page(tmp_path)
    labels = [r["label"] for r in sql("run_labels")]
    assert labels == ["2 changed · 57 unchanged", "59 unchanged", "59 added"]
    with devserve.serving(mcp.base_url, web_dir=tmp_path) as url:
        lines = browser.text(url, actions=[{"wait": labels[0]}])
    stats = sql("stats")[0]
    start = lines.index(STRIP[0][0])
    assert lines[start:start + 2 * len(STRIP)] == \
        [line for label, key in STRIP for line in (label, str(stats[key]))]
    assert [line for line in lines if line in labels] == labels
    for run in sql("v6_runs"):
        assert f"{run['finished']} UTC" in lines
