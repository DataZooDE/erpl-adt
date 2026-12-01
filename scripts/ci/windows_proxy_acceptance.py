#!/usr/bin/env python3
"""Real native WinHTTP/mTLS + CONNECT/PAC acceptance on an ephemeral Windows host.

uv run --no-project --with cryptography python scripts/ci/windows_proxy_acceptance.py --binary build/erpl-adt.exe
Temporarily imports an isolated CA/client certificate (LocalMachine Root on ephemeral
GitHub runners to avoid trust UI, otherwise CurrentUser Root; CurrentUser My) and
removes both in finally. Snapshots/restores current-user Windows proxy settings for system-mode tests. Use an ephemeral CI
runner; obtain permission before running on a personal workstation.
"""
from __future__ import annotations

import argparse
import base64
from contextlib import ExitStack
from datetime import datetime, timedelta, timezone
import http.server
import ipaddress
import json
import os
from pathlib import Path
import select
import socket
import socketserver
import ssl
import subprocess
import tempfile
import threading
import time
import uuid

from cryptography import x509
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import rsa
from cryptography.hazmat.primitives.serialization import pkcs12
from cryptography.x509.oid import ExtendedKeyUsageOID, NameOID

DISCOVERY = b'''<?xml version="1.0"?><app:service xmlns:app="http://www.w3.org/2007/app" xmlns:atom="http://www.w3.org/2005/Atom"><app:workspace><atom:title>Proxy acceptance</atom:title><app:collection href="/sap/bc/adt/oo/classes"><atom:title>Classes</atom:title></app:collection></app:workspace></app:service>'''


def powershell(script: str, *args: str) -> str:
    encoded = base64.b64encode(script.encode("utf-16-le")).decode()
    result = subprocess.run(["powershell.exe", "-NoProfile", "-NonInteractive", "-EncodedCommand", encoded, *args], text=True, capture_output=True, timeout=30)
    if result.returncode:
        raise RuntimeError("Certificate setup/cleanup failed: " + result.stderr)
    return result.stdout.strip()


def quote(value: str) -> str:
    return "'" + value.replace("'", "''") + "'"


def certificate(subject, issuer, public_key, signer, *, ca=False, client=False, server_ip=None):
    now = datetime.now(timezone.utc)
    builder = (x509.CertificateBuilder().subject_name(subject).issuer_name(issuer)
               .public_key(public_key).serial_number(x509.random_serial_number())
               .not_valid_before(now - timedelta(minutes=5)).not_valid_after(now + timedelta(hours=2))
               .add_extension(x509.BasicConstraints(ca=ca, path_length=0 if ca else None), critical=True))
    if not ca:
        builder = builder.add_extension(x509.ExtendedKeyUsage([ExtendedKeyUsageOID.CLIENT_AUTH if client else ExtendedKeyUsageOID.SERVER_AUTH]), critical=False)
        if not client:
            names = [x509.DNSName("localhost"), x509.DNSName("proxy-test.invalid"), x509.IPAddress(ipaddress.ip_address("127.0.0.1"))]
            if server_ip: names.append(x509.IPAddress(ipaddress.ip_address(server_ip)))
            builder = builder.add_extension(x509.SubjectAlternativeName(names), critical=False)
    return builder.sign(signer, hashes.SHA256())


class Server(socketserver.ThreadingMixIn, http.server.HTTPServer):
    daemon_threads = True


def serve(stack, server):
    worker = threading.Thread(target=server.serve_forever, daemon=True)
    worker.start()
    stack.callback(server.server_close)
    stack.callback(server.shutdown)
    return server.server_address[1]


