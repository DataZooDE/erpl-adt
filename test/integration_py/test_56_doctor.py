"""First-run diagnostics through the real CLI and real HTTP/SAP connections."""
import json
import os
from pathlib import Path
import socket
import subprocess
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

import pytest
from test_54_sso_protocol import mtls_peer  # noqa: F401

DISCOVERY = ('<app:service xmlns:app="http://www.w3.org/2007/app" '
             'xmlns:atom="http://www.w3.org/2005/Atom"><app:workspace>'
             '<atom:title>Sources</atom:title><app:collection href="/sap/bc/adt/oo/classes">'
             '<atom:title>Classes</atom:title></app:collection></app:workspace></app:service>')
SECRET = "DOCTOR_PRIVATE_PAYLOAD_87a2"


def run_doctor(tmp_path, flags, json_mode=True, extra_env=None):
    binary = str(Path(os.environ.get("ERPL_ADT_BINARY", Path(__file__).parents[2] / "build/erpl-adt")).resolve())
    env = {k: v for k, v in os.environ.items() if not k.startswith(("SAP_", "ERPL_ADT_", "SAPRFC_TRACE_"))}
    env["DATAZOO_DISABLE_TELEMETRY"] = "1"
    env.update(extra_env or {})
    command = [binary, "doctor", *flags]
    if json_mode:
        command.append("--json")
    return subprocess.run(command, cwd=tmp_path, env=env, capture_output=True, text=True, timeout=20)


@pytest.mark.parametrize("status,body,expected", [
    (200, DISCOVERY, "ok"),
    (200, "<html>" + SECRET + "</html>", "discovery"),
    (401, SECRET, "authentication"),
    (403, SECRET, "authorization"),
    (404, SECRET, "discovery"),
    (503, SECRET, "server_unavailable"),
    (429, SECRET, "server_unavailable"),
    (302, SECRET, "redirect"),
])
def test_doctor_real_http_evidence(tmp_path, status, body, expected):
    requests = []
    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):
            requests.append(("GET", self.path))
            data = body.encode()
            self.send_response(status)
            self.send_header("Content-Type", "application/atomsvc+xml")
            self.send_header("Content-Length", str(len(data)))
            self.end_headers()
            self.wfile.write(data)
        def log_message(self, *_):
            pass
    server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
    thread = threading.Thread(target=server.serve_forever, daemon=True)
    thread.start()
    try:
        result = run_doctor(tmp_path, ["--host", "127.0.0.1", "--port", str(server.server_port),
                                      "--user", "TEST", "--password", SECRET, "--client", "001"])
    finally:
        server.shutdown()
        server.server_close()
        thread.join()
    report = json.loads(result.stdout)
    assert report["schema_version"] == 1
    assert report["ok"] == (expected == "ok")
    assert result.returncode == (0 if expected == "ok" else 1)
    if expected != "ok":
        failed = [check for check in report["checks"] if check["status"] == "failed"]
        assert len(failed) == 1 and failed[0]["stage"] == expected
        assert failed[0]["next_action"]
    assert requests and all(method == "GET" and path.startswith("/sap/bc/adt/discovery") for method, path in requests)
    assert SECRET not in result.stdout + result.stderr
    assert not (tmp_path / ".adt.creds").exists()


def test_doctor_invalid_configuration_is_redacted(tmp_path):
    result = run_doctor(tmp_path, ["--port", SECRET])
    report = json.loads(result.stdout)
    assert result.returncode != 0 and not report["ok"]
    assert report["checks"][0]["stage"] == "configuration"
    assert report["checks"][0]["status"] == "failed"
    assert SECRET not in result.stdout + result.stderr


def test_doctor_closed_port_human_output(tmp_path):
    with socket.socket() as sock:
        sock.bind(("127.0.0.1", 0))
        port = sock.getsockname()[1]
    result = run_doctor(tmp_path, ["--host", "127.0.0.1", "--port", str(port), "--password", "test"], json_mode=False)
    assert result.returncode != 0
    assert "failed connection:" in result.stdout.lower()
    assert "Next:" in result.stdout


def test_live_doctor_fresh_directory(tmp_path, sap_config):
    profile = tmp_path / "connection.yaml"
    profile.write_text("connection:\n" + "".join(f"  {key}: {json.dumps(str(value))}\n" for key, value in sap_config.items()))
    before = profile.read_bytes()
    result = run_doctor(tmp_path, ["--config", str(profile)])
    assert result.returncode == 0, "Live A4H doctor failed; inspect sanitized doctor output"
    report = json.loads(result.stdout)
    assert report["ok"] and any(c["stage"] == "discovery" and c["status"] == "passed" for c in report["checks"])
    assert profile.read_bytes() == before and not (tmp_path / ".adt.creds").exists()
    assert sap_config["password"] not in result.stdout + result.stderr


