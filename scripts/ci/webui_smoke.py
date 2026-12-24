#!/usr/bin/env python3
"""CI smoke check: does the embedded catalog Explorer web UI actually start?

Fills a scratch catalog with `catalog sync`, starts `<binary> catalog webui
<scratch>.duckdb --port <n>`, polls /healthz, then asserts the embedded Lit kit
(packages/erpl-adt-ui/dist/web) is served (not the 501 "not embedded" fallback a
build without it would silently return) and that the MCP payloads the UI shows
equal SQL against the catalog file. The SQL runs through the `duckdb` CLI if it
is on PATH; without it the values of the fixture are expected.

No SAP system involved — the sync reads from fake_bw_sap.py, which answers from
test/testdata/bw. Deliberately not a
pytest file under test/integration_py/: every fixture there requires or pulls
in SAP_PASSWORD, and this is a CI-infra check, not an ADT integration test.

Usage:
    python3 scripts/ci/webui_smoke.py --binary build/erpl-adt
"""

import argparse
import json
import os
import shutil
import socket
import subprocess
import sys
import tempfile
import time
import urllib.error
import urllib.request
from pathlib import Path

import fake_bw_sap

SYNC_TIMEOUT_SECONDS = 60
HEALTHZ_TIMEOUT_SECONDS = 15
HEALTHZ_POLL_INTERVAL_SECONDS = 0.5
PROCESS_TERMINATE_TIMEOUT_SECONDS = 5

ENTITY_COUNT_SQL = "SELECT count(*) AS v FROM entities"
EXCEPTION_AGGREGATION_SQL = (
    "SELECT i.exception_aggregation AS v FROM bw_infoobjects i "
    "JOIN entities e ON e.id = i.entity_id WHERE e.technical_name = '0D_FC_PRICE'"
)


def free_port() -> int:
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


def get(url: str):
    """GET url, returning (status, headers, body) even on a non-2xx response."""
    try:
        with urllib.request.urlopen(url, timeout=10) as resp:
            return resp.status, dict(resp.headers), resp.read().decode("utf-8", "replace")
    except urllib.error.HTTPError as e:
        return e.code, dict(e.headers or {}), e.read().decode("utf-8", "replace")


def post(url: str, body: str, headers: dict):
    """POST body to url, returning (status, headers, body) on any response."""
    request = urllib.request.Request(url, data=body.encode(), method="POST")
    request.add_header("Content-Type", "application/json")
    for name, value in headers.items():
        request.add_header(name, value)
    try:
        with urllib.request.urlopen(request, timeout=10) as resp:
            return resp.status, dict(resp.headers), resp.read().decode("utf-8", "replace")
    except urllib.error.HTTPError as e:
        return e.code, dict(e.headers or {}), e.read().decode("utf-8", "replace")


def wait_for_healthz(base_url: str, proc: subprocess.Popen) -> None:
    deadline = time.monotonic() + HEALTHZ_TIMEOUT_SECONDS
    last_error = None
    while time.monotonic() < deadline:
        if proc.poll() is not None:
            raise AssertionError(
                f"catalog webui exited early (code {proc.returncode}) before /healthz responded"
            )
        try:
            status, _, _ = get(f"{base_url}/healthz")
            if status == 200:
                return
            last_error = f"got HTTP {status}"
        except urllib.error.URLError as e:
            last_error = str(e)
        time.sleep(HEALTHZ_POLL_INTERVAL_SECONDS)
    raise AssertionError(f"/healthz never returned 200 within {HEALTHZ_TIMEOUT_SECONDS}s: {last_error}")


def seed_catalog(binary: Path, db_path: Path) -> None:
    """Sync the fixture InfoArea into db_path."""
    server = fake_bw_sap.serve()
    try:
        result = subprocess.run(
            [str(binary), "--host", "127.0.0.1", "--port", str(server.server_port),
             "--user", "SMOKE", "--password", "smoke", "--client", "001",
             "catalog", "sync", str(db_path), "--sid", "A4H",
             "--infoarea", fake_bw_sap.INFOAREA],
            capture_output=True, text=True, timeout=SYNC_TIMEOUT_SECONDS,
            cwd=db_path.parent, env=dict(os.environ, DATAZOO_DISABLE_TELEMETRY="1"),
        )
    finally:
        server.shutdown()
    assert result.returncode == 0, f"catalog sync failed: {result.stderr[-2000:]}"


