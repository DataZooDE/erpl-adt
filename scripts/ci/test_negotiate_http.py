"""Actual CLI/MCP over verified HTTPS and a real isolated Kerberos realm.

This controlled ADT peer does not replace acceptance against SAP.
uv run --no-project --with gssapi==1.12.0 --with cryptography==50.0.2 python scripts/ci/test_negotiate_http.py --binary build/erpl-adt
"""
import argparse
import base64
from contextlib import contextmanager
from datetime import datetime, timedelta, timezone
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import ipaddress
import json
import os
from pathlib import Path
import ssl
import secrets
from http.cookies import SimpleCookie
import subprocess
import tempfile
import threading
import queue
import time
import unittest
import sys
from unittest.mock import patch

import gssapi
from gssapi.raw import ChannelBindings
from cryptography import x509
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import rsa
from cryptography.x509.oid import NameOID
from negotiate_realm import KerberosRealm

BINARY = None
SOURCE_URI = '/sap/bc/adt/programs/programs/zfixture/source/main'
SOURCE = "REPORT zfixture.\r\nWRITE 'Negotiate acceptance'.\r\n"
ROOT = Path(__file__).resolve().parents[2]


@contextmanager
def https_peer(realm, wrong_binding=False, control=None):
    control = control if control is not None else {}
    peer_id = secrets.token_hex(8)
    key = rsa.generate_private_key(public_exponent=65537, key_size=2048)
    name = x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, 'ERPL118 HTTPS fixture ' + peer_id)])
    now = datetime.now(timezone.utc)
    certificate = (x509.CertificateBuilder().subject_name(name).issuer_name(name)
                   .public_key(key.public_key()).serial_number(x509.random_serial_number())
                   .not_valid_before(now - timedelta(minutes=1)).not_valid_after(now + timedelta(hours=1))
                   .add_extension(x509.BasicConstraints(ca=True, path_length=None), critical=True)
                   .add_extension(x509.SubjectAlternativeName([x509.IPAddress(ipaddress.ip_address('127.0.0.1'))]), critical=False)
                   .sign(key, hashes.SHA256()))
    cert_path = realm.directory / ('https-' + peer_id + '.pem')
    key_path = realm.directory / ('https-' + peer_id + '.key')
    cert_path.write_bytes(certificate.public_bytes(serialization.Encoding.PEM))
    key_path.write_bytes(key.private_bytes(serialization.Encoding.PEM, serialization.PrivateFormat.PKCS8,
                                           serialization.NoEncryption()))
    key_path.chmod(0o600)
    binding = bytes(32) if wrong_binding else certificate.fingerprint(hashes.SHA256())
    evidence = {'identities': [], 'errors': [], 'paths': [], 'tokens': [], 'basic': False, 'issued': [], 'logged_off': [], 'expired': [], 'connections': 0, 'redirects': [], 'keytab_rejections': 0}
    sessions = {}
    evidence['authorization_paths'] = []
    evidence['mutual'] = []
    session_lock = threading.Lock()

    def expire_sessions():
        with session_lock:
            evidence['expired'].extend(sessions)
            sessions.clear()
    control['expire_sessions'] = expire_sessions

    credentials = gssapi.Credentials(usage='accept')
    discovery = (ROOT / 'test/testdata/discovery_response.xml').read_bytes()

    class Handler(BaseHTTPRequestHandler):
        protocol_version = 'HTTP/1.1'

        def log_message(self, *_):
            pass

        def reply(self, status, body=b'', headers=None):
            self.send_response(status)
            self.send_header('Content-Length', str(len(body)))
            for field, value in (headers or {}).items():
                self.send_header(field, value)
            if control.get('inventory_cookies') and (headers or {}).get('Set-Cookie', '').startswith('SAP_SESSIONID_') and '=;' not in headers['Set-Cookie']:
                for name in ('MYSAPSSO2', 'private-cookie-name'):
                    self.send_header('Set-Cookie', name + '=private-inventory-cookie; Secure; Path=/')
            if control.get('inventory_after_logoff') and self.path == '/sap/public/bc/icf/logoff':
                self.send_header('Set-Cookie', 'MYSAPSSO2=private-inventory-cookie; Secure; Path=/')
            if control.get('inventory_deletion'):
                self.send_header('Set-Cookie', 'MYSAPSSO2=; Max-Age=0; Path=/')
            self.end_headers()
            self.wfile.write(body)

        def do_GET(self):
            evidence['paths'].append(self.path)
            authorization = self.headers.get('Authorization')
            if control.get('reject_other_clients') and self.headers.get('sap-client') != '001':
                self.reply(401, headers={'WWW-Authenticate': 'Negotiate'})
                return
            if self.path == control.get('redirect_path'):
                evidence['redirects'].append(self.path)
                self.reply(302, headers={'Location': control['redirect_location']})
                return
            headers = {}
            session_id = None
            if authorization:
                evidence['authorization_paths'].append(self.path)
                if not authorization.startswith('Negotiate '):
                    evidence['basic'] = True
                    self.reply(401)
                    return
                evidence['tokens'].append(authorization[10:])
                try:
                    context = getattr(self, 'security_context', None)
                    if context is None:
                        context = gssapi.SecurityContext(creds=credentials, usage='accept',
                            channel_bindings=ChannelBindings(application_data=b'tls-server-end-point:' + binding))
                        self.security_context = context
                    output = context.step(base64.b64decode(authorization[10:], validate=True))
                    if output:
                        encoded = base64.b64encode(output).decode()
                        evidence['tokens'].append(encoded)
                        headers['WWW-Authenticate'] = 'Negotiate ' + encoded
                    if not context.complete:
                        self.reply(401, headers=headers)
                        return
                    if (context.mech != gssapi.MechType.kerberos or context.delegated_creds is not None or
                            gssapi.RequirementFlag.channel_bound not in context.actual_flags):
                        raise RuntimeError('Invalid mechanism, binding or delegation')
                    evidence['identities'].append(str(context.initiator_name))
                    evidence['mutual'].append(gssapi.RequirementFlag.mutual_authentication in context.actual_flags)
                    session_id = secrets.token_hex(24)
                    with session_lock:
                        sessions[session_id] = control.get('mapped_user', 'DEVELOPER')
                        evidence['issued'].append(session_id)
                    headers['Set-Cookie'] = 'SAP_SESSIONID_TST_001=' + session_id + '; Secure; HttpOnly; Path=/'
                    self.proof_header = headers.get('WWW-Authenticate')
                except Exception as error:
                    if 'not found in keytab' in str(error):
                        evidence['keytab_rejections'] += 1
                    evidence['errors'].append('Kerberos acceptor rejected exchange')
                    self.reply(403)
                    return
            else:
                cookie = SimpleCookie(self.headers.get('Cookie', '')).get('SAP_SESSIONID_TST_001')
                session_id = cookie.value if cookie else None
                with session_lock:
                    authenticated = session_id in sessions
                if control.get('security_requires_sso') and self.path.startswith('/sap/bc/adt/discovery'):
                    sso = SimpleCookie(self.headers.get('Cookie', '')).get('MYSAPSSO2')
                    if not sso or sso.value != 'private-inventory-cookie':
                        self.reply(401, headers={'WWW-Authenticate': 'Negotiate'})
                        return
                if not authenticated and control.get('sso_fallback'):
                    sso = SimpleCookie(self.headers.get('Cookie', '')).get('MYSAPSSO2')
                    if sso and sso.value == 'private-inventory-cookie':
                        session_id = secrets.token_hex(24)
                        with session_lock:
                            sessions[session_id] = control.get('mapped_user', 'DEVELOPER')
                            evidence['issued'].append(session_id)
                        headers['Set-Cookie'] = 'SAP_SESSIONID_TST_001=' + session_id + '; Secure; HttpOnly; Path=/'
                        authenticated = True
                        self.proof_header = None
                if not authenticated:
                    self.security_context = None
                    self.proof_header = None
                    self.reply(401, headers={'WWW-Authenticate': 'Negotiate', 'Set-Cookie': 'route=fixture; Secure; Path=/'})
                    return
            if getattr(self, 'proof_header', None):
                headers['WWW-Authenticate'] = self.proof_header
            if control.get('omit_final_proof'):
                headers.pop('WWW-Authenticate', None)
            if self.path.startswith('/sap/bc/adt/core/http/systeminformation'):
                headers['Content-Type'] = 'application/vnd.sap.adt.core.http.systeminformation.v1+json'
                with session_lock:
                    mapped_user = sessions[session_id]
                body = json.dumps({'userName': mapped_user, 'client': control.get('mapped_client', '001')}).encode()
            elif self.path.split('?', 1)[0] == SOURCE_URI:
                if 'text/plain' not in self.headers.get('Accept', ''):
                    self.reply(415)
                    return
                headers['Content-Type'] = 'text/plain; charset=utf-8'
                body = SOURCE.encode()
            elif self.path.startswith('/sap/bc/adt/discovery'):
                headers['Content-Type'] = 'application/atomsvc+xml'
                body = discovery
            elif self.path.startswith('/sap/public/bc/icf/logoff'):
                if control.get('fail_logoff'):
                    self.reply(503)
                    return
                if control.get('ignore_logoff'):
                    self.reply(200)
                    return
                with session_lock:
                    sessions.pop(session_id)
                    evidence['logged_off'].append(session_id)
                headers['Set-Cookie'] = 'SAP_SESSIONID_TST_001=; Max-Age=0; Path=/'
                body = b''
            else:
                self.reply(404)
                return
            self.reply(200, body, headers)

    tls = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    tls.load_cert_chain(cert_path, key_path)

    class HttpsServer(ThreadingHTTPServer):
        daemon_threads = True

        def get_request(self):
            connection, address = self.socket.accept()
            evidence['connections'] += 1
            try:
                connection.settimeout(5)
                secured = tls.wrap_socket(connection, server_side=True)
                secured.settimeout(None)
                return secured, address
            except BaseException:
                connection.close()
                raise

    server = HttpsServer(('127.0.0.1', 0), Handler)
    thread = threading.Thread(target=server.serve_forever, daemon=True)
    thread.start()
    try:
        yield server.server_port, cert_path, evidence
    finally:
        server.shutdown()
        server.server_close()
        thread.join(timeout=5)


