"""Real-process SSO session lifecycle regressions against a local mTLS peer."""
import json
import os
from pathlib import Path
import queue
import shutil
import socket
import ssl
import subprocess
import tarfile
import threading
import time
import urllib.request
from http.cookies import SimpleCookie
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

import pytest


class McpPeer:
    """Bounded MCP requests with portable pipe readers and graceful cleanup."""

    def __init__(self, command, *, cwd, env):
        self.process = subprocess.Popen(command, cwd=cwd, env=env, stdin=subprocess.PIPE,
                                        stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                                        text=True, encoding="utf-8", errors="replace")
        self.responses = queue.Queue()
        self.errors = []

        def read_stdout():
            try:
                for line in self.process.stdout:
                    self.responses.put(line)
            finally:
                self.responses.put(None)

        def read_stderr():
            for line in self.process.stderr:
                self.errors.append(line)

        self.reader = threading.Thread(target=read_stdout, daemon=True)
        self.error_reader = threading.Thread(target=read_stderr, daemon=True)
        self.reader.start()
        self.error_reader.start()

    def request(self, message):
        try:
            self.process.stdin.write(json.dumps(message) + "\n")
            self.process.stdin.flush()
        except BrokenPipeError as error:
            raise AssertionError("MCP exited before accepting request: " + "".join(self.errors)) from error
        try:
            line = self.responses.get(timeout=15)
        except queue.Empty as error:
            raise AssertionError("MCP response timed out: " + "".join(self.errors)) from error
        assert line is not None, "MCP exited before replying: " + "".join(self.errors)
        response = json.loads(line)
        assert response.get("id") == message["id"], response
        return response

    def close(self):
        try:
            self.process.stdin.close()
        except BrokenPipeError:
            pass
        try:
            self.process.wait(timeout=10)
        except subprocess.TimeoutExpired:
            self.process.kill()
            self.process.wait(timeout=5)
        self.reader.join(timeout=5)
        self.error_reader.join(timeout=5)
        self.process.stdout.close()
        self.process.stderr.close()


@pytest.fixture
def lifecycle_peer(tmp_path):
    cert, key = tmp_path / "cert.pem", tmp_path / "key.pem"
    subprocess.run(["openssl", "req", "-x509", "-newkey", "rsa:2048", "-nodes", "-days", "1",
                    "-subj", "/CN=localhost", "-addext", "subjectAltName=IP:127.0.0.1",
                    "-keyout", str(key), "-out", str(cert)], check=True, capture_output=True)
    state = {"issued": [], "ended": [], "requests": [], "available": False,
             "user": "CERTUSER", "writes": []}
    discovery = (Path(__file__).parent.parent / "testdata/discovery_response.xml").read_bytes()

    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):
            self.respond()

        def do_POST(self):
            self.rfile.read(int(self.headers.get("Content-Length", 0)))
            self.respond()

        def do_PUT(self):
            body = self.rfile.read(int(self.headers.get("Content-Length", 0)))
            state["writes"].append((self.path, body.decode()))
            self.respond()

        def respond(self):
            cookie = self.headers.get("Cookie", "")
            state["requests"].append((self.command, self.path, cookie))
            if self.command == "POST" and "_action=LOCK" in self.path and self.headers.get("X-sap-adt-sessiontype") != "stateful":
                body = b"Stateful mode required for locking"
                self.send_response(400)
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)
                return
            next_status = state.pop("next_status", None)
            if state.get("fail_logoff") and "/logoff" in self.path:
                next_status = 503
            if not state["available"] or next_status:
                self.send_response(next_status or 503)
                self.send_header("Content-Length", "0")
                self.end_headers()
                return
            fresh = not cookie
            if fresh:
                state["issued"].append("session" + str(len(state["issued"]) + 1))
                cookie = "SAP_SESSIONID_A4H_040=" + state["issued"][-1]
            if "/logoff" in self.path:
                security_cookies = SimpleCookie(cookie)
                state["ended"].append(security_cookies["SAP_SESSIONID_A4H_040"].value)
                body = b""
            elif "/systeminformation" in self.path:
                body = json.dumps({"userName": state["user"], "client": "040"}).encode()
            elif self.command == "POST":
                body = (b'<asx:abap xmlns:asx="http://www.sap.com/abapxml"><asx:values>'
                        b'<DATA><LOCK_HANDLE>testlock</LOCK_HANDLE></DATA></asx:values></asx:abap>')
            else:
                body = discovery
            self.send_response(200)
            self.send_header("Content-Length", str(len(body)))
            if fresh:
                self.send_header("Set-Cookie", cookie + "; Path=/")
            if self.headers.get("X-sap-adt-sessiontype") == "stateful":
                self.send_header("Set-Cookie", "sap-contextid=context1; Path=/")
            self.send_header("x-csrf-token", "dummycsrf")
            self.end_headers()
            self.wfile.write(body)

        def log_message(self, *args):
            pass

    server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
    context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    context.load_cert_chain(cert, key)
    context.load_verify_locations(cert)
    context.verify_mode = ssl.CERT_REQUIRED
    server.socket = context.wrap_socket(server.socket, server_side=True)
    worker = threading.Thread(target=server.serve_forever, daemon=True)
    worker.start()
    binary = str(Path(os.getenv("ERPL_ADT_BINARY", Path(__file__).parents[2] / "build/erpl-adt")).resolve())
    env = {k: v for k, v in os.environ.items() if not k.startswith(("SAP_", "ERPL_ADT_"))}
    env["ERPL_ADT_TELEMETRY"] = "0"
    flags = ["--host", "127.0.0.1", "--port", str(server.server_port), "--client", "040",
             "--https", "--auth", "x509", "--client-certificate", str(cert), "--client-key", str(key),
             "--ca-certificate", str(cert), "--timeout", "1"]
    try:
        yield binary, flags, env, state
    finally:
        server.shutdown()
        server.server_close()
        worker.join(timeout=5)


