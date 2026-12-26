"""The data preview: `catalog webui --live`, the CLI and their rows, against the fake SAP system."""

import json
import os
import subprocess
import time
import urllib.request

import fake_bw_sap
import mcp_client
import pytest

_OPENER = urllib.request.build_opener(urllib.request.ProxyHandler({}))


def _env() -> dict:
    env = {k: v for k, v in os.environ.items() if not k.startswith(("SAP_", "ERPL_ADT_"))}
    return dict(env, DATAZOO_DISABLE_TELEMETRY="1", FAKE_PASSWORD="x")


@pytest.fixture(scope="module")
def sap():
    server = fake_bw_sap.serve()
    yield ["--host", "127.0.0.1", "--port", str(server.server_port), "--user", "U",
           "--password-env", "FAKE_PASSWORD", "--client", "001"]
    server.shutdown()


def _cli(binary, sap, tmp_path, *args):
    return subprocess.run([str(binary), *sap, "data", "preview", *args],
                          capture_output=True, text=True, timeout=60, cwd=tmp_path, env=_env())


def test_cli_shows_the_rows_of_a_table_and_of_an_adso(erpl_binary, sap, tmp_path):
    table = _cli(erpl_binary, sap, tmp_path, "T000")
    assert table.returncode == 0, table.stderr
    assert "SAP SE" in table.stdout

    adso = _cli(erpl_binary, sap, tmp_path, "ZT133E1", "--type", "adso", "--json")
    assert adso.returncode == 0, adso.stderr
    data = json.loads(adso.stdout)
    assert (data["table"], data["row_count"], data["limit_reached"]) == ("/BIC/AZT133E12", 100, True)


def test_cli_says_what_was_refused_or_wrong(erpl_binary, sap, tmp_path):
    refused = _cli(erpl_binary, sap, tmp_path, "ZSECRET", "--type", "table")
    assert refused.returncode == 1
    assert "authorization" in refused.stderr.lower()
    injected = _cli(erpl_binary, sap, tmp_path, "T000 WHERE 1")
    assert injected.returncode != 0
    assert "Not a table" in injected.stderr


def _call(url, method, params):
    body = json.dumps({"jsonrpc": "2.0", "id": 1, "method": method, "params": params}).encode()
    request = urllib.request.Request(f"{url}/mcp", body, {"Content-Type": "application/json"})
    with _OPENER.open(request, timeout=30) as response:
        return json.load(response)["result"]


def _serve(binary, db, tmp_path, *extra):
    port = mcp_client.free_port()
    log = open(tmp_path / f"webui-{port}.log", "w+")
    process = subprocess.Popen([str(binary), *extra, "catalog", "webui", str(db), "--port", str(port)],
                               stdout=log, stderr=subprocess.STDOUT, cwd=tmp_path, env=_env())
    deadline = time.monotonic() + mcp_client.START_TIMEOUT_SECONDS
    while "listening on" not in open(log.name).read():
        assert process.poll() is None and time.monotonic() < deadline, open(log.name).read()
        time.sleep(0.1)
    return process, f"http://127.0.0.1:{port}"


def test_webui_offers_the_preview_only_when_live(erpl_binary, fixture_db, sap, tmp_path):
    for live in (False, True):
        db = tmp_path / f"catalog-{live}.duckdb"
        db.write_bytes(fixture_db.read_bytes())
        # --host and --port of `catalog webui` are its own: SAP is --sap-host/--sap-port.
        flags = [{"--host": "--sap-host", "--port": "--sap-port"}.get(f, f) for f in sap]
        process, url = _serve(erpl_binary, db, tmp_path, *([*flags, "--live"] if live else []))
        try:
            names = [t["name"] for t in _call(url, "tools/list", {})["tools"]]
            assert ("adt_data_preview" in names) is live
            if live:
                result = _call(url, "tools/call", {"name": "adt_data_preview", "arguments": {
                    "object": "0D_FC_CUST", "object_type": "IOBJ", "format": "json"}})
                data = result["structuredContent"]
                assert data["table"] == "/BI0/PD_FC_CUST"
                assert data["rows"] == [["4711", "A"]]
                assert data["system"].endswith("client 001")
        finally:
            process.terminate()
            process.wait(timeout=30)


def test_webui_live_off_loopback_without_a_token_is_a_usage_error(erpl_binary, fixture_db, tmp_path):
    db = tmp_path / "catalog.duckdb"
    db.write_bytes(fixture_db.read_bytes())
    result = subprocess.run([str(erpl_binary), "catalog", "webui", str(db), "--live", "--host", "0.0.0.0",
                             "--port", str(mcp_client.free_port())],
                            capture_output=True, text=True, timeout=60, cwd=tmp_path, env=_env())
    assert result.returncode == 2, result.stderr
    assert "--auth-token" in result.stderr
