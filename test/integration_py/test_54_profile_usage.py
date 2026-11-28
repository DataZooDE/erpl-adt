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