@pytest.mark.parametrize("trusted", [True, False])
def test_doctor_tls_and_mapped_identity(tmp_path, mtls_peer, trusted):
    port, cert, key, received, _ = mtls_peer
    flags = ["--host", "127.0.0.1", "--port", str(port), "--client", "040", "--https",
             "--auth", "x509", "--client-certificate", str(cert), "--client-key", str(key)]
    if trusted:
        flags += ["--ca-certificate", str(cert)]
    result = run_doctor(tmp_path, flags)
    report = json.loads(result.stdout)
    assert report["ok"] == trusted
    if trusted:
        assert result.returncode == 0
        assert any(c["stage"] == "identity" and c["status"] == "passed" for c in report["checks"])
        assert received and all("authorization" not in {k.lower() for k in headers} for _, headers, _ in received)
    else:
        assert result.returncode != 0
        assert any(c["stage"] == "tls" and c["status"] == "failed" for c in report["checks"])
        assert not received


@pytest.mark.parametrize("profile_env", ["SAP_SNC_TEST_CONFIG", "SAP_X509_TEST_CONFIG"])
def test_live_doctor_sso_profile(tmp_path, profile_env):
    profile = os.getenv(profile_env)
    if not profile:
        pytest.skip(f"Set {profile_env} for real SAP SSO acceptance")
    result = run_doctor(tmp_path, ["--config", profile])
    assert result.returncode == 0, "Live SSO doctor failed; inspect sanitized report"
    report = json.loads(result.stdout)
    assert report["ok"]
    assert any(c["stage"] == "identity" and c["status"] == "passed" for c in report["checks"])


@pytest.mark.parametrize("contents", ["connection: [", "tracing: {rfc: [invalid]}\n"])
def test_doctor_startup_configuration_uses_report(tmp_path, contents):
    profile = tmp_path / (SECRET + ".yaml")
    profile.write_text(contents)
    result = run_doctor(tmp_path, ["--config", str(profile)])
    report = json.loads(result.stdout)
    assert result.returncode == 1 and not report["ok"]
    assert report["checks"][0]["stage"] == "configuration"
    assert SECRET not in result.stdout + result.stderr


def test_doctor_rejects_an_unknown_flag_like_every_command(tmp_path):
    result = run_doctor(tmp_path, ["--password", SECRET, "--port", "1", "--hots", "localhost"])
    assert result.returncode == 2
    error = json.loads(result.stderr)["error"]
    assert error["category"] == "validation" and error["exit_code"] == 2
    assert "--hots" in error["message"]
    assert result.stdout == "" and SECRET not in result.stderr


@pytest.mark.parametrize("flags", [["check", "unexpected"]])
def test_doctor_rejects_unrecognized_arguments(tmp_path, flags):
    result = run_doctor(tmp_path, ["--password", SECRET, "--port", "1", *flags])
    report = json.loads(result.stdout)
    assert result.returncode == 1 and not report["ok"]
    assert report["checks"][0]["stage"] == "configuration"
    assert report["checks"][0]["status"] == "failed"


@pytest.mark.parametrize("flags", [
    ["--auth", "x509", "--client-certificate", "missing.pem", "--client-key", "missing.key"],
    ["--auth", "snc", "--snc-library", "missing-provider"],
    ["--auth", "x509", "--https", "--client-certificate", "missing.pem", "--client-key", "missing.key"],
])
def test_doctor_local_auth_setup_is_configuration_failure(tmp_path, flags):
    result = run_doctor(tmp_path, flags)
    report = json.loads(result.stdout)
    assert not report["ok"]
    failed = [c for c in report["checks"] if c["status"] == "failed"]
    assert failed[0]["stage"] == "configuration"
    assert not any(c["stage"] == "session" and c["status"] == "passed" for c in report["checks"])


