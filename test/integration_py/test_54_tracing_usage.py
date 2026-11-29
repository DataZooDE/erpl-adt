"""Real-process YAML tracing tests; live RFC cases opt in with SAP_SNC_TEST_CONFIG."""
import json
import os
from pathlib import Path
import subprocess

import pytest


def binary_environment():
    binary = str(Path(os.getenv("ERPL_ADT_BINARY", Path(__file__).parents[2] / "build/erpl-adt")).resolve())
    env = {key: value for key, value in os.environ.items()
           if not key.startswith(("SAP_", "ERPL_ADT_", "SAPRFC_TRACE_"))}
    env["DATAZOO_DISABLE_TELEMETRY"] = "1"
    return binary, env


def initialize_request():
    return {"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {
        "protocolVersion": "2025-03-26", "capabilities": {},
        "clientInfo": {"name": "yaml-tracing-test", "version": "1"}}}


@pytest.mark.parametrize("tracing", [
    "tracing: [rfc_wire]\n", "tracing:\n  rfc_wire: typo\n",
    "tracing:\n  rfc_wrie: true\n",
])
def test_invalid_tracing_refused_before_mcp_starts(tmp_path, tracing):
    binary, env = binary_environment()
    profile = tmp_path / "connection.yaml"
    profile.write_text("connection:\n  host: localhost\n" + tracing)
    result = subprocess.run([binary, "mcp", "--config", str(profile)],
                            input=json.dumps(initialize_request()) + "\n",
                            cwd=tmp_path, env=env, capture_output=True, text=True, timeout=10)
    assert result.returncode != 0
    assert "tracing" in result.stderr.lower()
    assert not result.stdout.strip(), "Invalid tracing must fail before MCP initialization"


def test_yaml_tracing_preserves_offline_mcp_initialization(tmp_path):
    binary, env = binary_environment()
    profile = tmp_path / "connection.yaml"
    profile.write_text("connection:\n  host: localhost\ntracing:\n"
                       "  rfc_wire: true\n  rfc_invoke: true\n"
                       "  rfc_abi: false\n  rfc_stubs: false\n")
    result = subprocess.run([binary, "mcp", "--config=" + str(profile)],
                            input=json.dumps(initialize_request()) + "\n",
                            cwd=tmp_path, env=env, capture_output=True, text=True, timeout=10)
    assert result.returncode == 0, result.stderr
    messages = [json.loads(line) for line in result.stdout.splitlines()]
    assert any(message.get("id") == 1 and "result" in message for message in messages)
    assert "[wire]" not in result.stdout


@pytest.mark.parametrize("entry", ["cli", "mcp"])
@pytest.mark.parametrize("enabled", [True, False])
def test_live_snc_yaml_tracing_controls_actual_protocol_output(tmp_path, entry, enabled):
    source_profile = os.getenv("SAP_SNC_TEST_CONFIG")
    if not source_profile:
        pytest.skip("Set SAP_SNC_TEST_CONFIG for live RFC tracing acceptance")
    source = Path(source_profile).read_text()
    assert "\ntracing:" not in "\n" + source, "Use a baseline SNC profile without tracing"
    profile = tmp_path / "traced-snc.yaml"
    value = "true" if enabled else "false"
    profile.write_text(source.rstrip() + "\ntracing:\n"
                       f"  rfc_wire: {value}\n  rfc_invoke: {value}\n")
    binary, env = binary_environment()
    # Explicit false must disable ambient switches; true must work without them.
    if not enabled:
        env.update(SAPRFC_TRACE_WIRE="1", SAPRFC_TRACE_INVOKE="1")
    if entry == "cli":
        command = [binary, "discover", "services", "--config", str(profile), "--json"]
        requests = None
    else:
        command = [binary, "mcp", "--config=" + str(profile)]
        requests = "".join(json.dumps(request) + "\n" for request in [
            initialize_request(),
            {"jsonrpc": "2.0", "method": "notifications/initialized"},
            {"jsonrpc": "2.0", "id": 2, "method": "tools/call", "params": {
                "name": "adt_discover", "arguments": {}}},
        ])
    result = subprocess.run(command, input=requests, cwd=tmp_path, env=env,
                            capture_output=True, text=True, timeout=60)
    assert result.returncode == 0, "Real SAP discovery must succeed with tracing on or off"
    if entry == "cli":
        assert json.loads(result.stdout)
    else:
        messages = [json.loads(line) for line in result.stdout.splitlines()]
        reply = next(message for message in messages if message.get("id") == 2)
        assert "result" in reply and not reply["result"].get("isError")
    # Do not print trace contents in assertion failures: payloads are confidential.
    assert ("[wire]" in result.stderr) == enabled
    assert ("INVOKE " in result.stderr) == enabled
    assert "[wire]" not in result.stdout and "INVOKE " not in result.stdout
