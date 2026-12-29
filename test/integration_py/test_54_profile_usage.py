"""Connection profile regressions exercised through the installed CLI."""
import json
import os
from pathlib import Path
import socket
import subprocess
import threading

import pytest

from test_54_sso_protocol import mtls_peer  # noqa: F401


def binary_and_environment():
    binary = str(Path(os.getenv("ERPL_ADT_BINARY", Path(__file__).parents[2] / "build/erpl-adt")).resolve())
    env = {key: value for key, value in os.environ.items()
           if not key.startswith(("SAP_", "ERPL_ADT_"))}
    env["ERPL_ADT_TELEMETRY"] = "0"
    return binary, env


@pytest.mark.parametrize("value", ["true", "True", "TRUE", "yes", "on", "1", "typo"])
def test_https_profile_never_sends_plaintext_password(tmp_path, value):
    binary, env = binary_and_environment()
    received = []
    with socket.socket() as listener:
        listener.bind(("127.0.0.1", 0))
        listener.listen()
        listener.settimeout(2)

        def record():
            try:
                connection, _ = listener.accept()
            except socket.timeout:
                return
            with connection:
                connection.settimeout(2)
                received.append(connection.recv(8192))

        worker = threading.Thread(target=record, daemon=True)
        worker.start()
        profile = tmp_path / "connection.yaml"
        profile.write_text(
            "connection:\n  host: 127.0.0.1\n"
            f"  port: {listener.getsockname()[1]}\n  https: {value}\n"
            "  user: DUMMY\n  password: DUMMY\n  client: '001'\n")
        result = subprocess.run([binary, "--config", str(profile), "discover", "services"],
                                cwd=tmp_path, env=env, capture_output=True, timeout=10)
        worker.join(timeout=3)
    assert result.returncode != 0  # Recorder is deliberately not an ADT server.
    assert all(b"Authorization:" not in packet for packet in received), received
    if value in ("1", "typo"):
        assert not received, "Invalid booleans must fail before connecting"
    else:
        assert received and received[0].startswith(b"\x16\x03"), "Expected TLS ClientHello"


def test_saved_certificate_profile_can_move_to_another_directory(mtls_peer, tmp_path):
    port, cert, key, received, _ = mtls_peer
    binary, env = binary_and_environment()
    login = subprocess.run([
        binary, "login", "--host", "127.0.0.1", "--port", str(port),
        "--client", "040", "--https", "--insecure", "--auth", "x509",
        "--client-certificate", cert.name, "--client-key", key.name],
        cwd=tmp_path, env=env, capture_output=True, text=True, timeout=10)
    assert login.returncode == 0, login.stderr
    new_directory = tmp_path / "mcp-working-directory"
    new_directory.mkdir()
    (tmp_path / ".adt.creds").rename(new_directory / ".adt.creds")
    profile = json.loads((new_directory / ".adt.creds").read_text())
    assert Path(profile["client_certificate"]).is_absolute()
    assert Path(profile["client_key"]).is_absolute()
    assert profile["insecure"] is True
    result = subprocess.run([binary, "discover", "services"], cwd=new_directory,
                            env=env, capture_output=True, text=True, timeout=15)
    assert result.returncode == 0, result.stderr
    assert received


# What a shell profile, a container or a scheduler of an SAP shop exports for
# other tools (GitHub #153).
AMBIENT_SNC = {"SAP_SYSNR": "00", "SAP_SNC_LIBRARY": "/opt/sap/libsapcrypto.so", "SAP_SNC_PARTNER": "p:CN=A4H",
               "SAP_SNC_NAME": "p:CN=ME", "SAP_SNC_QOP": "9", "SAP_MESSAGE_SERVER_HOST": "ms.test",
               "SAP_MESSAGE_SERVER_SERVICE": "3601", "SAP_MESSAGE_SERVER_SID": "A4H", "SAP_LOGON_GROUP": "PUBLIC"}


@pytest.mark.parametrize("ambient", [{"SAP_SYSNR": "00"}, {"SAP_LOGON_GROUP": "PUBLIC"}, AMBIENT_SNC],
                         ids=["sysnr", "logon-group", "all"])
@pytest.mark.parametrize("client", ["cli", "doctor", "mcp"])
def test_ambient_snc_variables_do_not_stop_basic_authentication(tmp_path, ambient, client):
    from test_12_protocol_contracts import StubAdtServer
    discovery = (Path(__file__).parent.parent / "testdata/discovery_response.xml").read_text()
    binary, env = binary_and_environment()
    env.update(ambient, SAP_PASSWORD="fixture-password")
    reached = []

    def get(request):
        reached.append(request.path)
        return 200, {"Content-Type": "application/xml"}, discovery

    with StubAdtServer({("GET", "*"): get}) as server:
        flags = ["--host", "127.0.0.1", "--port", str(server.port), "--user", "DEMO", "--client", "001"]
        command = {"cli": ["discover", "services", "--json"], "doctor": ["doctor", "--json"], "mcp": ["mcp"]}[client]
        requests = [
            {"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {
                "protocolVersion": "2025-06-18", "capabilities": {}, "clientInfo": {"name": "t", "version": "1"}}},
            {"jsonrpc": "2.0", "method": "notifications/initialized"},
            {"jsonrpc": "2.0", "id": 2, "method": "tools/call", "params": {"name": "adt_discover", "arguments": {}}}]
        result = subprocess.run([binary, *flags, *command], cwd=tmp_path, env=env, text=True, capture_output=True,
                                input="".join(json.dumps(r) + "\n" for r in requests), timeout=30)
    output = result.stdout + result.stderr
    assert "SNC settings" not in output and "message-server" not in output, output
    assert reached, output
    if client == "cli":
        assert result.returncode == 0, output
    if client == "mcp":
        answers = [json.loads(line) for line in result.stdout.splitlines()]
        answer = next(a for a in answers if a.get("id") == 2)
        assert not answer["result"].get("isError"), answer


def test_a_typed_system_number_without_snc_is_refused_by_name(tmp_path):
    binary, env = binary_and_environment()
    env.update(SAP_PASSWORD="x")
    result = subprocess.run([binary, "--host", "127.0.0.1", "--port", "9", "--sysnr", "00", "search", "ZCL_X*", "--json"],
                            cwd=tmp_path, env=env, text=True, capture_output=True, timeout=10)
    assert result.returncode == 99, result.stderr
    assert "sysnr (flag:sysnr)" in json.loads(result.stderr)["error"]["message"]


def test_effective_configuration_shows_what_is_ignored(tmp_path):
    binary, env = binary_and_environment()
    env.update(AMBIENT_SNC, SAP_HOST="sap.test")
    result = subprocess.run([binary, "profile", "effective", "--json"],
                            cwd=tmp_path, env=env, text=True, capture_output=True, timeout=10)
    assert result.returncode == 0, result.stderr
    document = json.loads(result.stdout)
    assert document["sources"]["sysnr"] == "ignored:environment:SAP_SYSNR"
    assert document["sources"]["logon_group"] == "ignored:environment:SAP_LOGON_GROUP"
    assert not {"sysnr", "snc_library", "message_server_host"} & document["connection"].keys()
