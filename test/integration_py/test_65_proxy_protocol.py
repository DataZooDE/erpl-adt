"""Actual CLI and MCP over CONNECT/TLS, separate from live SAP acceptance."""
import base64
from contextlib import contextmanager
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
import os
from pathlib import Path
import ssl
import subprocess
import threading

import pytest
from proxy_peer import connect_proxy, RecordedHeaders
from test_54_sso_protocol import mtls_peer  # noqa: F401


@contextmanager
def origin(cert, key):
    received = []
    discovery = (Path(__file__).parents[1] / 'testdata/discovery_response.xml').read_bytes()
    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):
            received.append(RecordedHeaders(self.headers.items()))
            self.send_response(200)
            self.send_header('Content-Length', str(len(discovery)))
            self.end_headers()
            self.wfile.write(discovery)
        def log_message(self, *_):
            pass
    server = ThreadingHTTPServer(('127.0.0.1', 0), Handler)
    context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    context.load_cert_chain(cert, key)
    server.socket = context.wrap_socket(server.socket, server_side=True)
    worker = threading.Thread(target=server.serve_forever, daemon=True)
    worker.start()
    try:
        yield server.server_port, received
    finally:
        server.shutdown()
        server.server_close()
        worker.join(timeout=5)


def invoke(tmp_path, connection, *, mcp=False, extra_env=None, config_first=False):
    config = tmp_path / 'proxy.json'
    config.write_text(json.dumps({'connection': connection}))
    binary = str(Path(os.environ.get('ERPL_ADT_BINARY', Path(__file__).parents[2] / 'build/erpl-adt')).resolve())
    env = {k: v for k, v in os.environ.items() if not k.startswith(('SAP_', 'ERPL_ADT_'))}
    env.update(DATAZOO_DISABLE_TELEMETRY='1', TEST_PROXY_PASSWORD='proxy-only-secret', TEST_SAP_PASSWORD='sap-only-secret')
    env.update(extra_env or {})
    requests = [ {'jsonrpc': '2.0', 'id': 1, 'method': 'tools/call', 'params': {'name': 'adt_discover', 'arguments': {}}} ]
    command = ['mcp'] if mcp else ['discover', 'services', '--json']
    config_flags = ['--config', str(config), '--timeout', '2']
    arguments = config_flags + command if config_first else command + config_flags
    return subprocess.run([binary, *arguments],
        input=''.join(json.dumps(r)+'\n' for r in requests) if mcp else None,
        cwd=tmp_path, env=env, text=True, capture_output=True, timeout=15)


def connection(port, cert, proxy_port):
    return {'host': '127.0.0.1', 'port': port, 'https': True, 'client': '001', 'auth': 'basic',
            'user': 'SAPUSER', 'password_env': 'TEST_SAP_PASSWORD', 'ca_certificate': str(cert),
            'proxy_mode': 'explicit', 'proxy_url': f'http://127.0.0.1:{proxy_port}'}


@pytest.mark.parametrize('mcp', [False, True])
def test_connect_scopes_sap_and_proxy_credentials(mtls_peer, tmp_path, mcp):
    _, cert, key, _, _ = mtls_peer
    expected = 'Basic ' + base64.b64encode(b'proxy-user:proxy-only-secret').decode()
    with origin(cert, key) as (port, received), connect_proxy(expected_authorization=expected) as (proxy_port, connects):
        settings = connection(port, cert, proxy_port)
        settings.update(proxy_user='proxy-user', proxy_password_env='TEST_PROXY_PASSWORD')
        result = invoke(tmp_path, settings, mcp=mcp)
        assert result.returncode == 0, result.stdout + result.stderr
        if mcp:
            reply = json.loads(result.stdout.splitlines()[0])
            assert not reply.get('error') and not reply['result'].get('isError'), reply
        assert connects, 'Must actually use the configured proxy'
        assert received, 'Origin must receive the authenticated TLS request'
        for method, _, headers in connects:
            assert method == 'CONNECT'
            assert 'authorization' not in headers and 'cookie' not in headers and 'sap-client' not in headers
            assert headers.get('proxy-authorization') == expected
            assert headers.count('proxy-authorization') == 1
            assert headers.count('authorization') == 0
        for headers in received:
            lowered = {k.lower(): v for k, v in headers.items()}
            assert lowered.get('authorization') == 'Basic ' + base64.b64encode(b'SAPUSER:sap-only-secret').decode()
            assert 'proxy-authorization' not in lowered
            assert headers.count('authorization') == 1
            assert headers.count('proxy-authorization') == 0
            assert not any(k.startswith('x-erpl-private') for k in lowered)
        assert 'proxy-only-secret' not in result.stdout + result.stderr
        assert 'sap-only-secret' not in result.stdout + result.stderr


