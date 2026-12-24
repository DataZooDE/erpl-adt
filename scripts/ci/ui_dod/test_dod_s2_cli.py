"""S2: a stdio MCP client leaves the catalog free between calls, and what the CLI prints.

Everything runs against the fixture catalog; no SAP."""

import json
import subprocess
from pathlib import Path

from test_dod_s1_server import _Served, _env, _run, db  # noqa: F401  (db is a fixture)


class _Stdio:
    def __init__(self, binary: Path, db: Path):
        self.process = subprocess.Popen(
            [str(binary), "mcp", "--catalog-db", str(db), "--tools", "catalog"],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True,
            cwd=db.parent, env=_env())
        self.next_id = 0

    def call(self, name: str, arguments: dict) -> dict:
        self.next_id += 1
        self.process.stdin.write(json.dumps(
            {"jsonrpc": "2.0", "id": self.next_id, "method": "tools/call",
             "params": {"name": name, "arguments": arguments}}) + "\n")
        self.process.stdin.flush()
        result = json.loads(self.process.stdout.readline())["result"]
        assert not result.get("isError"), result
        return result["structuredContent"]

    def stop(self) -> None:
        self.process.stdin.close()
        self.process.wait(timeout=20)


def test_an_idle_stdio_server_blocks_neither_the_cli_nor_the_web_ui(erpl_binary, db):
    client = _Stdio(erpl_binary, db)
    try:
        assert client.call("catalog_get", {"technical_name": "ZSDC01"})["technical_name"]
        found = _run(erpl_binary, "catalog", "search", db, "ZSDC01", cwd=db.parent)
        assert found.returncode == 0, found.stderr
        client.call("catalog_annotate", {"technical_name": "ZSDC01", "owner": "s2-own"})

        server = _Served(erpl_binary, db)
        try:
            # The file is the server's now: the next calls go through it.
            client.call("catalog_annotate", {"technical_name": "ZSDC01", "owner": "s2-bridged"})
            entity = client.call("catalog_get", {"technical_name": "ZSDC01"})
            assert entity["biz_owner"] == "s2-bridged"
            assert entity["biz_curated_by"] == "mcp"
        finally:
            server.stop()
        # And back to the file once the server is gone.
        assert client.call("catalog_get",
                           {"technical_name": "ZSDC01"})["biz_owner"] == "s2-bridged"
    finally:
        client.stop()


def test_catalog_get_shows_the_curation_and_a_readable_bw_part(erpl_binary, db):
    noted = _run(erpl_binary, "catalog", "annotate", db, "--id", "ZSDC01", "--owner", "s2-owner",
                 "--definition", "Sales, as s2 defines it", cwd=db.parent)
    assert noted.returncode == 0, noted.stderr
    for name in ("ZSDC01", "ZSALES_Q01"):
        shown = _run(erpl_binary, "catalog", "get", db, name, cwd=db.parent)
        if name == "ZSDC01":
            assert shown.returncode == 0, shown.stderr
            assert "owner: s2-owner" in shown.stdout
            assert "definition: Sales, as s2 defines it" in shown.stdout
        assert '{"' not in shown.stdout, shown.stdout


def test_catalog_lineage_takes_the_name_like_get(erpl_binary, db):
    result = _run(erpl_binary, "catalog", "lineage", db, "ZSDC01", "--format", "json",
                  cwd=db.parent)
    assert result.returncode == 0, result.stderr
    assert json.loads(result.stdout)["nodes"]
