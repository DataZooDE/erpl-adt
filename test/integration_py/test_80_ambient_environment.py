"""A developer's day in a shell that exports RFC settings for other SAP tools (GitHub #153).

Real SAP system, Basic authentication from the environment, no profile: search, read, check
and an MCP client all work although SAP_SYSNR and SNC variables are exported.
"""
import json
import os
import subprocess

import pytest

from test_54_profile_usage import AMBIENT_SNC

CLASS = "CL_ABAP_TYPEDESCR"
SOURCE = f"/sap/bc/adt/oo/classes/{CLASS.lower()}/source/main"


@pytest.fixture(params=[{"SAP_SYSNR": "00"}, AMBIENT_SNC], ids=["sysnr", "all"])
def shell(request, cli, tmp_path):
    env = {k: v for k, v in os.environ.items() if not k.startswith(("SAP_", "ERPL_ADT_"))}
    env.update(request.param, SAP_HOST=cli.host, SAP_PORT=str(cli.port), SAP_USER=cli.user,
               SAP_PASSWORD=cli.password, SAP_CLIENT=cli.client)

    def run(*args, **kwargs):
        result = subprocess.run([cli.binary, *args], cwd=tmp_path, env=env, text=True,
                                capture_output=True, timeout=120, **kwargs)
        assert result.returncode == 0, f"{args}: {result.stdout}{result.stderr}"
        return result.stdout
    return run


def test_the_command_line_works(shell):
    hits = json.loads(shell("search", CLASS, "--type", "CLAS", "--json"))
    assert CLASS in json.dumps(hits)
    assert "describe_by_data" in shell("source", "read", SOURCE).lower()
    assert json.loads(shell("doctor", "--json"))


def test_an_mcp_client_works(shell):
    requests = [
        {"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {
            "protocolVersion": "2025-06-18", "capabilities": {}, "clientInfo": {"name": "t", "version": "1"}}},
        {"jsonrpc": "2.0", "method": "notifications/initialized"},
        {"jsonrpc": "2.0", "id": 2, "method": "tools/call",
         "params": {"name": "adt_search", "arguments": {"query": CLASS}}}]
    output = shell("mcp", input="".join(json.dumps(r) + "\n" for r in requests))
    answer = next(a for a in map(json.loads, output.splitlines()) if a.get("id") == 2)
    assert not answer["result"].get("isError"), answer
    assert CLASS in json.dumps(answer)
