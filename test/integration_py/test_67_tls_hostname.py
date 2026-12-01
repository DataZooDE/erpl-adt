"""CLI/MCP certificate identity checks over real TLS, without SAP or DNS edits."""
import json
import subprocess

import pytest
from proxy_peer import connect_proxy
from test_65_proxy_protocol import origin, invoke, connection


@pytest.mark.parametrize('mcp', [False, True])
@pytest.mark.parametrize('host,common_name,san,trusted,accepted', [
    ('sap.example.test', 'unrelated.example.test', 'DNS:SaP.Example.Test', True, True),
    ('SAP.EXAMPLE.TEST', 'unrelated.example.test', 'DNS:sap.example.test', True, True),
    ('sap.example.test', 'sap.example.test', 'DNS:other.example.test', True, False),
    ('sap.example.test', 'sap.example.test', 'DNS:sap.example.test', False, False),
    ('127.0.0.1', 'unrelated.example.test', 'IP:127.0.0.1', True, True),
    ('[::1]', 'unrelated.example.test', 'IP:::1', True, True),
    ('[::1]', '::1', 'DNS:localhost', True, False),
    ('127.0.0.1', '127.0.0.1', 'DNS:127.0.0.1', True, False),
    ('sap.example.test', 'unrelated.example.test', 'DNS:*.example.test', True, True),
    ('sap.example.test', 'unrelated.example.test', 'DNS:s*.example.test', True, False),
    ('a.b.example.test', 'unrelated.example.test', 'DNS:*.example.test', True, False),
    ('sap.example.test', 'SaP.Example.Test', None, True, True),
    ('127.0.0.1', '127.0.0.1', None, True, False),
])
def test_tls_hostname_identity(tmp_path, mcp, host, common_name, san, trusted, accepted):
    cert, key = tmp_path / 'server.pem', tmp_path / 'server.key'
    subprocess.run(['openssl', 'req', '-x509', '-newkey', 'rsa:2048', '-nodes', '-days', '1',
        '-subj', '/CN='+common_name, *(['-addext', 'subjectAltName='+san] if san else []),
        '-keyout', str(key), '-out', str(cert)], check=True, capture_output=True)
    with origin(cert, key) as (port, received), connect_proxy(
            allowed_authority=f'{host}:{port}', upstream=('127.0.0.1', port)) as (proxy_port, connects):
        settings = connection(port, cert, proxy_port)
        settings['host'] = host
        if not trusted:
            del settings['ca_certificate']
        result = invoke(tmp_path, settings, mcp=mcp)
        if mcp:
            reply = json.loads(result.stdout.splitlines()[0])
            success = result.returncode == 0 and 'result' in reply and not reply['result'].get('isError')
        else:
            success = result.returncode == 0
        assert connects, 'The exact configured CONNECT authority must reach the proxy'
        assert all(method == 'CONNECT' and target == f'{host}:{port}' for method, target, _ in connects)
        assert success == accepted, result.stdout + result.stderr
        assert bool(received) == accepted, 'Rejected TLS identity must prevent origin HTTP requests'
        if accepted:
            assert 'services' in result.stdout.lower(), 'Discovery must be parsed, not merely return exit zero'
        else:
            reason = 'self-signed certificate' if not trusted else ('IP address mismatch' if host in ('127.0.0.1', '[::1]') else 'hostname mismatch')
            assert reason in result.stdout + result.stderr, result.stdout + result.stderr


@pytest.mark.parametrize('mcp', [False, True])
@pytest.mark.parametrize('host', ['010.0.0.1', '10.00.0.1', '10.0.0.01', '10.0.1', '167772161'])
def test_ambiguous_numeric_tls_destination_is_rejected_before_connect(tmp_path, mcp, host):
    cert, key = tmp_path / 'numeric.pem', tmp_path / 'numeric.key'
    subprocess.run(['openssl', 'req', '-x509', '-newkey', 'rsa:2048', '-nodes', '-days', '1',
        '-subj', '/CN=unrelated.invalid', '-addext', 'subjectAltName=IP:10.0.0.1',
        '-keyout', str(key), '-out', str(cert)], check=True, capture_output=True)
    with origin(cert, key) as (port, received), connect_proxy(
            allowed_authority=f'{host}:{port}', upstream=('127.0.0.1', port)) as (proxy_port, connects):
        settings = connection(port, cert, proxy_port)
        settings['host'] = host
        result = invoke(tmp_path, settings, mcp=mcp)
        if mcp:
            reply = json.loads(result.stdout.splitlines()[0])
            assert reply['result']['isError']
        else:
            assert result.returncode == 1, result.stdout + result.stderr
        assert not connects and not received
        assert 'numeric' in (result.stdout + result.stderr).lower()