def test_x509_existing_session_file_does_not_orphan_probe_logons(lifecycle_peer, tmp_path):
    binary, flags, env, state = lifecycle_peer
    state["available"] = True
    session = tmp_path / "session.json"
    commands = [["object", "lock", "/sap/bc/adt/oo/classes/ztest"]] + [["discover", "services"]] * 3
    for command in commands:
        result = subprocess.run([binary, *flags, "--session-file", str(session), *command],
                                cwd=tmp_path, env=env, capture_output=True, text=True, timeout=15)
        assert result.returncode == 0, result.stderr
    persisted = json.loads(session.read_text())["cookies"]["SAP_SESSIONID_A4H_040"]
    assert set(state["issued"]) - set(state["ended"]) == {persisted}, state


def test_x509_mcp_initializes_offline_and_recovers_when_backend_returns(lifecycle_peer, tmp_path):
    binary, flags, env, state = lifecycle_peer
    catalog = tmp_path / "catalog.duckdb"
    process = McpPeer([binary, *flags, "--catalog-db", str(catalog), "mcp"],
                      cwd=tmp_path, env=env)
    call = process.request

    try:
        initialized = call({"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {
            "protocolVersion": "2025-03-26", "capabilities": {},
            "clientInfo": {"name": "offline-recovery", "version": "1"}}})
        assert "result" in initialized
        assert not state["requests"], "Initialization must not contact SAP"
        failed = call({"jsonrpc": "2.0", "id": 2, "method": "tools/call",
                       "params": {"name": "adt_discover", "arguments": {}}})
        assert failed["result"]["isError"]
        requests_before_local = len(state["requests"])
        stats = {"name": "catalog_stats", "arguments": {}}
        absent = call({"jsonrpc": "2.0", "id": 19, "method": "tools/call", "params": stats})
        assert_no_catalog(absent["result"])
        assert not catalog.exists()
        create_catalog(catalog)
        local = call({"jsonrpc": "2.0", "id": 20, "method": "tools/call", "params": stats})
        assert not local["result"].get("isError"), local
        assert len(state["requests"]) == requests_before_local, "Local tools must not contact SAP"
        state["available"] = True
        recovered = call({"jsonrpc": "2.0", "id": 3, "method": "tools/call",
                          "params": {"name": "adt_discover", "arguments": {}}})
        assert not recovered["result"].get("isError"), recovered
        assert any("/discovery" in path for _, path, _ in state["requests"])
        identity_calls = sum("/systeminformation" in path for _, path, _ in state["requests"])
        again = call({"jsonrpc": "2.0", "id": 4, "method": "tools/call",
                      "params": {"name": "adt_discover", "arguments": {}}})
        assert not again["result"].get("isError"), again
        assert sum("/systeminformation" in path for _, path, _ in state["requests"]) == identity_calls

    finally:
        process.close()
    assert set(state["issued"]) == set(state["ended"]), state