@pytest.mark.parametrize("failure", ["missing_endpoint", "malformed_identity"])
def test_doctor_identity_failure_is_not_discovery(tmp_path, mtls_peer, failure):
    port, cert, key, received, identity = mtls_peer
    if failure == "missing_endpoint":
        identity["http_status"] = 404
    else:
        identity.pop("userName")
    result = run_doctor(tmp_path, ["--host", "127.0.0.1", "--port", str(port), "--client", "040",
                                  "--https", "--auth", "x509", "--client-certificate", str(cert),
                                  "--client-key", str(key), "--ca-certificate", str(cert)])
    report = json.loads(result.stdout)
    assert not report["ok"]
    assert any(c["stage"] == "identity" and c["status"] == "failed" for c in report["checks"])
    assert not any("/discovery" in path for path, _, _ in received)


def test_doctor_preserves_shorter_yaml_timeout(tmp_path):
    import time
    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):
            time.sleep(3)
            try:
                self.send_response(200)
                self.send_header("Content-Length", str(len(DISCOVERY)))
                self.end_headers()
                self.wfile.write(DISCOVERY.encode())
            except (BrokenPipeError, ConnectionResetError):
                pass
        def log_message(self, *_):
            pass
    server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
    thread = threading.Thread(target=server.serve_forever, daemon=True)
    thread.start()
    profile = tmp_path / "timeout.yaml"
    profile.write_text(f'connection:\n  host: 127.0.0.1\n  port: {server.server_port}\n  password: test\ntimeout: 1\n')
    try:
        start = time.monotonic()
        result = run_doctor(tmp_path, ["--config", str(profile)])
        elapsed = time.monotonic() - start
    finally:
        server.shutdown()
        server.server_close()
        thread.join()
    report = json.loads(result.stdout)
    assert not report["ok"]
    assert elapsed < 2.5
    assert any(c["stage"] == "timeout" and c["status"] == "failed" for c in report["checks"])


@pytest.mark.parametrize("mode", ["basic", "snc"])
def test_live_doctor_repeated_probes_release_sessions(tmp_path, sap_config, mode):
    if os.getenv("SAP_SSO_SESSION_ORACLE") != "1":
        pytest.skip("Set SAP_SSO_SESSION_ORACLE=1 for local A4H session cleanup acceptance")
    from hana_oracle import oracle
    hana = oracle()
    user = os.getenv("SAP_SSO_EXPECTED_USER", sap_config["user"]).replace("'", "''")
    client = str(sap_config["client"]).replace("'", "''")
    def sessions():
        return {tuple(row) for row in hana.query(
            f"SELECT ID FROM {hana.table('SECURITY_CONTEXT')} "
            f"WHERE USERID = '{user}' AND CLIENT = '{client}' AND HAS_SUCCESSOR = 0")}
    if mode == "basic":
        profile = tmp_path / "basic.yaml"
        profile.write_text("connection:\n" + "".join(f"  {key}: {json.dumps(str(value))}\n" for key, value in sap_config.items()))
    else:
        profile = os.getenv("SAP_SNC_TEST_CONFIG")
        if not profile:
            pytest.skip("Set SAP_SNC_TEST_CONFIG for live SNC cleanup acceptance")
    before = sessions()
    for _ in range(3):
        result = run_doctor(tmp_path, ["--config", str(profile)])
        assert result.returncode == 0, "Live doctor failed during session-cleanup acceptance"
    assert not (sessions() - before), "Doctor left additional SAP HTTP security sessions"
    assert not (tmp_path / ".adt.creds").exists()


def test_doctor_is_discoverable_from_top_level_help(tmp_path):
    binary = str(Path(os.getenv("ERPL_ADT_BINARY", Path(__file__).parents[2] / "build/erpl-adt")).resolve())
    result = subprocess.run([binary, "--help"], cwd=tmp_path, capture_output=True, text=True, timeout=10)
    assert result.returncode == 0
    assert "doctor" in result.stdout.lower()


@pytest.mark.parametrize("verbosity", ["-v", "-vv"])
def test_doctor_rejects_raw_logging_before_network(tmp_path, mtls_peer, verbosity):
    port, cert, key, received, identity = mtls_peer
    identity.update(userName=SECRET, http_status=401)
    result = run_doctor(tmp_path, ["--host", "127.0.0.1", "--port", str(port), "--client", "040",
                                  "--https", "--auth", "x509", "--client-certificate", str(cert),
                                  "--client-key", str(key), "--ca-certificate", str(cert), verbosity])
    report = json.loads(result.stdout)
    assert not report["ok"]
    assert any(c["stage"] == "tracing" and c["status"] == "failed" for c in report["checks"])
    assert not received
    assert SECRET not in result.stdout + result.stderr


