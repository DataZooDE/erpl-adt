"""K1: the kit's HttpTransport, run in node against `catalog webui`, says what SQL says."""

import json
import shutil
import subprocess

import pytest

import export_fixtures

KIT = export_fixtures.REPO / "packages" / "erpl-adt-ui"

# Bundles src/transport/http.ts with the kit's esbuild and prints stats() of argv[1].
SCRIPT = """
import * as esbuild from 'esbuild';
const built = await esbuild.build({
  entryPoints: ['src/transport/http.ts'], bundle: true, write: false, format: 'esm',
  platform: 'node', logLevel: 'silent',
});
const url = 'data:text/javascript;base64,' + Buffer.from(built.outputFiles[0].text).toString('base64');
const { HttpTransport } = await import(url);
console.log(JSON.stringify(await new HttpTransport({ baseUrl: process.argv[1] }).stats()));
"""


def test_http_transport_stats_equal_sql(sql, mcp):
    if not shutil.which("node") or not (KIT / "node_modules" / "esbuild").is_dir():
        pytest.skip("needs node and `npm ci` in packages/erpl-adt-ui")
    result = subprocess.run(["node", "--input-type=module", "-e", SCRIPT, "--", mcp.base_url],
                            cwd=KIT, capture_output=True, text=True, timeout=60)
    assert result.returncode == 0, result.stderr[-3000:]
    got = json.loads(result.stdout)
    want = sql("k1_cache")[0]
    assert got["schemaVersion"] == want["schema_version"]
    assert got["entityCount"] == want["entity_count"]
    assert got["cacheSyncedAt"] == want["synced_at"]
    assert got["cacheLastRun"]["status"] == "partial"