def client_settings(realm, port, certificate):
    config = realm.directory / 'adt.yaml'
    config.write_text('connection:\n  host: 127.0.0.1\n  port: ' + str(port) + '\n'
                      '  https: true\n  client: "001"\n  user: DEVELOPER\n  auth: negotiate\n'
                      '  kerberos_principal: ' + realm.service_principal + '\n'
                      '  ca_certificate: ' + str(certificate) + '\n')
    environment = {k: v for k, v in os.environ.items()
                   if not k.startswith(('SAP_', 'ERPL_ADT_', 'KRB5_', 'GSS_'))}
    environment.update(realm.environment)
    environment.update(HOME=str(realm.directory), USERPROFILE=str(realm.directory),
        XDG_CONFIG_HOME=str(realm.directory), DATAZOO_DISABLE_TELEMETRY='1')
    args = [str(BINARY), '-vv', '--config', str(config)]
    return args, environment


class McpProcess:
    """One interactive process; reader threads avoid pipe buffering/deadlock traps."""
    def __init__(self, args, environment, directory):
        self.process = subprocess.Popen([*args, 'mcp'], env=environment, cwd=directory,
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            text=True, bufsize=1)
        self.responses = queue.Queue()
        self.diagnostics = []
        self.output = []
        self.stdout_thread = threading.Thread(target=self._read_stdout, daemon=True)
        self.stderr_thread = threading.Thread(target=self._read_stderr, daemon=True)
        self.stdout_thread.start()
        self.stderr_thread.start()

    def _read_stdout(self):
        for line in self.process.stdout:
            self.output.append(line)
            try:
                self.responses.put(json.loads(line))
            except json.JSONDecodeError:
                self.responses.put(None)
                continue
        self.responses.put(None)

    def _read_stderr(self):
        self.diagnostics.extend(self.process.stderr)

    def send(self, message):
        self.process.stdin.write(json.dumps(message) + '\n')
        self.process.stdin.flush()

    def call(self, request_id, method, params):
        self.send({'jsonrpc': '2.0', 'id': request_id, 'method': method, 'params': params})
        deadline = time.monotonic() + 20
        while time.monotonic() < deadline:
            try:
                response = self.responses.get(timeout=max(0.01, deadline - time.monotonic()))
            except queue.Empty:
                raise RuntimeError('MCP response timed out') from None
            if response is None:
                raise RuntimeError('MCP output closed or was not valid JSON')
            if response.get('id') == request_id:
                return response
        raise RuntimeError('MCP response timed out')

    def discover(self, request_id):
        return self.call(request_id, 'tools/call', {'name': 'adt_discover', 'arguments': {}})

    def __enter__(self):
        try:
            response = self.call(1, 'initialize', {'protocolVersion': '2025-06-18', 'capabilities': {},
                'clientInfo': {'name': 'negotiate-renewal', 'version': '1'}})
            if 'result' not in response:
                raise RuntimeError('MCP initialization failed')
            self.send({'jsonrpc': '2.0', 'method': 'notifications/initialized'})
            return self
        except BaseException:
            self.__exit__()
            raise

    def __exit__(self, *_):
        try:
            self.process.stdin.close()
        except BrokenPipeError:
            pass
        try:
            self.process.wait(timeout=10)
        except subprocess.TimeoutExpired:
            self.process.kill()
            self.process.wait(timeout=5)
        self.stdout_thread.join(timeout=5)
        self.stderr_thread.join(timeout=5)
        self.process.stdout.close()
        self.process.stderr.close()


