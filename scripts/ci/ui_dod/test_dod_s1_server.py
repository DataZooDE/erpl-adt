"""S1: one server per catalog, its token, and what the CLI says when something is wrong.

Everything runs against the fixture catalog and the fake BW server; no SAP."""

import json
import os
import shutil
import stat
import subprocess
import time
import urllib.error
import urllib.request
from pathlib import Path

import browser
import fake_bw_sap
import mcp_client
import pytest

TOKEN = "s1 token"
_OPENER = urllib.request.build_opener(urllib.request.ProxyHandler({}))


def _env() -> dict:
    return dict(os.environ, DATAZOO_DISABLE_TELEMETRY="1")


def _run(binary: Path, *args, cwd: Path, stdin: str | None = None):
    return subprocess.run([str(binary), *map(str, args)], capture_output=True, text=True,
                          timeout=60, cwd=cwd, env=_env(), input=stdin)


@pytest.fixture
def db(fixture_db, tmp_path) -> Path:
    copy = tmp_path / "catalog.duckdb"
    shutil.copy(fixture_db, copy)
    return copy


class _Served:
    def __init__(self, binary: Path, db: Path, *extra: str):
        self.port = mcp_client.free_port()
        self.url = f"http://127.0.0.1:{self.port}"
        self.log = open(db.parent / "webui.log", "w+")
        self.process = subprocess.Popen(
            [str(binary), "catalog", "webui", str(db), "--port", str(self.port), *extra],
            stdout=self.log, stderr=subprocess.STDOUT, cwd=db.parent, env=_env())
        deadline = time.monotonic() + mcp_client.START_TIMEOUT_SECONDS
        while "listening on" not in self.output():
            assert self.process.poll() is None and time.monotonic() < deadline, self.output()
            time.sleep(0.1)

    def output(self) -> str:
        return Path(self.log.name).read_text()

    def status(self, token: str | None) -> int:
        headers = {"Content-Type": "application/json"}
        if token is not None:
            headers["Authorization"] = f"Bearer {token}"
        body = json.dumps({"jsonrpc": "2.0", "id": 1, "method": "tools/list"}).encode()
        request = urllib.request.Request(f"{self.url}/mcp", data=body, headers=headers)
        try:
            with _OPENER.open(request, timeout=10) as response:
                return response.status
        except urllib.error.HTTPError as error:
            return error.code

    def stop(self) -> None:
        self.process.terminate()
        self.process.wait(timeout=20)
        self.log.close()


@pytest.fixture
def served(erpl_binary, db):
    server = _Served(erpl_binary, db, "--auth-token", TOKEN)
    try:
        yield server
    finally:
        if server.process.poll() is None:
            server.stop()


def test_the_server_prints_a_token_link_and_keeps_a_private_file(served, db):
    assert served.status(None) == 401
    assert served.status(TOKEN) == 200
    assert f"{served.url}/#token=s1%20token" in served.output()
    record = db.parent / (db.name + ".server.json")
    assert json.loads(record.read_text())["port"] == served.port
    assert stat.S_IMODE(record.stat().st_mode) == 0o600
    served.stop()
    assert not record.exists()


def test_other_commands_go_through_the_server(erpl_binary, served, db, sql):
    count = sql("stats")[0]["entity_count"]
    name = "ZSDC01"

    def ok(*args):
        result = _run(erpl_binary, "catalog", *args, cwd=db.parent)
        assert result.returncode == 0, result.stderr
        return result.stdout

    assert name in ok("search", db, name)
    assert name in ok("get", db, name)
    assert "<svg" in ok("lineage", db, "--id", name) or "nodes" in ok(
        "lineage", db, "--id", name, "--format", "json")
    assert str(count) in ok("stats", db)
    assert name in ok("export", "--db", db, "--format", "csv")
    ok("annotate", db, "--id", name, "--owner", "s1-owner")
    assert "s1-owner" in ok("export", "--db", db, "--format", "json")