def call_tool(base_url: str, name: str, arguments: dict) -> dict:
    request = {"jsonrpc": "2.0", "id": 1, "method": "tools/call",
               "params": {"name": name, "arguments": arguments}}
    status, _, body = post(f"{base_url}/mcp", json.dumps(request), {})
    assert status == 200, f"{name} returned {status}: {body[:500]}"
    return json.loads(json.loads(body)["result"]["content"][0]["text"])


def sql_value(db_path: Path, sql: str, fixture_value):
    """The single value of sql, read before the server locks the file."""
    if shutil.which("duckdb") is None:
        print(f"note: no duckdb CLI, expecting the fixture value {fixture_value!r}")
        return fixture_value
    env = {k: v for k, v in os.environ.items() if k != "AI_AGENT"}
    result = subprocess.run(
        ["duckdb", "-readonly", "-bail", "-json", str(db_path), "-c", sql],
        capture_output=True, text=True, timeout=60, env=env)
    assert result.returncode == 0, f"duckdb failed: {result.stderr.strip()}"
    return json.loads(result.stdout)[0]["v"]


def check_payloads(base_url: str, want: dict) -> None:
    hits = call_tool(base_url, "catalog_search", {"query": "", "object_type": "IOBJ",
                                                  "max_results": 100})["hits"]
    ids = [h["id"] for h in hits if h["technical_name"] == "0D_FC_PRICE"]
    assert ids, "the synced InfoObject 0D_FC_PRICE is not in the catalog"
    entity = call_tool(base_url, "catalog_get", {"id": ids[0]})
    assert "infoobject" in entity.get("bw", {}), (
        f"catalog_get returned no bw.infoobject: {json.dumps(entity)[:500]}")
    got = entity["bw"]["infoobject"].get("exception_aggregation")
    assert got == want["exception_aggregation"], (
        f"catalog_get exception_aggregation is {got!r}, SQL says {want['exception_aggregation']!r}")
    got = call_tool(base_url, "catalog_stats", {})["entity_count"]
    assert got == want["entity_count"], (
        f"catalog_stats entity_count is {got}, SQL says {want['entity_count']}")