def assert_no_catalog(result):
    assert result.get("isError"), result
    text = result["content"][0]["text"]
    assert "No catalog at" in text and "erpl-adt catalog sync" in text, text


def create_catalog(path):
    """What a first sync leaves behind: the checked-in fixture catalog."""
    archive = Path(__file__).parent.parent / "testdata/duckdb/catalog_v4_duckdb143.tar.gz"
    with tarfile.open(archive) as tar:
        with tar.extractfile("catalog_v4_duckdb143.duckdb") as source, open(path, "wb") as target:
            shutil.copyfileobj(source, target)


def test_http_mcp_starts_before_the_catalog_file_exists(tmp_path):
    binary = str(Path(os.getenv("ERPL_ADT_BINARY", Path(__file__).parents[2] / "build/erpl-adt")).resolve())
    env = {k: v for k, v in os.environ.items() if not k.startswith(("SAP_", "ERPL_ADT_"))}
    env["ERPL_ADT_TELEMETRY"] = "0"
    with socket.socket() as probe:
        probe.bind(("127.0.0.1", 0))
        port = probe.getsockname()[1]
    catalog = tmp_path / "catalog.duckdb"

    def stats():
        body = {"jsonrpc": "2.0", "id": 1, "method": "tools/call",
                "params": {"name": "catalog_stats", "arguments": {}}}
        request = urllib.request.Request(f"http://127.0.0.1:{port}/mcp", json.dumps(body).encode(),
                                         {"Content-Type": "application/json",
                                          "Accept": "application/json, text/event-stream"})
        opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))
        with opener.open(request, timeout=15) as response:
            return json.loads(response.read())["result"]

    log_path = tmp_path / "mcp.log"
    with open(log_path, "w") as log:
        process = subprocess.Popen(
            [binary, "mcp", "--http", "--mcp-port", str(port), "--catalog-db", str(catalog),
             "--tools", "catalog"], cwd=tmp_path, env=env, stdout=log, stderr=subprocess.STDOUT)
        try:
            deadline = time.monotonic() + 30
            while "listening on" not in log_path.read_text():
                assert process.poll() is None and time.monotonic() < deadline, log_path.read_text()
                time.sleep(0.1)
            assert_no_catalog(stats())
            assert not catalog.exists()
            create_catalog(catalog)
            found = stats()
            assert not found.get("isError"), found
        finally:
            process.terminate()
            process.wait(timeout=10)


def test_session_file_save_failure_is_reported_as_failure(lifecycle_peer, tmp_path):
    binary, flags, env, state = lifecycle_peer
    state["available"] = True
    result = subprocess.run([binary, *flags, "--session-file", str(tmp_path / "missing" / "session.json"),
                             "--json", "object", "lock", "/sap/bc/adt/oo/classes/ztest"],
                            cwd=tmp_path, env=env, capture_output=True, text=True, timeout=15)
    assert result.returncode != 0, result.stdout
    assert "error" in json.loads(result.stderr)
    assert not result.stdout.strip()


def test_snc_mcp_initializes_without_loading_credentials_or_connecting(tmp_path):
    binary = str(Path(os.getenv("ERPL_ADT_BINARY", Path(__file__).parents[2] / "build/erpl-adt")).resolve())
    env = {k: v for k, v in os.environ.items() if not k.startswith(("SAP_", "ERPL_ADT_"))}
    env["ERPL_ADT_TELEMETRY"] = "0"
    request = {"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {
        "protocolVersion": "2025-03-26", "capabilities": {},
        "clientInfo": {"name": "offline-snc", "version": "1"}}}
    result = subprocess.run([binary, "--auth", "snc", "--host", "127.0.0.1", "--sysnr", "00",
                             "--snc-library", str(tmp_path / "not-installed-yet.so"),
                             "--snc-partner", "p:CN=test", "--timeout", "1", "mcp"],
                            input=json.dumps(request) + "\n", cwd=tmp_path, env=env,
                            capture_output=True, text=True, timeout=10)
    if "RFC tunnel support is not enabled" in result.stderr:
        pytest.skip("Binary built without optional RFC support")
    assert result.returncode == 0, result.stderr
    assert json.loads(result.stdout)["id"] == 1