def test_doctor_rejects_yaml_wire_trace_before_network(tmp_path):
    profile = tmp_path / "trace.yaml"
    profile.write_text("connection:\n  host: 127.0.0.1\n  port: 1\n  password: test\ntracing:\n  rfc_wire: true\n")
    result = run_doctor(tmp_path, ["--config", str(profile)])
    report = json.loads(result.stdout)
    assert any(c["stage"] == "tracing" and c["status"] == "failed" for c in report["checks"])


def test_doctor_verified_tls_is_reported(tmp_path, mtls_peer):
    port, cert, key, _, _ = mtls_peer
    result = run_doctor(tmp_path, ["--host", "127.0.0.1", "--port", str(port), "--client", "040",
                                  "--https", "--auth", "x509", "--client-certificate", str(cert),
                                  "--client-key", str(key), "--ca-certificate", str(cert)])
    report = json.loads(result.stdout)
    assert report["ok"]
    assert any(c["stage"] == "tls" and c["status"] == "passed" for c in report["checks"])
    assert any(c["stage"] == "authentication_mode" and c["detail"] == "x509" for c in report["checks"])


def test_doctor_json_false_startup_failure_is_human_readable(tmp_path):
    result = run_doctor(tmp_path, ["--config", str(tmp_path / "missing.yaml"), "--json=false"], json_mode=False)
    assert result.returncode == 1
    assert result.stdout.startswith("failed configuration:")


@pytest.mark.parametrize("switch", ["WIRE", "INVOKE", "ABI", "STUBS"])
@pytest.mark.parametrize("value", ["", "0", "1"])
def test_doctor_rejects_inherited_native_tracing(tmp_path, switch, value):
    if os.name == "nt" and value == "":
        pytest.skip("Windows removes empty environment variables")
    result = run_doctor(tmp_path, ["--password", "test", "--port", "1"],
                        extra_env={"SAPRFC_TRACE_" + switch: value})
    report = json.loads(result.stdout)
    assert not report["ok"]
    assert report["checks"][0]["stage"] == "tracing"


def test_doctor_explicit_false_clears_inherited_trace(tmp_path):
    profile = tmp_path / "trace.yaml"
    profile.write_text("connection:\n  host: 127.0.0.1\n  port: 1\n  password: test\ntracing:\n  rfc_wire: false\n")
    result = run_doctor(tmp_path, ["--config", str(profile)], extra_env={"SAPRFC_TRACE_WIRE": "1"})
    report = json.loads(result.stdout)
    assert not any(c["stage"] == "tracing" for c in report["checks"])
    assert any(c["stage"] == "connection" and c["status"] == "failed" for c in report["checks"])


def test_live_doctor_rejected_credentials_are_actionable(tmp_path, sap_config):
    import uuid
    # Use a disposable, nonexistent identity so this test cannot lock a real user.
    flags = ["--host", str(sap_config["host"]), "--port", str(sap_config["port"]),
             "--client", str(sap_config["client"]), "--user", "E" + uuid.uuid4().hex[:11].upper(),
             "--password", SECRET]
    result = run_doctor(tmp_path, flags)
    report = json.loads(result.stdout)
    assert result.returncode == 1 and not report["ok"]
    assert any(c["stage"] == "authentication" and c["status"] == "failed" and c["next_action"] for c in report["checks"])
    assert SECRET not in result.stdout + result.stderr
    assert not (tmp_path / ".adt.creds").exists()


def test_doctor_fresh_directory_requires_basic_credentials(tmp_path):
    result = run_doctor(tmp_path, [])
    report = json.loads(result.stdout)
    assert result.returncode == 1 and not report["ok"]
    assert report["checks"][0]["stage"] == "configuration"
    assert report["checks"][0]["status"] == "failed"
    assert "password" in report["checks"][0]["next_action"].lower()