def test_an_mcp_client_is_bridged_to_the_server(erpl_binary, served, db):
    messages = [
        {"jsonrpc": "2.0", "id": 1, "method": "initialize",
         "params": {"protocolVersion": "2025-06-18", "capabilities": {},
                    "clientInfo": {"name": "s1", "version": "1"}}},
        {"jsonrpc": "2.0", "method": "notifications/initialized"},
        {"jsonrpc": "2.0", "id": 2, "method": "tools/call",
         "params": {"name": "catalog_annotate",
                    "arguments": {"technical_name": "ZSDC01", "owner": "s1-mcp"}}},
        {"jsonrpc": "2.0", "id": 3, "method": "tools/call",
         "params": {"name": "catalog_get", "arguments": {"technical_name": "ZSDC01"}}},
    ]
    result = _run(erpl_binary, "mcp", "--catalog-db", db, "--tools", "catalog", cwd=db.parent,
                  stdin="".join(json.dumps(m) + "\n" for m in messages))
    answers = {a.get("id"): a for a in map(json.loads, result.stdout.splitlines())}
    entity = answers[3]["result"]["structuredContent"]
    assert entity["biz_owner"] == "s1-mcp"
    assert entity["biz_curated_by"] == "mcp"


def test_a_sync_into_a_served_catalog_names_the_server(erpl_binary, served, db):
    result = _run(erpl_binary, "--host", "127.0.0.1", "--port", "1", "--user", "x",
                  "--password", "x", "catalog", "sync", db, "--sid", "A4H",
                  "--infoarea", "ZFIXTURES", cwd=db.parent)
    assert result.returncode == 6, result.stderr
    assert str(served.process.pid) in result.stderr and served.url in result.stderr
    assert "report it" not in result.stderr


def test_a_mistyped_path_creates_nothing(erpl_binary, tmp_path):
    result = _run(erpl_binary, "catalog", "webui", tmp_path / "typo.duckdb", cwd=tmp_path)
    assert result.returncode == 2
    assert not (tmp_path / "typo.duckdb").exists()


def test_a_taken_port_is_said_and_nothing_claims_to_listen(erpl_binary, fixture_db, served, tmp_path):
    second = tmp_path / "second.duckdb"
    shutil.copy(fixture_db, second)
    result = _run(erpl_binary, "catalog", "webui", second, "--port", served.port, cwd=tmp_path)
    assert result.returncode != 0
    assert str(served.port) in result.stderr
    assert "listening on" not in result.stderr


def _sync(binary: Path, db: Path, port: int, area: str):
    return _run(binary, "--host", "127.0.0.1", "--port", port, "--user", "x", "--password", "x",
                "--json", "catalog", "sync", db, "--sid", "A4H", "--infoarea", area, cwd=db.parent)


def test_sync_counts_and_failures(erpl_binary, tmp_path):
    server = fake_bw_sap.serve()
    try:
        db = tmp_path / "sync.duckdb"
        first = json.loads(_sync(erpl_binary, db, server.server_port, fake_bw_sap.INFOAREA).stdout)
        again = json.loads(_sync(erpl_binary, db, server.server_port, fake_bw_sap.INFOAREA).stdout)
        assert (again["added"], again["changed"], again["removed"]) == (0, 0, 0)
        assert again["unchanged"] == first["added"]
        # The fake answers 404 for most InfoObject definitions.
        assert first["status"] == "partial"

        typo = _sync(erpl_binary, tmp_path / "typo.duckdb", server.server_port, "ZTYPO")
        assert typo.returncode == 2
        assert json.loads(typo.stdout)["status"] == "failed"
        assert "SICF" not in typo.stdout + typo.stderr
        assert not (tmp_path / "typo.duckdb").exists()
    finally:
        server.shutdown()
        server.server_close()


def test_setup_writes_a_catalog_only_entry(erpl_binary, db):
    result = _run(erpl_binary, "setup", "mcp", "--client", "claude-desktop", "--executable",
                  erpl_binary, "--catalog-db", db, "--output", db.parent / "mcp.json", cwd=db.parent)
    assert result.returncode == 0, result.stderr
    entry = json.loads(result.stdout)["mcpServers"]["erpl-adt"]
    assert entry["args"] == ["mcp", "--catalog-db", str(db), "--tools", "catalog"]


@browser.browser_test
def test_the_page_takes_the_token_from_the_address(served):
    seen = browser.read(f"{served.url}/#token=s1%20token", actions=[{"wait": "ZSDC01"}])
    assert "token" not in seen["url"]


@browser.browser_test
def test_the_page_asks_for_a_missing_token(served):
    seen = browser.read(f"{served.url}/", actions=[{"wait": "needs an access token"}])
    assert any("needs an access token" in line for line in seen["texts"])