@pytest.mark.parametrize("fail_logoff", [False, True])
def test_x509_rejected_identity_preserves_cleanup_guidance(lifecycle_peer, tmp_path, fail_logoff):
    binary, flags, env, state = lifecycle_peer
    state.update(available=True, user="OTHER_USER", fail_logoff=fail_logoff)
    result = subprocess.run([binary, *flags, "--user", "EXPECTED_USER", "--json",
                             "discover", "services"],
                            cwd=tmp_path, env=env, capture_output=True, text=True, timeout=15)
    assert result.returncode == 1
    error = json.JSONDecoder().raw_decode(result.stderr.lstrip())[0]["error"]
    assert error["category"] == "authentication"
    hint = error["hint"]
    assert "CERTRULE" in hint
    assert ("could not be closed" in hint) == fail_logoff
    assert not any("/discovery" in path for _, path, _ in state["requests"])
    if not fail_logoff:
        assert len(state["ended"]) == 1
        assert state["issued"] == state["ended"]


def test_x509_expected_identity_failure_prevents_lock_mutation(lifecycle_peer, tmp_path):
    binary, flags, env, state = lifecycle_peer
    state["available"] = True
    state["user"] = "OTHER_USER"
    result = subprocess.run([binary, *flags, "--user", "EXPECTED_USER", "--json", "--session-file", str(tmp_path / "session.json"),
                             "object", "lock", "/sap/bc/adt/oo/classes/ztest"],
                            cwd=tmp_path, env=env, capture_output=True, text=True, timeout=15)
    assert result.returncode == 1, result.stderr
    error = json.loads(result.stderr)["error"]
    assert error["category"] == "authentication"
    assert not any(method != "GET" for method, _, _ in state["requests"])


@pytest.mark.parametrize("explicit_user", [True, False], ids=["expected-user", "first-mapped-user"])
@pytest.mark.parametrize("boundary", ["stateful-logoff", "terminal-recovery"])
@pytest.mark.parametrize("changed_user", [True, False], ids=["changed-user", "same-user"])
def test_x509_rechecks_expected_identity_after_stateful_logoff(lifecycle_peer, tmp_path, explicit_user, boundary, changed_user):
    binary, flags, env, state = lifecycle_peer
    state["available"] = True
    identity_flags = ["--user", "CERTUSER"] if explicit_user else []
    process = McpPeer([binary, *flags, *identity_flags, "mcp"], cwd=tmp_path, env=env)

    def call(sequence, tool, arguments):
        message = {"jsonrpc": "2.0", "id": sequence, "method": "tools/call",
                   "params": {"name": tool, "arguments": arguments}}
        return process.request(message)["result"]

    try:
        uri = "/sap/bc/adt/oo/classes/ztest"
        locked = call(1, "adt_lock", {"uri": uri})
        assert not locked.get("isError"), locked
        if boundary == "stateful-logoff":
            unlocked = call(2, "adt_unlock", {"uri": uri, "lock_handle": "testlock"})
            assert not unlocked.get("isError"), unlocked
            assert any("/logoff" in path for _, path, _ in state["requests"]), state
        else:
            state["next_status"] = 429
            failed = call(2, "adt_discover", {})
            assert failed.get("isError"), failed
        mutations_before = sum(method == "POST" for method, _, _ in state["requests"])
        identity_before = sum("/systeminformation" in path for _, path, _ in state["requests"])
        state["user"] = "OTHER_USER" if changed_user else "CERTUSER"
        result = call(3, "adt_lock", {"uri": uri})
        if changed_user:
            assert result.get("isError"), result
            assert "authentication" in json.dumps(result)
            assert sum(method == "POST" for method, _, _ in state["requests"]) == mutations_before
        else:
            assert not result.get("isError"), result
            assert sum(method == "POST" for method, _, _ in state["requests"]) == mutations_before + 1
        assert sum("/systeminformation" in path for _, path, _ in state["requests"]) > identity_before
    finally:
        process.close()