def test_leading_config_preserves_proxy_route(mtls_peer, tmp_path):
    _, cert, key, _, _ = mtls_peer
    with origin(cert, key) as (port, received), connect_proxy() as (proxy_port, connects):
        result = invoke(tmp_path, connection(port, cert, proxy_port), config_first=True)
        assert result.returncode == 0, result.stdout + result.stderr
        assert connects and received


@pytest.mark.parametrize('status', [407, 502, 302])
def test_proxy_rejection_never_falls_back_to_reachable_origin(mtls_peer, tmp_path, status):
    _, cert, key, _, _ = mtls_peer
    with origin(cert, key) as (port, received), connect_proxy(status=status) as (proxy_port, connects):
        result = invoke(tmp_path, connection(port, cert, proxy_port))
        assert result.returncode != 0
        assert connects and not received
        assert 'proxy' in result.stderr.lower()
        if status == 407:
            assert '407' in result.stderr and 'SAP authentication' not in result.stderr


def test_explicit_bypass_reaches_origin_without_proxy(mtls_peer, tmp_path):
    _, cert, key, _, _ = mtls_peer
    with origin(cert, key) as (port, received), connect_proxy(status=502) as (proxy_port, connects):
        settings = connection(port, cert, proxy_port)
        settings['proxy_bypass'] = '127.0.0.1'
        result = invoke(tmp_path, settings)
        assert result.returncode == 0, result.stderr
        assert received and not connects


def test_connect_preserves_certificate_validation(mtls_peer, tmp_path):
    _, cert, key, _, _ = mtls_peer
    with origin(cert, key) as (port, received), connect_proxy() as (proxy_port, connects):
        settings = connection(port, cert, proxy_port)
        del settings['ca_certificate']
        result = invoke(tmp_path, settings)
        assert result.returncode != 0
        assert connects and not received


def test_connect_preserves_mtls_identity(mtls_peer, tmp_path):
    port, cert, key, received, _ = mtls_peer
    with connect_proxy() as (proxy_port, connects):
        settings = connection(port, cert, proxy_port)
        settings.update(auth='x509', client='040', client_certificate=str(cert), client_key=str(key))
        settings.pop('user'); settings.pop('password_env')
        result = invoke(tmp_path, settings)
        assert result.returncode == 0, result.stderr
        assert connects and received
        for _, headers, identity in received:
            assert identity
            assert not any(k.lower() in ('authorization', 'proxy-authorization') for k in headers)


@pytest.mark.parametrize('behavior', ['close', 'hang'])
def test_incomplete_connect_is_a_proxy_failure(mtls_peer, tmp_path, behavior):
    _, cert, key, _, _ = mtls_peer
    with origin(cert, key) as (port, received), connect_proxy(status=behavior) as (proxy_port, connects):
        result = invoke(tmp_path, connection(port, cert, proxy_port))
        assert result.returncode != 0
        assert connects and not received
        error = json.loads(result.stderr)['error']
        assert 'proxy' in error['message'].lower()
        assert 'Work already' not in json.dumps(error)


def test_negotiate_proxy_reports_unsupported_authentication(mtls_peer, tmp_path):
    _, cert, key, _, _ = mtls_peer
    with origin(cert, key) as (port, received), connect_proxy(status=407, challenge='Negotiate') as (proxy_port, connects):
        result = invoke(tmp_path, connection(port, cert, proxy_port))
        assert result.returncode != 0
        assert connects and not received
        error = json.loads(result.stderr)['error']
        assert 'Negotiate' in json.dumps(error) and 'not supported' in json.dumps(error)


@pytest.mark.parametrize('credentials', [False, True])
@pytest.mark.parametrize('challenge', ['Negotiate\r\nProxy-Authenticate: Basic realm="test"', 'Basic realm="test"\r\nProxy-Authenticate: Negotiate'])
def test_mixed_proxy_challenges_prefer_supported_basic(mtls_peer, tmp_path, credentials, challenge):
    _, cert, key, _, _ = mtls_peer
    with origin(cert, key) as (port, received), connect_proxy(status=407, challenge=challenge) as (proxy_port, connects):
        settings = connection(port, cert, proxy_port)
        if credentials:
            settings.update(proxy_user='proxy-user', proxy_password_env='TEST_PROXY_PASSWORD')
        result = invoke(tmp_path, settings)
        assert result.returncode != 0 and connects and not received
        assert 'not supported' not in result.stderr
        assert ('rejected the configured' if credentials else 'Configure proxy_user') in result.stderr


def test_proxy_rejects_insecure_destination_tls(mtls_peer, tmp_path):
    _, cert, key, _, _ = mtls_peer
    with origin(cert, key) as (port, received), connect_proxy() as (proxy_port, connects):
        settings = connection(port, cert, proxy_port)
        settings['insecure'] = True
        result = invoke(tmp_path, settings)
        assert result.returncode != 0
        assert not connects and not received
        assert 'verif' in result.stderr.lower()