@pytest.mark.parametrize("entry", ["bare", "leading_config", "leading_json"])
def test_doctor_default_action_reaches_saved_destination(tmp_path, mtls_peer, entry):
    port, cert, key, received, _ = mtls_peer
    connection = {"host": "127.0.0.1", "port": port, "client": "040", "auth": "x509",
                  "use_https": True, "client_certificate": str(cert), "client_key": str(key), "ca_certificate": str(cert)}
    saved = tmp_path / ".adt.creds"
    saved.write_text(json.dumps(connection))
    profile = tmp_path / "sap.yaml"
    profile.write_text("connection:\n" + "".join(f"  {key}: {json.dumps(value)}\n" for key, value in connection.items()))
    binary = str(Path(os.getenv("ERPL_ADT_BINARY", Path(__file__).parents[2] / "build/erpl-adt")).resolve())
    command = [binary]
    if entry == "leading_config":
        command += ["--config", str(profile)]
    elif entry == "leading_json":
        command += ["--json"]
    command += ["doctor"]
    env = {k: v for k, v in os.environ.items() if not k.startswith(("SAP_", "ERPL_ADT_", "SAPRFC_TRACE_"))}
    env["DATAZOO_DISABLE_TELEMETRY"] = "1"
    before = saved.read_bytes()
    result = subprocess.run(command, cwd=tmp_path, env=env, capture_output=True, text=True, timeout=20)
    assert result.returncode == 0
    assert any("/discovery" in path for path, _, _ in received), "Bare doctor printed help without checking SAP"
    if entry == "leading_json":
        assert json.loads(result.stdout)["ok"]
    else:
        assert "passed discovery:" in result.stdout
    assert saved.read_bytes() == before


def test_doctor_early_disconnect_is_not_timeout(tmp_path):
    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):
            self.connection.shutdown(socket.SHUT_RDWR)
            self.connection.close()
        def log_message(self, *_):
            pass
    server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
    thread = threading.Thread(target=server.serve_forever, daemon=True)
    thread.start()
    try:
        result = run_doctor(tmp_path, ["--host", "127.0.0.1", "--port", str(server.server_port), "--password", "test"])
    finally:
        server.shutdown()
        server.server_close()
        thread.join()
    report = json.loads(result.stdout)
    assert result.returncode == 1
    assert any(c["stage"] == "connection" and c["status"] == "failed" for c in report["checks"])
    assert not any(c["stage"] == "timeout" for c in report["checks"])


def test_doctor_ca_without_https_is_configuration_error(tmp_path):
    result = run_doctor(tmp_path, ["--password", "test", "--ca-certificate", "ca.pem"])
    report = json.loads(result.stdout)
    assert not report["ok"]
    assert not any(c["stage"] == "session" and c["status"] == "passed" for c in report["checks"])
    failed = [c for c in report["checks"] if c["status"] == "failed"]
    assert failed[0]["stage"] == "configuration"
    assert "https" in failed[0]["next_action"].lower()


@pytest.mark.parametrize("help_arg", ["--help", "-h", "help"])
def test_doctor_help_shows_its_connection_flags(tmp_path, help_arg):
    result = run_doctor(tmp_path, [help_arg], json_mode=False)
    assert result.returncode == 0
    assert "--password-env" in result.stdout
    assert "--config" in result.stdout


def test_doctor_connection_timeout_advice_matches_cap(tmp_path):
    import shutil
    import sys
    if sys.platform != "linux" or not shutil.which("unshare") or not shutil.which("ip"):
        pytest.skip("Isolated blackhole peer requires Linux user/network namespaces and iproute2")
    binary = str(Path(os.getenv("ERPL_ADT_BINARY", Path(__file__).parents[2] / "build/erpl-adt")).resolve())
    # One second expires before ARP exhaustion would report an unreachable host.
    setup = 'ip link add doctor0 type veth peer name doctor1 && ip addr add 192.0.2.2/24 dev doctor0 && ip link set doctor0 up && ip link set doctor1 up && exec "$@"'
    env = {k: v for k, v in os.environ.items() if not k.startswith(("SAP_", "ERPL_ADT_", "SAPRFC_TRACE_"))}
    env["DATAZOO_DISABLE_TELEMETRY"] = "1"
    result = subprocess.run(["unshare", "--user", "--map-root-user", "--net", "sh", "-c", setup,
                             "sh", binary, "doctor", "--host", "192.0.2.1", "--port", "54321",
                             "--password", "test", "--timeout", "1", "--json"],
                            cwd=tmp_path, env=env, capture_output=True, text=True, timeout=15)
    if not result.stdout and ("Operation not permitted" in result.stderr or "not supported" in result.stderr or "Unknown device type" in result.stderr):
        pytest.skip("This host does not permit the isolated blackhole network fixture")
    report = json.loads(result.stdout)
    assert result.returncode == 1
    failed = [c for c in report["checks"] if c["status"] == "failed"]
    assert failed[0]["stage"] == "timeout"
    assert "connection" in failed[0]["detail"].lower()
    assert "--timeout" not in failed[0]["next_action"]