def test_source_write_save_failure_reports_that_source_was_already_written(lifecycle_peer, tmp_path):
    binary, flags, env, state = lifecycle_peer
    state["available"] = True
    source = "CLASS ztest DEFINITION PUBLIC. ENDCLASS."
    path = tmp_path / "source.abap"
    path.write_text(source)
    result = subprocess.run([binary, *flags, "--session-file", str(tmp_path / "missing" / "session.json"),
                             "--json", "source", "write", "/sap/bc/adt/oo/classes/ztest/source/main",
                             "--file", str(path), "--handle", "testlock"],
                            cwd=tmp_path, env=env, capture_output=True, text=True, timeout=15)
    assert len(state["writes"]) == 1
    assert state["writes"][0][1] == source
    assert result.returncode != 0
    error = json.loads(result.stderr)["error"]
    assert "source was already written" in error["message"].lower(), error
    assert not result.stdout.strip()


@pytest.mark.parametrize("attempt", ["lock-other", "write-other", "unlock-held"])
def test_transient_pem_refresh_failure_preserves_existing_mcp_lock(lifecycle_peer, tmp_path, attempt):
    binary, flags, env, state = lifecycle_peer
    state["available"] = True
    process = McpPeer([binary, *flags, "mcp"], cwd=tmp_path, env=env)
    key = tmp_path / "key.pem"
    unavailable_key = tmp_path / "key.temporarily-unavailable"
    original_uri = "/sap/bc/adt/oo/classes/zoriginal"
    other_uri = "/sap/bc/adt/oo/classes/zother"

    def call(sequence, tool, arguments):
        return process.request({"jsonrpc": "2.0", "id": sequence, "method": "tools/call",
                                "params": {"name": tool, "arguments": arguments}})["result"]

    try:
        locked = call(1, "adt_lock", {"uri": original_uri})
        assert not locked.get("isError"), locked
        original_logon = state["issued"][0]
        key.rename(unavailable_key)
        attempts = {
            "lock-other": ("adt_lock", {"uri": other_uri}),
            "write-other": ("adt_write_source", {"uri": other_uri + "/source/main", "source": "other source"}),
            "unlock-held": ("adt_unlock", {"uri": original_uri, "lock_handle": "testlock"}),
        }
        tool, arguments = attempts[attempt]
        blocked = call(2, tool, arguments)
        assert blocked.get("isError"), blocked
        assert not state["ended"], "A failed operation during PEM refresh must retain the existing lock"
        assert not state["writes"], "Blocked auto-write must not mutate the other object"
        unavailable_key.rename(key)
        written = call(3, "adt_write_source", {"uri": original_uri + "/source/main",
                                              "source": "original source", "lock_handle": "testlock"})
        assert not written.get("isError"), written
        writes = [(path, cookie) for method, path, cookie in state["requests"] if method == "PUT"]
        assert len(writes) == 1
        assert original_logon in writes[0][1]
        assert "sap-contextid=context1" in writes[0][1]
        unlocked = call(4, "adt_unlock", {"uri": original_uri, "lock_handle": "testlock"})
        assert not unlocked.get("isError"), unlocked
        assert state["ended"] == [original_logon]
    finally:
        if unavailable_key.exists():
            unavailable_key.rename(key)
        process.close()
    assert set(state["issued"]) == set(state["ended"]), state


@pytest.mark.parametrize("kind", ["object", "bw"])
def test_cli_lock_unlock_session_file_closes_logon(lifecycle_peer, tmp_path, kind):
    binary, flags, env, state = lifecycle_peer
    state["available"] = True
    session = tmp_path / "lock-session.json"
    uri = "/sap/bc/adt/oo/classes/ztest"
    commands = ([["object", "lock", uri], ["object", "unlock", uri, "--handle", "testlock"]]
                if kind == "object" else [["bw", "lock", "ADSO", "ZTEST"], ["bw", "unlock", "ADSO", "ZTEST"]])
    for _ in range(2):
        for command in commands:
            result = subprocess.run([binary, *flags, "--session-file", str(session), *command],
                                    cwd=tmp_path, env=env, capture_output=True, text=True, timeout=15)
            assert result.returncode == 0, result.stderr
        assert not session.exists()
        assert set(state["issued"]) == set(state["ended"]), state