def tool_succeeded(response):
    return 'result' in response and not response['result'].get('isError', False)


class NegotiateHttpTests(unittest.TestCase):
    def assert_tool_error(self, response, reason):
        self.assertFalse(tool_succeeded(response))
        self.assertTrue(reason in json.dumps(response), 'MCP error did not describe the expected failure')

    def assert_private_output(self, client, evidence):
        output = ''.join(client.output + client.diagnostics)
        self.assertTrue('<redacted>' in output, 'Verbose redaction was not exercised')
        for secret in evidence['tokens'] + evidence['issued']:
            self.assertFalse(secret in output, 'Authentication secret appeared in process output')


    def test_cli_and_mcp_use_real_mutual_kerberos_over_verified_https(self):
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            with https_peer(realm) as (port, certificate, evidence):
                args, environment = client_settings(realm, port, certificate)
                cli = subprocess.run([*args, '--json', 'discover', 'services'], env=environment, cwd=realm.directory,
                                     capture_output=True, text=True, timeout=20)
                self.assertEqual(cli.returncode, 0, 'Actual CLI discovery did not authenticate successfully')
                self.assertTrue(json.loads(cli.stdout))
                source = subprocess.run([*args, '--json', 'source', 'read', SOURCE_URI], env=environment,
                    cwd=realm.directory, capture_output=True, text=True, timeout=20)
                self.assertEqual(source.returncode, 0, 'Actual CLI source read failed')
                self.assertEqual(json.loads(source.stdout)['source'], SOURCE)
                requests = [
                    {'jsonrpc': '2.0', 'id': 1, 'method': 'initialize', 'params': {
                        'protocolVersion': '2025-06-18', 'capabilities': {},
                        'clientInfo': {'name': 'negotiate-acceptance', 'version': '1'}}},
                    {'jsonrpc': '2.0', 'method': 'notifications/initialized'},
                    {'jsonrpc': '2.0', 'id': 2, 'method': 'tools/call',
                     'params': {'name': 'adt_discover', 'arguments': {}}},
                    {'jsonrpc': '2.0', 'id': 3, 'method': 'tools/call',
                     'params': {'name': 'adt_discover', 'arguments': {}}},
                    {'jsonrpc': '2.0', 'id': 4, 'method': 'tools/call',
                     'params': {'name': 'adt_read_source', 'arguments': {'uri': SOURCE_URI}}},
                ]
                mcp = subprocess.run([*args, 'mcp'], env=environment, cwd=realm.directory,
                    input=''.join(json.dumps(request) + '\n' for request in requests),
                    capture_output=True, text=True, timeout=20)
                self.assertEqual(mcp.returncode, 0, 'MCP process failed')
                responses = [json.loads(line) for line in mcp.stdout.splitlines() if line.strip()]
                for request_id in (2, 3, 4):
                    discovered = next(response for response in responses if response.get('id') == request_id)
                    self.assertIn('result', discovered)
                    self.assertFalse(discovered['result'].get('isError', False))
                read = next(response for response in responses if response.get('id') == 4)
                self.assertEqual(read['result']['structuredContent']['source'], SOURCE)
                doctor = subprocess.run([*(arg for arg in args if arg != '-vv'), 'doctor', '--json'], env=environment, cwd=realm.directory,
                    capture_output=True, text=True, timeout=20)
                report = json.loads(doctor.stdout)
                self.assertEqual(doctor.returncode, 0, 'Doctor failed: ' + str([
                    c for c in report['checks'] if c['status'] == 'failed']))
                self.assertTrue(report['ok'])
                self.assertEqual(next(c for c in report['checks'] if c['stage'] == 'authentication_mode')['detail'], 'negotiate')
                self.assertEqual(evidence['identities'], [realm.client_principal] * 4)
                self.assertEqual(evidence['errors'], [])
                self.assertFalse(evidence['basic'])
                self.assertEqual(len(evidence['logged_off']), 4)
                self.assertTrue(set(evidence['issued']) == set(evidence['logged_off']), 'Not every issued session was logged off')
                self.assertTrue('Negotiate authentication probe' in cli.stderr, 'CLI probe trace missing')
                self.assertTrue('Negotiate authentication probe' in mcp.stderr, 'MCP probe trace missing')
                self.assertTrue('<redacted>' in cli.stderr, 'CLI verbose logging was not exercised')
                self.assertTrue('<redacted>' in mcp.stderr, 'MCP verbose logging was not exercised')
                for token in evidence['tokens']:
                    self.assertFalse(token in cli.stdout + cli.stderr + source.stdout + source.stderr + mcp.stdout + mcp.stderr + doctor.stdout + doctor.stderr,
                                     'Authentication token appeared in process output')


    def test_reusable_sap_acceptance_runner_against_controlled_peer(self):
        from negotiate_sap_acceptance import run_acceptance
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            with https_peer(realm, control={'omit_final_proof': True}) as (port, certificate, evidence):
                _, environment = client_settings(realm, port, certificate)
                config = realm.directory / 'adt.yaml'
                config.write_text(config.read_text() + '  negotiate_server_auth: tls\n')
                report = run_acceptance(BINARY, config, SOURCE_URI, SOURCE, '040', environment)
                self.assertTrue(report['ok'], report)
                self.assertEqual(len(report['checks']), 8)
                self.assertTrue(report['complete'])
                self.assertEqual(report['scope'], 'full')
                self.assertEqual(evidence['issued'], evidence['logged_off'])
                rejected = run_acceptance(BINARY, config, SOURCE_URI, 'UNEXPECTED SOURCE CONTENT', '040', environment)
                self.assertFalse(rejected['ok'])
                self.assertFalse(rejected['checks']['cli_source'])
                self.assertFalse(rejected['checks']['mcp_source'])
                self.assertTrue(all(value for name, value in rejected['checks'].items()
                                    if name not in ('cli_source', 'mcp_source')))
                self.assertEqual(evidence['issued'], evidence['logged_off'])
                accepted_client = run_acceptance(BINARY, config, SOURCE_URI, SOURCE, '001', environment)
                self.assertFalse(accepted_client['checks']['wrong_client'])
                self.assertEqual(evidence['issued'], evidence['logged_off'])

    def test_acceptance_runner_separates_logon_session_negative_from_positive_checks(self):
        from negotiate_sap_acceptance import run_acceptance, verify_pair
        run_id = secrets.token_hex(16)
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            with https_peer(realm, control={'omit_final_proof': True}) as (port, certificate, evidence):
                _, environment = client_settings(realm, port, certificate)
                config = realm.directory / 'adt.yaml'
                config.write_text(config.read_text() + '  negotiate_server_auth: tls\n')
                positive = run_acceptance(BINARY, config, SOURCE_URI, SOURCE, '040', environment,
                                          phase='positive', run_id=run_id)
                self.assertTrue(positive['ok'], positive)
                self.assertEqual(positive['scope'], 'positive')
                self.assertFalse(positive['complete'])
                self.assertEqual(len(positive['checks']), 7)
                self.assertNotIn('missing_ticket', positive['checks'])
                # A credentialed process must fail the negative phase. The runner must
                # not silently manufacture an empty MIT cache for a Windows logon test.
                credentialed = run_acceptance(BINARY, config, SOURCE_URI, SOURCE, '040', environment,
                                              phase='missing-ticket', run_id=run_id)
                self.assertFalse(credentialed['ok'], credentialed)
                saved_config = config.read_text()
                self.assertIn(realm.service_principal, saved_config)
                config.write_text(saved_config.replace(realm.service_principal,
                    'HTTP/absent.erpl118.test@ERPL118.TEST'))
                wrong_spn = run_acceptance(BINARY, config, SOURCE_URI, SOURCE, '040', environment,
                                           phase='missing-ticket', run_id=run_id)
                self.assertFalse(wrong_spn['ok'], 'Wrong SPN must not count as missing credentials')
                self.assertNotEqual(positive['evidence']['connection_sha256'],
                                    wrong_spn['evidence']['connection_sha256'])
                config.write_text(saved_config)
                missing_env = {**environment, 'KRB5CCNAME': 'FILE:' + str(realm.directory / 'missing')}
                missing = run_acceptance(BINARY, config, SOURCE_URI, SOURCE, '040', missing_env,
                                        phase='missing-ticket', run_id=run_id)
                self.assertTrue(missing['ok'], missing)
                self.assertEqual(missing['scope'], 'missing-ticket')
                self.assertFalse(missing['complete'])
                self.assertEqual(positive['evidence'], missing['evidence'])
                self.assertEqual(len(missing['evidence']['binary_sha256']), 64)
                self.assertEqual(missing['checks'], {'missing_ticket': True})
                paired = verify_pair(positive, missing)
                self.assertTrue(paired['complete'])
                self.assertEqual(len(paired['checks']), 8)
                for field in ('binary_sha256', 'connection_sha256', 'platform', 'run_id'):
                    altered = json.loads(json.dumps(missing))
                    altered['evidence'][field] = 'different'
                    with self.subTest(field=field), self.assertRaises(ValueError):
                        verify_pair(positive, altered)
                for altered in (credentialed, positive, {'ok': True}):
                    with self.assertRaises(ValueError):
                        verify_pair(positive, altered)
                incomplete = json.loads(json.dumps(positive))
                del incomplete['checks']['doctor']
                with self.assertRaises(ValueError):
                    verify_pair(incomplete, missing)
                self.assertEqual(evidence['issued'], evidence['logged_off'])

    def test_full_acceptance_refuses_windows_cache_emulation_before_launch(self):
        from negotiate_sap_acceptance import run_acceptance
        with patch('negotiate_sap_acceptance.sys.platform', 'win32'), \
             patch('negotiate_sap_acceptance.subprocess.run') as invoke:
            with self.assertRaisesRegex(ValueError, 'logon sessions'):
                run_acceptance('unused', 'unused', SOURCE_URI, SOURCE, '040', {})
            invoke.assert_not_called()

    def test_missing_credentials_after_origin_challenge_preserves_provider_evidence(self):
        from negotiate_sap_acceptance import run_acceptance
        connection = {'auth': 'negotiate', 'negotiate_server_auth': 'tls',
                      'https': True, 'insecure': False}
        with tempfile.TemporaryDirectory() as directory:
            binary = Path(directory) / 'binary'
            binary.write_bytes(b'acceptance fingerprint fixture')
            for status in (None, 401, 403, 407, 500):
                for code in ('8009030d', '8009030e', '80090311', '80090303', '8009030c', '', 'gss'):
                    with self.subTest(status=status, code=code):
                        error = {'category': 'authentication', 'http_status': status,
                                 'message': 'Kerberos credentials are unavailable in the current Windows logon session during InitializeSecurityContext initial token (SSPI status=0x' + code + ')'}
                        if code == 'gss':
                            error['message'] = 'Missing credentials (GSS major 458752, process-local minor 1)'
                        replies = [subprocess.CompletedProcess([], 0, json.dumps({'connection': connection}), ''),
                                   subprocess.CompletedProcess([], 1, '', json.dumps({'error': error}))]
                        with patch('negotiate_sap_acceptance.subprocess.run', side_effect=replies):
                            report = run_acceptance(binary, Path(directory) / 'config.yaml',
                                SOURCE_URI, SOURCE, '040', {}, phase='missing-ticket', run_id='a' * 32)
                        expected = ((status in (None, 401) and code in ('8009030d', '8009030e')) or
                                    (status is None and code == 'gss'))
                        self.assertEqual(report['checks']['missing_ticket'], expected, report)

    def test_acceptance_runner_covers_sap_client_401_rejection(self):
        from negotiate_sap_acceptance import run_acceptance
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            with https_peer(realm, control={'omit_final_proof': True, 'reject_other_clients': True}) as (port, certificate, evidence):
                _, environment = client_settings(realm, port, certificate)
                config = realm.directory / 'adt.yaml'
                config.write_text(config.read_text() + '  negotiate_server_auth: tls\n')
                report = run_acceptance(BINARY, config, SOURCE_URI, SOURCE, '040', environment)
                self.assertTrue(report['ok'], report)
                self.assertEqual(evidence['issued'], evidence['logged_off'])

    def test_acceptance_runner_refuses_other_authentication_before_network(self):
        from negotiate_sap_acceptance import run_acceptance
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            with https_peer(realm) as (port, certificate, evidence):
                _, environment = client_settings(realm, port, certificate)
                config = realm.directory / 'adt.yaml'
                mutual_config = config.read_text()
                basic_config = '\n'.join(line for line in mutual_config.splitlines()
                    if 'kerberos_principal:' not in line).replace('auth: negotiate', 'auth: basic') + '\n  password: fixture-secret\n'
                for contents in (mutual_config, basic_config):
                    config.write_text(contents)
                    with self.assertRaises(ValueError):
                        run_acceptance(BINARY, config, SOURCE_URI, SOURCE, '040', environment)
                    self.assertFalse(evidence['paths'])
                    self.assertFalse(evidence['basic'])

    def test_explicit_tls_policy_reads_with_cli_and_mcp_without_claiming_mutual(self):
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            with https_peer(realm, control={'omit_final_proof': True}) as (port, certificate, evidence):
                args, environment = client_settings(realm, port, certificate)
                config = realm.directory / 'adt.yaml'
                config.write_text(config.read_text() + '  negotiate_server_auth: tls\n')
                for command in (['discover', 'services'], ['source', 'read', SOURCE_URI]):
                    result = subprocess.run([*args, '--json', *command], env=environment,
                        cwd=realm.directory, capture_output=True, text=True, timeout=20)
                    self.assertEqual(result.returncode, 0, 'Explicit TLS-authenticated CLI request failed')
                    document = json.loads(result.stdout)
                    if command[0] == 'source': self.assertEqual(document['source'], SOURCE)
                    else: self.assertTrue(document)
                with McpProcess(args, environment, realm.directory) as client:
                    self.assertTrue(tool_succeeded(client.discover(2)))
                    source = client.call(3, 'tools/call', {'name': 'adt_read_source', 'arguments': {'uri': SOURCE_URI}})
                    self.assertTrue(tool_succeeded(source))
                    self.assertEqual(source['result']['structuredContent']['source'], SOURCE)
                self.assertEqual(evidence['identities'], [realm.client_principal] * 3)
                self.assertEqual(evidence['mutual'], [False] * 3)
                self.assertEqual(evidence['issued'], evidence['logged_off'])
                self.assert_private_output(client, evidence)

    def test_tls_policy_doctor_reports_non_mutual_server_authentication(self):
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            with https_peer(realm, control={'omit_final_proof': True}) as (port, certificate, evidence):
                args, environment = client_settings(realm, port, certificate)
                config = realm.directory / 'adt.yaml'
                config.write_text(config.read_text() + '  negotiate_server_auth: tls\n')
                result = subprocess.run([*(arg for arg in args if arg != '-vv'), 'doctor', '--json', '--negotiate-server-auth', 'tls'],
                    env=environment, cwd=realm.directory, capture_output=True, text=True, timeout=20)
                self.assertEqual(result.returncode, 0)
                checks = {check['stage']: check for check in json.loads(result.stdout)['checks']}
                self.assertEqual(checks['negotiate_server_auth']['detail'], 'tls')
                self.assertEqual(checks['negotiate_server_auth']['status'], 'warning')
                self.assertIn('false', checks['kerberos_mutual']['detail'])
                self.assertIn('unverified', checks['channel_binding']['detail'])
                self.assertEqual(evidence['issued'], evidence['logged_off'])

    def test_tls_policy_rejects_environment_trust_and_identity_overrides(self):
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            with https_peer(realm, control={'omit_final_proof': True}) as (port, certificate, evidence):
                args, environment = client_settings(realm, port, certificate)
                config = realm.directory / 'adt.yaml'
                config.write_text(config.read_text() + '  negotiate_server_auth: tls\n')
                settings = {'CA_CERTIFICATE': str(certificate), 'USER': 'DEVELOPER',
                            'CLIENT': '001', 'KERBEROS_PRINCIPAL': realm.service_principal}
                for prefix in ('ERPL_ADT_', 'SAP_'):
                    for key, value in settings.items():
                        with self.subTest(variable=prefix + key):
                            result = subprocess.run([*args, '--json', 'discover', 'services'],
                                env={**environment, prefix + key: value}, cwd=realm.directory,
                                capture_output=True, text=True, timeout=20)
                            self.assertNotEqual(result.returncode, 0, 'Inherited environment replaced explicit TLS policy settings')
                            self.assertIn('environment overrides are not supported', result.stdout + result.stderr)
                            self.assertFalse(evidence['paths'])

    def test_environment_cannot_weaken_mutual_policy(self):
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            with https_peer(realm, control={'omit_final_proof': True}) as (port, certificate, evidence):
                args, environment = client_settings(realm, port, certificate)
                environment['ERPL_ADT_NEGOTIATE_SERVER_AUTH'] = 'tls'
                result = subprocess.run([*args, '--json', 'discover', 'services'], env=environment,
                    cwd=realm.directory, capture_output=True, text=True, timeout=20)
                self.assertNotEqual(result.returncode, 0, 'Inherited environment weakened mutual authentication')
                self.assertFalse(evidence['paths'])

    def test_tls_policy_rejects_wrong_sap_client_and_logs_off(self):
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            with https_peer(realm, control={'omit_final_proof': True, 'mapped_client': '040'}) as (port, certificate, evidence):
                args, environment = client_settings(realm, port, certificate)
                config = realm.directory / 'adt.yaml'
                config.write_text(config.read_text() + '  negotiate_server_auth: tls\n')
                result = subprocess.run([*args, '--json', 'discover', 'services'], env=environment,
                    cwd=realm.directory, capture_output=True, text=True, timeout=20)
                self.assertNotEqual(result.returncode, 0)
                self.assertIn('expected SAP user and client', result.stdout + result.stderr)
                self.assertNotIn('/sap/bc/adt/discovery', evidence['paths'])
                self.assertEqual(len(evidence['issued']), 1)
                self.assertEqual(evidence['issued'], evidence['logged_off'])

    def test_tls_policy_refuses_missing_prerequisites_before_network(self):
        cases = [('ca_certificate', None), ('user', None), ('client', None),
                 ('https', 'false'), ('negotiate_server_auth', 'automatic'), ('insecure', 'true')]
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            for field, value in cases:
                with self.subTest(field=field), https_peer(realm) as (port, certificate, evidence):
                    args, environment = client_settings(realm, port, certificate)
                    config = realm.directory / 'adt.yaml'
                    lines = (config.read_text() + '  negotiate_server_auth: tls\n').splitlines()
                    lines = [line for line in lines if not line.startswith('  ' + field + ':')]
                    if value is not None: lines.append('  ' + field + ': ' + value)
                    config.write_text('\n'.join(lines) + '\n')
                    result = subprocess.run([*args, '--json', 'discover', 'services'], env=environment,
                        cwd=realm.directory, capture_output=True, text=True, timeout=20)
                    self.assertNotEqual(result.returncode, 0)
                    self.assertFalse(evidence['paths'], 'Invalid TLS policy contacted the server')
                    self.assertFalse(evidence['tokens'])

    def test_tls_policy_mcp_rejects_wrong_identity_then_recovers_after_cleanup(self):
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            control = {'omit_final_proof': True, 'mapped_user': 'OTHER'}
            with https_peer(realm, control=control) as (port, certificate, evidence):
                args, environment = client_settings(realm, port, certificate)
                config = realm.directory / 'adt.yaml'
                config.write_text(config.read_text() + '  negotiate_server_auth: tls\n')
                with McpProcess(args, environment, realm.directory) as client:
                    self.assert_tool_error(client.discover(2), 'expected SAP user')
                    self.assertNotIn('/sap/bc/adt/discovery', evidence['paths'])
                    control['mapped_user'] = 'DEVELOPER'
                    self.assertTrue(tool_succeeded(client.discover(3)))
                self.assertEqual(len(evidence['issued']), 2)
                self.assertEqual(evidence['issued'], evidence['logged_off'])
                self.assertEqual(evidence['mutual'], [False] * 2)
                self.assert_private_output(client, evidence)

    def test_missing_final_proof_rejects_login_but_logs_off_issued_session(self):
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            with https_peer(realm, control={'omit_final_proof': True}) as (port, certificate, evidence):
                args, environment = client_settings(realm, port, certificate)
                result = subprocess.run([*args, '--json', 'discover', 'services'],
                    env=environment, cwd=realm.directory, capture_output=True, text=True, timeout=20)
                self.assertNotEqual(result.returncode, 0)
                self.assertIn('final token', result.stdout + result.stderr)
                self.assertEqual(evidence['identities'], [realm.client_principal])
                self.assertNotIn('/sap/bc/adt/discovery', evidence['paths'])
                self.assertEqual(len(evidence['issued']), 1)
                self.assertEqual(len(evidence['tokens']), 2)
                self.assertNotIn('/sap/public/bc/icf/logoff', evidence['authorization_paths'])
                self.assertEqual(evidence['issued'], evidence['logged_off'],
                    'Rejected mutual authentication leaked an issued SAP security session')
                for secret in evidence['tokens'] + evidence['issued']:
                    self.assertNotIn(secret, result.stdout + result.stderr)

    def test_mcp_missing_final_proof_cleans_up_before_fresh_handshake(self):
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            with https_peer(realm, control={'omit_final_proof': True}) as (port, certificate, evidence):
                args, environment = client_settings(realm, port, certificate)
                with McpProcess(args, environment, realm.directory) as client:
                    self.assert_tool_error(client.discover(2), 'final token')
                    self.assert_tool_error(client.discover(3), 'final token')
                self.assertEqual(len(evidence['issued']), 2)
                self.assertEqual(len(evidence['tokens']), 4)
                self.assertNotIn('/sap/public/bc/icf/logoff', evidence['authorization_paths'])
                self.assertEqual(evidence['issued'], evidence['logged_off'])
                self.assertNotIn('/sap/bc/adt/discovery', evidence['paths'])
                self.assert_private_output(client, evidence)

    def test_missing_ticket_does_not_fall_back_to_password_or_client_keytab(self):
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            with https_peer(realm) as (port, certificate, evidence):
                args, environment = client_settings(realm, port, certificate)
                environment['KRB5CCNAME'] = 'FILE:' + str(realm.directory / 'absent.ccache')
                self.assertTrue((realm.directory / 'client.keytab').is_file())
                environment['KRB5_CLIENT_KTNAME'] = 'FILE:' + str(realm.directory / 'client.keytab')
                environment['SAP_PASSWORD'] = 'must-not-fall-back'
                result = subprocess.run([*args, '--json', 'discover', 'services'], env=environment,
                    cwd=realm.directory, capture_output=True, text=True, timeout=20)
                self.assertNotEqual(result.returncode, 0)
                self.assertEqual(evidence['identities'], [])
                self.assertEqual(evidence['tokens'], [])
                self.assertFalse(evidence['basic'])
                self.assertEqual(evidence['paths'], ['/sap/bc/adt/core/http/systeminformation'])
                self.assertNotIn('must-not-fall-back', result.stdout + result.stderr)

    def test_wrong_service_principal_fails_without_sending_credentials(self):
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            with https_peer(realm) as (port, certificate, evidence):
                args, environment = client_settings(realm, port, certificate)
                result = subprocess.run([*args, '--kerberos-principal',
                    'HTTP/missing.erpl118.test@ERPL118.TEST', '--json', 'discover', 'services'],
                    env=environment, cwd=realm.directory, capture_output=True, text=True, timeout=20)
                self.assertNotEqual(result.returncode, 0)
                self.assertTrue('service principal' in result.stdout + result.stderr, 'Missing SPN diagnosis absent')
                self.assertEqual(evidence['paths'], ['/sap/bc/adt/core/http/systeminformation'])
                self.assertEqual(evidence['identities'], [])
                self.assertEqual(evidence['tokens'], [])
                self.assertFalse(evidence['basic'])

    def test_registered_wrong_service_principal_is_rejected_by_real_acceptor(self):
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            wrong_spn = 'HTTP/other.erpl118.test@' + realm.name
            realm._run('kadmin.local', '-r', realm.name, '-q', 'addprinc -randkey ' + wrong_spn)
            with https_peer(realm) as (port, certificate, evidence):
                args, environment = client_settings(realm, port, certificate)
                result = subprocess.run([*args, '--kerberos-principal', wrong_spn,
                    '--json', 'discover', 'services'], env=environment,
                    cwd=realm.directory, capture_output=True, text=True, timeout=20)
                self.assertNotEqual(result.returncode, 0)
                self.assertTrue(evidence['tokens'], 'KDC did not issue a ticket for the registered wrong SPN')
                tickets = realm._run('klist').stdout
                self.assertIn(wrong_spn, tickets)
                self.assertNotIn(realm.service_principal, tickets)
                self.assertEqual(evidence['keytab_rejections'], 1, 'Acceptor failure was not a missing keytab entry')
                self.assertEqual(evidence['identities'], [])
                self.assertEqual(evidence['errors'], ['Kerberos acceptor rejected exchange'])
                self.assertNotIn('/sap/bc/adt/discovery', evidence['paths'])
                self.assertFalse(evidence['basic'])
                for token in evidence['tokens']:
                    self.assertFalse(token in result.stdout + result.stderr, 'Token appeared in process output')

    def test_cli_and_mcp_do_not_follow_https_redirects_to_trusted_other_origin(self):
        for path in ('/sap/bc/adt/core/http/systeminformation', '/sap/bc/adt/discovery'):
            with self.subTest(path=path), KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
                control = {}
                with https_peer(realm) as (target_port, target_cert, target), \
                        https_peer(realm, control=control) as (port, certificate, evidence):
                    bundle = realm.directory / 'both-peers.pem'
                    bundle.write_bytes(target_cert.read_bytes() + certificate.read_bytes())
                    target_args, environment = client_settings(realm, target_port, bundle)
                    positive = subprocess.run([*target_args, '--json', 'discover', 'services'],
                        env=environment, cwd=realm.directory, capture_output=True, text=True, timeout=20)
                    self.assertEqual(positive.returncode, 0, 'Redirect target positive control failed')
                    self.assertEqual(target['identities'], [realm.client_principal])
                    target_requests = list(target['paths'])
                    target_connections = target['connections']
                    self.assertCountEqual(target['issued'], target['logged_off'])
                    control.update(redirect_path=path,
                        redirect_location='https://127.0.0.1:' + str(target_port) + path)
                    args, environment = client_settings(realm, port, bundle)
                    result = subprocess.run([*args, '--json', 'discover', 'services'],
                        env=environment, cwd=realm.directory, capture_output=True, text=True, timeout=20)
                    self.assertNotEqual(result.returncode, 0)
                    self.assertEqual(target['paths'], target_requests, 'CLI followed a cross-origin redirect')
                    with McpProcess(args, environment, realm.directory) as client:
                        self.assertFalse(tool_succeeded(client.discover(2)))
                    self.assertEqual(client.process.returncode, 0)
                    self.assertEqual(target['paths'], target_requests, 'MCP followed a cross-origin redirect')
                    self.assertEqual(target['connections'], target_connections, 'Redirect caused a target connection')
                    self.assertEqual(evidence['redirects'], [path, path], 'Peer did not issue both redirects')
                    self.assertEqual(evidence['paths'].count(path), 2)
                    self.assertEqual(evidence['errors'], [])
                    if path.endswith('/discovery'):
                        self.assertEqual(evidence['identities'], [realm.client_principal] * 2)
                    else:
                        self.assertEqual(evidence['tokens'], [])
                        self.assertEqual(evidence['identities'], [])
                    self.assertFalse(evidence['basic'])
                    self.assertCountEqual(evidence['issued'], evidence['logged_off'])
                    for token in evidence['tokens'] + evidence['issued'] + target['tokens'] + target['issued']:
                        self.assertFalse(token in positive.stdout + positive.stderr + result.stdout + result.stderr + ''.join(client.output + client.diagnostics),
                                         'Authentication secret appeared in process output')

    def test_real_acceptor_rejects_wrong_channel_binding(self):
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            with https_peer(realm, wrong_binding=True) as (port, certificate, evidence):
                args, environment = client_settings(realm, port, certificate)
                result = subprocess.run([*args, '--json', 'discover', 'services'], env=environment,
                    cwd=realm.directory, capture_output=True, text=True, timeout=20)
                self.assertNotEqual(result.returncode, 0)
                self.assertEqual(evidence['identities'], [])
                self.assertEqual(evidence['errors'], ['Kerberos acceptor rejected exchange'])
                self.assertTrue(evidence['tokens'])
                self.assertNotIn('/sap/bc/adt/discovery', evidence['paths'])
                for token in evidence['tokens']:
                    self.assertFalse(token in result.stdout + result.stderr, 'Authentication token appeared in output')

    def test_wrong_mapped_sap_user_is_rejected_before_discovery_and_logged_off(self):
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            with https_peer(realm) as (port, certificate, evidence):
                args, environment = client_settings(realm, port, certificate)
                result = subprocess.run([*args, '--user', 'OTHER', '--json', 'discover', 'services'],
                    env=environment, cwd=realm.directory, capture_output=True, text=True, timeout=20)
                self.assertNotEqual(result.returncode, 0)
                self.assertEqual(evidence['identities'], [realm.client_principal])
                self.assertNotIn('/sap/bc/adt/discovery', evidence['paths'])
                self.assertEqual(len(evidence['logged_off']), 1)
                self.assertTrue(evidence['issued'] == evidence['logged_off'], 'Rejected identity session was not logged off')



    @unittest.skipUnless(sys.platform == 'linux', 'Linux optional dlopen runtime; macOS links MIT statically')
    def test_missing_runtime_fails_before_network_and_doctor_names_kerberos(self):
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            source = realm.directory / 'unavailable.c'
            source.write_text('void unavailable(void) {}')
            subprocess.run(['cc', '-shared', '-fPIC', str(source), '-o',
                str(realm.directory / 'libgssapi_krb5.so.2')], check=True, capture_output=True)
            with https_peer(realm) as (port, certificate, evidence):
                args, environment = client_settings(realm, port, certificate)
                environment['LD_LIBRARY_PATH'] = str(realm.directory)
                result = subprocess.run([*args, '--json', 'discover', 'services'], env=environment,
                    cwd=realm.directory, capture_output=True, text=True, timeout=20)
                self.assertNotEqual(result.returncode, 0)
                self.assertEqual(evidence['paths'], [], 'Missing provider still contacted the server')
                doctor = subprocess.run([*(arg for arg in args if arg != '-vv'), 'doctor', '--json'],
                    env=environment, cwd=realm.directory, capture_output=True, text=True, timeout=20)
                self.assertNotEqual(doctor.returncode, 0)
                report = json.loads(doctor.stdout)
                hints = ' '.join(c['next_action'] for c in report['checks'] if c['status'] == 'failed')
                self.assertIn('Kerberos', hints)
                self.assertEqual(evidence['paths'], [])



    def test_running_mcp_recovers_after_real_ticket_expiry_and_renewal(self):
        self._check_running_mcp_ticket_renewal(tls_policy=False)

    def test_tls_policy_running_mcp_recovers_after_real_ticket_expiry_and_renewal(self):
        self._check_running_mcp_ticket_renewal(tls_policy=True)

    def _check_running_mcp_ticket_renewal(self, tls_policy):
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            control = {}
            with https_peer(realm, control=control) as (port, certificate, evidence):
                args, environment = client_settings(realm, port, certificate)
                if tls_policy:
                    config = realm.directory / 'adt.yaml'
                    config.write_text(config.read_text() + '  negotiate_server_auth: tls\n')
                realm.acquire_ticket(lifetime='20s')
                with McpProcess(args, environment, realm.directory) as client:
                    self.assertTrue(tool_succeeded(client.discover(2)))
                    deadline = time.monotonic() + 35
                    while time.monotonic() < deadline:
                        expired = subprocess.run(['klist', '-s'], env=environment,
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=5).returncode != 0
                        if expired:
                            break
                        time.sleep(0.2)
                    self.assertTrue(expired, 'Private ticket did not expire within the test deadline')
                    time.sleep(1.2)  # Fixture clockskew is one second.
                    tokens_before = len(evidence['tokens'])
                    self.assertTrue(tool_succeeded(client.discover(20)), 'Valid SAP session failed after ticket expiry')
                    self.assertEqual(len(evidence['tokens']), tokens_before)
                    self.assertEqual(len(evidence['identities']), 1)
                    control['expire_sessions']()
                    self.assert_tool_error(client.discover(3), 'SAP rejected the authenticated session')
                    self.assertEqual(len(evidence['tokens']), tokens_before, 'Expired SAP session was silently replayed')
                    self.assert_tool_error(client.discover(4), 'expired')
                    self.assertEqual(len(evidence['tokens']), tokens_before, 'Expired ticket produced an authentication token')
                    realm.acquire_ticket()
                    self.assertTrue(tool_succeeded(client.discover(5)), 'Renewed credentials did not recover the existing process')
                    self.assertTrue(tool_succeeded(client.discover(6)))
                    self.assertIsNone(client.process.poll())
                self.assertEqual(client.process.returncode, 0)
                self.assertEqual(evidence['identities'], [realm.client_principal] * 2)
                self.assertEqual(len(evidence['expired']), 1)
                self.assertEqual(len(evidence['logged_off']), 1)
                self.assertCountEqual(evidence['issued'], evidence['expired'] + evidence['logged_off'])
                self.assert_private_output(client, evidence)

    def test_rejected_mapping_retains_session_until_failed_logoff_can_be_retried(self):
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            control = {'mapped_user': 'OTHER', 'fail_logoff': True}
            with https_peer(realm, control=control) as (port, certificate, evidence):
                args, environment = client_settings(realm, port, certificate)
                with McpProcess(args, environment, realm.directory) as client:
                    failure = client.discover(2)
                    self.assert_tool_error(failure, 'different SAP user')
                    self.assertTrue('could not be closed' in json.dumps(failure))
                    self.assertEqual(len(evidence['identities']), 1)
                    self.assertEqual(evidence['logged_off'], [])
                    self.assertNotIn('/sap/bc/adt/discovery', evidence['paths'])
                    control['fail_logoff'] = False
                    self.assert_tool_error(client.discover(3), 'different SAP user')
                    self.assertEqual(len(evidence['identities']), 1, 'Failed cleanup abandoned the live session')
                    self.assertEqual(len(evidence['logged_off']), 1)
                    self.assertNotIn('/sap/bc/adt/discovery', evidence['paths'])
                    control['mapped_user'] = 'DEVELOPER'
                    self.assertTrue(tool_succeeded(client.discover(4)))
                self.assertEqual(client.process.returncode, 0)
                self.assertCountEqual(evidence['issued'], evidence['logged_off'])
                self.assert_private_output(client, evidence)

    def test_running_mcp_rejects_changed_mapping_after_reauthentication(self):
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            control = {}
            with https_peer(realm, control=control) as (port, certificate, evidence):
                args, environment = client_settings(realm, port, certificate)
                config = realm.directory / 'adt.yaml'
                self.assertIn('  user: DEVELOPER\n', config.read_text())
                config.write_text(config.read_text().replace('  user: DEVELOPER\n', ''))
                with McpProcess(args, environment, realm.directory) as client:
                    self.assertTrue(tool_succeeded(client.discover(2)))
                    control['expire_sessions']()
                    self.assert_tool_error(client.discover(3), 'SAP rejected the authenticated session')
                    discovery_count = evidence['paths'].count('/sap/bc/adt/discovery')
                    control['mapped_user'] = 'OTHER'
                    self.assert_tool_error(client.discover(4), 'identity changed from the first verified user')
                    self.assertEqual(len(evidence['logged_off']), 1,
                                     'Rejected identity session remained live until process exit')
                    self.assertEqual(evidence['paths'].count('/sap/bc/adt/discovery'), discovery_count)
                    self.assert_tool_error(client.discover(5), 'identity changed from the first verified user')
                    self.assertEqual(evidence['paths'].count('/sap/bc/adt/discovery'), discovery_count)
                    self.assertEqual(len(evidence['logged_off']), 2)
                    control['mapped_user'] = 'DEVELOPER'
                    self.assertTrue(tool_succeeded(client.discover(6)), 'Corrected mapping did not recover')
                    self.assertIsNone(client.process.poll())
                self.assertEqual(client.process.returncode, 0)
                self.assertEqual(evidence['identities'], [realm.client_principal] * 4)
                self.assertEqual(len(evidence['expired']), 1)
                self.assertEqual(len(evidence['logged_off']), 3)
                self.assertCountEqual(evidence['issued'], evidence['expired'] + evidence['logged_off'])
                self.assert_private_output(client, evidence)



if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--binary', required=True, type=Path)
    arguments, remaining = parser.parse_known_args()
    BINARY = arguments.binary.resolve()
    unittest.main(argv=[__file__, *remaining])