def run_checks(base_url: str) -> None:
    # The critical regression check: a 501 here means ERPL_ADT_HAVE_WEBUI
    # wasn't actually defined for this binary — dist/web was missing when
    # CMake configured.
    status, headers, body = get(f"{base_url}/")
    assert status == 200, f"GET / returned {status} (expected 200 — is the web UI embedded?): {body[:500]}"
    content_type = headers.get("Content-Type", "")
    assert content_type.startswith("text/html"), f"GET / Content-Type was '{content_type}', expected text/html"
    assert "<erpl-app-shell" in body, f"GET / is not the kit's page: {body[:500]}"
    index_body = body

    for path, expected_type in (("/erpl-adt-ui.js", "application/javascript"),
                                ("/erpl-adt-ui.css", "text/css"),
                                ("/favicon.svg", "image/svg+xml")):
        status, headers, _ = get(f"{base_url}{path}")
        assert status == 200, f"GET {path} returned {status} (expected 200)"
        content_type = headers.get("Content-Type", "")
        assert content_type == expected_type, (
            f"GET {path} Content-Type was '{content_type}', expected {expected_type}")

    # SPA fallback: the app routes client-side, so a deep link with no matching
    # embedded file must still resolve to index.html (200), not a raw 404 —
    # mirrors test_mcp_http_server.cpp's own assertion.
    status, _, deep_link_body = get(f"{base_url}/entity/does-not-exist")
    assert status == 200, f"GET /entity/does-not-exist returned {status} (expected 200, SPA fallback)"
    assert deep_link_body == index_body, "SPA fallback body doesn't match index.html"

    # DNS rebinding (#50), against the shipped default rather than a unit-test
    # approximation. A page at evil.example that points its own name at
    # 127.0.0.1 reaches this server believing it is same-origin, so its Origin
    # matches its Host — both written by the attacker. The Host is the half
    # they cannot launder, and it must be refused here with no flags set.
    call = '{"jsonrpc":"2.0","id":1,"method":"tools/list"}'
    status, headers, _ = post(f"{base_url}/mcp", call,
                              {"Host": "rebind.evil.example",
                               "Origin": "http://rebind.evil.example"})
    assert status == 403, f"a rebound Host was answered {status}, expected 403"
    assert not headers.get("Access-Control-Allow-Origin"), (
        "a refused request still carried an Access-Control-Allow-Origin header"
    )

    # A refusal must reach the client whole, whatever the request carried.
    # The server decides before it reads the body; replying and closing the
    # socket with that body unread makes TCP send a reset, and the client
    # loses the 403 that tells it what to allow. Windows showed it with the
    # small body above (CI, 2026-11-20); a 2 MB body shows it on Linux too.
    big = '{"jsonrpc":"2.0","id":1,"method":"tools/list","pad":"' + "x" * 2_000_000 + '"}'
    for what, headers, hint in (
            ("rebound Host", {"Host": "rebind.evil.example",
                              "Origin": "http://rebind.evil.example"}, "--allowed-hosts"),
            ("foreign Origin", {"Origin": "http://evil.example"}, "--cors-origin")):
        for attempt in range(20):
            try:
                status, _, body = post(f"{base_url}/mcp", big, headers)
            except (ConnectionResetError, BrokenPipeError, urllib.error.URLError) as e:
                raise AssertionError(
                    f"refusing a {what} with a 2 MB body reset the connection "
                    f"(attempt {attempt + 1}/20): {e!r}") from e
            assert status == 403, f"{what} with a 2 MB body answered {status}, expected 403"
            assert hint in body, f"{what}: the 403 lost its explanation: {body[:200]!r}"

    # And the developer on loopback is untouched, which is the whole point of
    # scoping the rule to hosts rather than to browsers in general.
    status, _, _ = post(f"{base_url}/mcp", call, {})
    assert status == 200, f"a loopback POST /mcp returned {status}, expected 200"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", required=True, help="Path to the erpl-adt binary")
    parser.add_argument("--host", default="127.0.0.1")
    args = parser.parse_args()

    binary = Path(args.binary).resolve()
    if not binary.exists():
        print(f"FAIL: binary not found: {binary}", file=sys.stderr)
        return 1

    port = free_port()
    base_url = f"http://{args.host}:{port}"

    with tempfile.TemporaryDirectory(prefix="erpl-adt-webui-smoke-") as scratch_dir:
        db_path = Path(scratch_dir) / "smoke.duckdb"
        try:
            seed_catalog(binary, db_path)
            want = {"entity_count": sql_value(db_path, ENTITY_COUNT_SQL, 59),
                    "exception_aggregation": sql_value(db_path, EXCEPTION_AGGREGATION_SQL, "AV0")}
        except (AssertionError, subprocess.TimeoutExpired) as e:
            print(f"FAIL: {e}", file=sys.stderr)
            return 1
        proc = subprocess.Popen(
            [str(binary), "catalog", "webui", str(db_path), "--port", str(port), "--host", args.host],
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
        )
        try:
            wait_for_healthz(base_url, proc)
            run_checks(base_url)
            check_payloads(base_url, want)
        except AssertionError as e:
            print(f"FAIL: {e}", file=sys.stderr)
            if proc.poll() is not None and proc.stdout is not None:
                print("--- process output ---", file=sys.stderr)
                print(proc.stdout.read(), file=sys.stderr)
            return 1
        finally:
            proc.terminate()
            try:
                proc.wait(timeout=PROCESS_TERMINATE_TIMEOUT_SECONDS)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait(timeout=PROCESS_TERMINATE_TIMEOUT_SECONDS)

    print("PASS: embedded catalog web UI serves the kit and the SPA fallback, refuses a "
          "rebound Host, and catalog_get/catalog_stats equal SQL")
    return 0


if __name__ == "__main__":
    sys.exit(main())