def internet_settings(values=None):
    """Query/set current-user LAN configuration using the supported WinINet API."""
    import ctypes
    from ctypes import wintypes

    class Value(ctypes.Union):
        _fields_ = [("number", wintypes.DWORD), ("text", ctypes.c_void_p), ("time", wintypes.FILETIME)]
    class Option(ctypes.Structure):
        _fields_ = [("kind", wintypes.DWORD), ("value", Value)]
    class Options(ctypes.Structure):
        _fields_ = [("size", wintypes.DWORD), ("connection", wintypes.LPWSTR), ("count", wintypes.DWORD), ("error", wintypes.DWORD), ("options", ctypes.POINTER(Option))]
    api = ctypes.WinDLL("wininet", use_last_error=True)
    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel.GlobalFree.argtypes = [ctypes.c_void_p]
    kernel.GlobalFree.restype = ctypes.c_void_p
    api.InternetQueryOptionW.argtypes = [ctypes.c_void_p, wintypes.DWORD, ctypes.c_void_p, ctypes.POINTER(wintypes.DWORD)]
    api.InternetSetOptionW.argtypes = [ctypes.c_void_p, wintypes.DWORD, ctypes.c_void_p, wintypes.DWORD]
    options = (Option * 4)()
    buffers = []
    for index in range(4):
        options[index].kind = index + 1
        if values is not None:
            if index == 0:
                options[index].value.number = values[1]
            elif values.get(index + 1):
                buffer = ctypes.create_unicode_buffer(values[index + 1])
                buffers.append(buffer)
                options[index].value.text = ctypes.cast(buffer, ctypes.c_void_p)
    request = Options(ctypes.sizeof(Options), None, 4, 0, options)
    size = wintypes.DWORD(ctypes.sizeof(request))
    if values is None:
        if not api.InternetQueryOptionW(None, 75, ctypes.byref(request), ctypes.byref(size)):
            raise ctypes.WinError(ctypes.get_last_error())
        result = {1: options[0].value.number}
        for index in range(1, 4):
            pointer = options[index].value.text
            result[index + 1] = ctypes.wstring_at(pointer) if pointer else ""
            if pointer:
                kernel.GlobalFree(pointer)
        return result
    if not api.InternetSetOptionW(None, 75, ctypes.byref(request), size):
        raise ctypes.WinError(ctypes.get_last_error())
    for notification in (39, 37):
        if not api.InternetSetOptionW(None, notification, None, 0):
            raise ctypes.WinError(ctypes.get_last_error())
    return None


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--binary", required=True)
    parser.add_argument("--keep-going", action="store_true", help="Report all independent failures; the process still exits unsuccessfully")
    args = parser.parse_args()
    if os.name != "nt":
        raise SystemExit("Windows native transport acceptance requires Windows")
    if not __debug__:
        raise SystemExit("Acceptance assertions require Python without -O/PYTHONOPTIMIZE")
    binary = str(Path(args.binary).resolve())
    with tempfile.TemporaryDirectory(prefix="erpl-proxy-117-") as directory, ExitStack() as stack:
        root = Path(directory)
        suffix = uuid.uuid4().hex
        ca_key = rsa.generate_private_key(public_exponent=65537, key_size=2048)
        ca_name = x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, "ERPL proxy test CA " + suffix)])
        ca = certificate(ca_name, ca_name, ca_key.public_key(), ca_key, ca=True)
        client_key = rsa.generate_private_key(public_exponent=65537, key_size=2048)
        client_name = x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, "ERPL proxy client " + suffix)])
        client = certificate(client_name, ca_name, client_key.public_key(), ca_key, client=True)
        local_ip = socket.gethostbyname(socket.gethostname())
        assert not ipaddress.ip_address(local_ip).is_loopback, "native acceptance needs a non-loopback local interface"
        server_key = rsa.generate_private_key(public_exponent=65537, key_size=2048)
        server_cert = certificate(x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, "localhost")]), ca_name, server_key.public_key(), ca_key, server_ip=local_ip)
        (root / "ca.cer").write_bytes(ca.public_bytes(serialization.Encoding.DER))
        (root / "ca.pem").write_bytes(ca.public_bytes(serialization.Encoding.PEM))
        (root / "server.pem").write_bytes(server_cert.public_bytes(serialization.Encoding.PEM))
        (root / "server.key").write_bytes(server_key.private_bytes(serialization.Encoding.PEM, serialization.PrivateFormat.PKCS8, serialization.NoEncryption()))
        (root / "client.pfx").write_bytes(pkcs12.serialize_key_and_certificates(b"proxy-test", client_key, client, None, serialization.NoEncryption()))
        root_scope = "LocalMachine" if os.environ.get("GITHUB_ACTIONS") == "true" else "CurrentUser"
        ca_thumb = ca.fingerprint(hashes.SHA1()).hex().upper()
        thumb = client.fingerprint(hashes.SHA1()).hex().upper()
        # Register cleanup before setup, including partially successful imports.
        stack.callback(powershell, f"$ErrorActionPreference='Stop'; $client='Cert:\\CurrentUser\\My\\{thumb}'; $ca='Cert:\\{root_scope}\\Root\\{ca_thumb}'; if(Test-Path $client) {{ Remove-Item $client -Force -DeleteKey }}; if(Test-Path $ca) {{ Remove-Item $ca -Force }}")
        powershell(f"$ErrorActionPreference='Stop'; Import-Certificate -FilePath {quote(str(root/'ca.cer'))} -CertStoreLocation Cert:\\{root_scope}\\Root | Out-Null; Import-PfxCertificate -FilePath {quote(str(root/'client.pfx'))} -CertStoreLocation Cert:\\CurrentUser\\My | Out-Null")
        origin_requests = []
        origin_connections = []
        proxy_upstreams = []
        connect_requests = []
        pac_requests = []
        state = {"pac": "", "auth": False, "fail": 0, "origin_status": 0, "origin_basic": False, "integrated_proxy": False}
        violations = []

        def check_handler(condition, message):
            if not condition:
                violations.append(message)
                raise AssertionError(message)

        class Origin(http.server.BaseHTTPRequestHandler):
            def log_message(self, *_): pass
            def do_GET(self):
                check_handler(self.connection.getpeercert(), "TLS client certificate missing")
                check_handler(not self.headers.get("Proxy-Authorization"), "proxy credentials leaked to origin")
                check_handler(not self.headers.get("Authorization"), "ambient credentials leaked to origin")
                origin_requests.append(self.path)
                if state["origin_status"]:
                    self.send_response(state["origin_status"])
                    if state["origin_basic"]:
                        self.send_header("Proxy-Authenticate" if state["origin_status"] == 407 else "WWW-Authenticate", 'Basic realm="origin"')
                    else:
                        self.send_header("WWW-Authenticate", "Negotiate")
                        self.send_header("WWW-Authenticate", "NTLM")
                    self.send_header("Content-Length", "0")
                    self.end_headers()
                    return
                if self.path.startswith("/sap/bc/adt/core/http/systeminformation"):
                    body = b'{"userName":"DEVELOPER","client":"001"}'
                    content_type = "application/json"
                elif "/source/main" in self.path:
                    body = b"CLASS zcl_proxy_fixture DEFINITION PUBLIC. ENDCLASS."
                    content_type = "text/plain"
                else:
                    body = DISCOVERY
                    content_type = "application/atomsvc+xml"
                self.send_response(200)
                self.send_header("Content-Type", content_type)
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)

        context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        context.load_cert_chain(str(root/"server.pem"), str(root/"server.key"))
        context.load_verify_locations(str(root/"ca.pem"))
        context.verify_mode = ssl.CERT_REQUIRED
        class TlsServer(Server):
            def get_request(self):
                client_socket, address = super().get_request()
                # Count before TLS: an illicit direct fallback can fail certificate
                # verification without ever reaching an HTTP handler.
                origin_connections.append(address)
                try:
                    return context.wrap_socket(client_socket, server_side=True), address
                except BaseException:
                    client_socket.close()
                    raise

        origin_port = serve(stack, TlsServer(("0.0.0.0", 0), Origin))

        class Proxy(http.server.BaseHTTPRequestHandler):
            def log_message(self, *_): pass
            def do_CONNECT(self):
                connect_requests.append(dict(self.headers))
                check_handler(self.path in (f"proxy-test.invalid:{origin_port}", f"{local_ip}:{origin_port}"), "Unexpected CONNECT destination")
                check_handler(not self.headers.get("Authorization"), "origin credentials on CONNECT")
                check_handler(not self.headers.get("Proxy-Authorization", "").startswith(("NTLM ", "Negotiate ")), "ambient credentials leaked to proxy")
                if state["integrated_proxy"]:
                    self.send_response(407)
                    self.send_header("Proxy-Authenticate", "Negotiate")
                    self.send_header("Proxy-Authenticate", "NTLM")
                    self.send_header("Content-Length", "0")
                    self.end_headers()
                    return
                if state["fail"]:
                    self.send_error(state["fail"])
                    return
                if state["auth"] and self.headers.get("Proxy-Authorization") != "Basic " + base64.b64encode(b"proxy-user:proxy-secret").decode():
                    self.send_response(407)
                    self.send_header("Proxy-Authenticate", 'Basic realm="proxy-test"')
                    self.send_header("Content-Length", "0")
                    self.end_headers()
                    return
                with socket.create_connection(("127.0.0.1", origin_port), timeout=5) as upstream:
                    proxy_upstreams.append(True)
                    self.send_response(200)
                    self.end_headers()
                    sockets = [self.connection, upstream]
                    while True:
                        readable, _, _ = select.select(sockets, [], [], 10)
                        if not readable: return
                        for source in readable:
                            data = source.recv(65536)
                            if not data: return
                            (upstream if source is self.connection else self.connection).sendall(data)

        proxy_port = serve(stack, Server(("127.0.0.1", 0), Proxy))

        class Pac(http.server.BaseHTTPRequestHandler):
            def log_message(self, *_): pass
            def do_GET(self):
                pac_requests.append(dict(self.headers))
                check_handler(not self.headers.get("Authorization"), "PAC received credentials")
                if self.path.startswith("/auth"):
                    self.send_response(401)
                    self.send_header("WWW-Authenticate", "Negotiate")
                    self.send_header("Content-Length", "0")
                    self.end_headers()
                    return
                if self.path.startswith("/stall"):
                    time.sleep(40)
                    return
                body = state["pac"].encode()
                self.send_response(200)
                self.send_header("Content-Type", "application/x-ns-proxy-autoconfig")
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)
        pac_port = serve(stack, Server(("127.0.0.1", 0), Pac))
        environment = {k:v for k,v in os.environ.items() if not k.startswith(("SAP_", "ERPL_ADT_"))}
        environment["USERPROFILE"] = str(root)
        environment["HOME"] = str(root)
        environment["DATAZOO_DISABLE_TELEMETRY"] = "1"
        environment["TEST_PROXY_PASSWORD"] = "proxy-secret"
        cases = []
        failures = []

        def run_case(name, proxy, *, success=True, routed=True, contains=None, mcp=False, insecure=False, host="proxy-test.invalid", no_connect=False, attempted=False, origin_failure=False):
            config = {"host": host, "port": origin_port, "client": "001", "auth": "x509", "https": True, "client_certificate_thumbprint": thumb, **proxy}
            path = root / "config.yaml"
            # JSON scalar syntax is also valid YAML; no dependency on a YAML package.
            path.write_text("connection:\n" + "".join(f"  {k}: {json.dumps(v)}\n" for k,v in config.items()), encoding="utf-8")
            before_proxy, before_origin = len(connect_requests), len(origin_requests)
            before_connections, before_upstreams = len(origin_connections), len(proxy_upstreams)
            command = [binary, "-v", "--config", str(path)] + (["--insecure"] if insecure else [])
            if mcp:
                messages = [{"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {"protocolVersion": "2024-11-05", "capabilities": {}, "clientInfo": {"name": "proxy-test", "version": "1"}}},
                            {"jsonrpc": "2.0", "method": "notifications/initialized"},
                            {"jsonrpc": "2.0", "id": 2, "method": "tools/call", "params": {"name": "adt_discover", "arguments": {}}},
                            {"jsonrpc": "2.0", "id": 3, "method": "tools/call", "params": {"name": "adt_read_source", "arguments": {"uri": "/sap/bc/adt/oo/classes/zcl_proxy_fixture/source/main"}}}]
                result = subprocess.run(command + ["mcp"], input="".join(json.dumps(message) + "\n" for message in messages), cwd=root, env=environment, text=True, capture_output=True, timeout=45)
                replies = {message.get("id"): message for line in result.stdout.splitlines() if line.strip() for message in [json.loads(line)]}
                for request_id in (2, 3):
                    assert request_id in replies, name + ": MCP reply missing"
                    assert "error" not in replies[request_id] and not replies[request_id].get("result", {}).get("isError"), name + ": MCP error " + str(replies[request_id])
                assert "zcl_proxy_fixture" in json.dumps(replies[3]), "MCP did not read source"
            else:
                result = subprocess.run(command + ["--json=true", "discover", "services"], cwd=root, env=environment, text=True, capture_output=True, timeout=45)
            assert not violations, name + ": fixture violations: " + "; ".join(violations)
            output = result.stdout + result.stderr
            for secret in ("proxy-secret", "wrong-secret", base64.b64encode(b"proxy-user:proxy-secret").decode(), base64.b64encode(b"proxy-user:wrong-secret").decode()):
                assert secret not in output, name + ": secret in diagnostic"
            assert (result.returncode == 0) == success, name + ": " + output
            if contains:
                expected = (contains,) if isinstance(contains, str) else contains
                assert any(text.lower() in output.lower() for text in expected), name + ": " + output
            if success:
                assert len(origin_requests) > before_origin, name + ": origin not reached"
                assert (len(connect_requests) > before_proxy) == routed, name + ": incorrect route; CONNECT delta=" + str(len(connect_requests) - before_proxy) + "; origin delta=" + str(len(origin_requests) - before_origin) + "; " + output
            elif origin_failure:
                assert len(origin_requests) > before_origin, name + ": expected origin response not reached"
                assert "SAP was not reached" not in output and "SAP authentication was not reached" not in output, name + ": origin error mislabeled as CONNECT"
            else:
                assert len(origin_requests) == before_origin, name + ": failed route fell back to direct"
                assert len(origin_connections) - before_connections == len(proxy_upstreams) - before_upstreams, name + ": direct TCP fallback attempted"
            if attempted: assert len(connect_requests) > before_proxy, name + ": proxy was never attempted"
            if no_connect: assert len(connect_requests) == before_proxy, name + ": unexpected CONNECT"
            cases.append(name)
            print("PASS", name, flush=True)

        def run(name, proxy, **options):
            try:
                run_case(name, proxy, **options)
            except (AssertionError, subprocess.TimeoutExpired) as error:
                if not args.keep_going:
                    raise
                failures.append(name + ": " + str(error))
                print("FAIL", failures[-1], flush=True)

        explicit = {"proxy_mode": "explicit", "proxy_url": f"http://127.0.0.1:{proxy_port}"}
        run("native mTLS direct baseline", {"proxy_mode": "direct"}, routed=False, host="localhost")
        run("native mTLS LAN direct baseline", {"proxy_mode": "direct"}, routed=False, host=local_ip)
        for loopback_host in ("localhost", "127.0.0.1", "localhost.", "127.1", "2130706433", "0177.0.0.1"):
            run("native proxy loopback fails closed " + loopback_host, explicit, host=loopback_host, success=False, contains="loopback", no_connect=True)
        run("native IPv6 literal rejected before routing", explicit, host="::1", success=False, contains="WinHttpConnect failed (Windows error 12005)", no_connect=True)
        run("native mTLS explicit CONNECT", explicit)
        run("explicit bypass", {**explicit, "proxy_bypass": "localhost"}, routed=False, host="localhost")
        run("insecure proxy rejected", explicit, insecure=True, success=False, contains="TLS verification")
        run("insecure bypass remains direct", {**explicit, "proxy_bypass": "localhost"}, routed=False, insecure=True, host="localhost")
        for denied_status in (403, 502):
            state["fail"] = denied_status
            run(f"CONNECT {denied_status} remains a proxy failure", explicit, success=False, contains=f"HTTP proxy rejected CONNECT (HTTP {denied_status})", host=local_ip, attempted=True)
        state["fail"] = 0
        state["auth"] = True
        run("proxy 407 diagnostic", explicit, success=False, contains="407")
        run("proxy credentials isolated", {**explicit, "proxy_user": "proxy-user", "proxy_password_env": "TEST_PROXY_PASSWORD"})
        authenticated = {**explicit, "proxy_user": "proxy-user", "proxy_password_env": "TEST_PROXY_PASSWORD"}
        environment["TEST_PROXY_PASSWORD"] = "wrong-secret"
        run("wrong proxy credentials stay proxy 407", authenticated, success=False, contains="407", attempted=True)
        environment["TEST_PROXY_PASSWORD"] = "proxy-secret"
        state["integrated_proxy"] = True
        run("integrated proxy credentials are never automatic", authenticated, success=False, contains="407", attempted=True)
        state["integrated_proxy"] = False
        for origin_status in (401, 403, 407):
            state["origin_status"] = origin_status
            run(f"origin {origin_status} stays an origin failure", authenticated, success=False, contains=str(origin_status), attempted=True, origin_failure=True)
        state["origin_basic"] = True
        for origin_status in (401, 407):
            state["origin_status"] = origin_status
            run(f"origin Basic {origin_status} never receives proxy credentials", authenticated, success=False, contains=str(origin_status), attempted=True, origin_failure=True)
        state["origin_basic"] = False
        state["origin_status"] = 0
        state["auth"] = False
        state["pac"] = f'function FindProxyForURL(url, host) {{ return "PROXY 127.0.0.1:{proxy_port}; DIRECT"; }}'
        pac = {"proxy_mode": "pac", "proxy_pac_url": f"http://127.0.0.1:{pac_port}/proxy.pac?run={suffix}"}
        run("PAC credentials rejected", {**pac, "proxy_user": "proxy-user", "proxy_password_env": "TEST_PROXY_PASSWORD"}, success=False, contains="explicit", no_connect=True)
        run("system credentials rejected", {"proxy_mode": "system", "proxy_user": "proxy-user", "proxy_password_env": "TEST_PROXY_PASSWORD"}, success=False, contains="explicit", no_connect=True)
        run("PAC native mTLS CONNECT", pac)
        run("PAC loopback fails closed", pac, host="localhost", success=False, contains="loopback", no_connect=True)
        state["pac"] = f'function FindProxyForURL(url, host) {{ if (url !== "https://proxy-test.invalid:{origin_port}/") return "PROXY 127.0.0.1:1"; return "PROXY 127.0.0.1:{proxy_port}"; }}'
        privacy_pac = {**pac, "proxy_pac_url": pac["proxy_pac_url"] + "-privacy"}
        before_pac = len(pac_requests)
        run("PAC origin privacy and cached MCP route", privacy_pac, mcp=True)
        assert len(pac_requests) - before_pac == 1, "PAC fetched repeatedly for one MCP transport"
        state["pac"] = f'function FindProxyForURL(url, host) {{ return "PROXY 127.0.0.1:{proxy_port}; DIRECT"; }}'
        previous_settings = internet_settings()
        stack.callback(internet_settings, previous_settings)
        internet_settings({1: 3, 2: f"127.0.0.1:{proxy_port}", 3: "", 4: ""})
        run("system static proxy", {"proxy_mode": "system"})
        run("system loopback fails closed", {"proxy_mode": "system"}, host="localhost", success=False, contains="loopback", no_connect=True)
        internet_settings({1: 11, 2: f"127.0.0.1:{proxy_port}", 3: "", 4: ""})
        run("system manual proxy precedes autodetect", {"proxy_mode": "system"})
        internet_settings({1: 3, 2: f"127.0.0.1:{proxy_port}", 3: "localhost", 4: ""})
        run("system proxy bypass", {"proxy_mode": "system"}, routed=False, host="localhost")
        internet_settings({1: 5, 2: "", 3: "", 4: pac["proxy_pac_url"]})
        run("system PAC proxy", {"proxy_mode": "system"})
        internet_settings(previous_settings)
        state["fail"] = 502
        run("PAC does not fall back DIRECT", pac, success=False, host=local_ip, attempted=True)
        state["fail"] = 0
        state["pac"] = 'function FindProxyForURL(url, host) { return "DIRECT"; }'
        run("PAC explicit DIRECT", {**pac, "proxy_pac_url": pac["proxy_pac_url"] + "-direct"}, routed=False, host=local_ip)
        state["pac"] = "invalid javascript {"
        run("PAC syntax error fails closed", {**pac, "proxy_pac_url": pac["proxy_pac_url"] + "-bad"}, success=False, contains="PAC")
        run("PAC authentication refused", {**pac, "proxy_pac_url": f"http://127.0.0.1:{pac_port}/auth"}, success=False, contains="PAC")
        started = time.monotonic()
        # The resolver may report WinHTTP 12167 just before our timeout fires;
        # both must fail closed within the bound, without reaching the origin.
        run("PAC fetch timeout bounded", {**pac, "proxy_pac_url": f"http://127.0.0.1:{pac_port}/stall"}, success=False, contains=("PAC resolution timed out", "Windows PAC resolution failed (Windows error 12167)"), no_connect=True)
        assert time.monotonic() - started < 45, "PAC timeout exceeded configured connect timeout"
        # Removing only this temporary CA proves that proxy/PAC does not bypass TLS trust.
        powershell(f"Remove-Item 'Cert:\\{root_scope}\\Root\\{ca_thumb}' -Force")
        run("proxied TLS rejects untrusted CA", explicit, success=False, host=local_ip, attempted=True)
        assert pac_requests, "PAC was never fetched"
        if failures:
            raise AssertionError("Native acceptance failures: " + "\n".join(failures))
        print(json.dumps({"passed": True, "cases": cases, "origin_requests": len(origin_requests), "connect_requests": len(connect_requests), "pac_requests": len(pac_requests)}))


if __name__ == "__main__":
    main()
