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
import threading
import unittest
from unittest.mock import patch

import gssapi
from gssapi.raw import ChannelBindings
from cryptography import x509
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import rsa
from cryptography.x509.oid import NameOID
from negotiate_realm import KerberosRealm

BINARY = None
ROOT = Path(__file__).resolve().parents[2]


@contextmanager
def https_peer(realm, wrong_binding=False):
    key = rsa.generate_private_key(public_exponent=65537, key_size=2048)
    name = x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, 'ERPL118 HTTPS fixture')])
    now = datetime.now(timezone.utc)
    certificate = (x509.CertificateBuilder().subject_name(name).issuer_name(name)
                   .public_key(key.public_key()).serial_number(x509.random_serial_number())
                   .not_valid_before(now - timedelta(minutes=1)).not_valid_after(now + timedelta(hours=1))
                   .add_extension(x509.BasicConstraints(ca=True, path_length=None), critical=True)
                   .add_extension(x509.SubjectAlternativeName([x509.IPAddress(ipaddress.ip_address('127.0.0.1'))]), critical=False)
                   .sign(key, hashes.SHA256()))
    cert_path, key_path = realm.directory / 'https.pem', realm.directory / 'https.key'
    cert_path.write_bytes(certificate.public_bytes(serialization.Encoding.PEM))
    key_path.write_bytes(key.private_bytes(serialization.Encoding.PEM, serialization.PrivateFormat.PKCS8,
                                           serialization.NoEncryption()))
    key_path.chmod(0o600)
    binding = bytes(32) if wrong_binding else certificate.fingerprint(hashes.SHA256())
    evidence = {'identities': [], 'errors': [], 'paths': [], 'tokens': [], 'basic': False, 'issued': [], 'logged_off': []}
    sessions = set()
    session_lock = threading.Lock()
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
            self.end_headers()
            self.wfile.write(body)

        def do_GET(self):
            evidence['paths'].append(self.path)
            authorization = self.headers.get('Authorization')
            headers = {}
            session_id = None
            if authorization:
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
                    session_id = secrets.token_hex(24)
                    with session_lock:
                        sessions.add(session_id)
                        evidence['issued'].append(session_id)
                    headers['Set-Cookie'] = 'SAP_SESSIONID_TST_001=' + session_id + '; Secure; HttpOnly; Path=/'
                    self.proof_header = headers.get('WWW-Authenticate')
                except Exception:
                    evidence['errors'].append('Kerberos acceptor rejected exchange')
                    self.reply(403)
                    return
            else:
                cookie = SimpleCookie(self.headers.get('Cookie', '')).get('SAP_SESSIONID_TST_001')
                session_id = cookie.value if cookie else None
                with session_lock:
                    authenticated = session_id in sessions
                if not authenticated:
                    self.reply(401, headers={'WWW-Authenticate': 'Negotiate', 'Set-Cookie': 'route=fixture; Secure; Path=/'})
                    return
            if getattr(self, 'proof_header', None):
                headers['WWW-Authenticate'] = self.proof_header
            if self.path.startswith('/sap/bc/adt/core/http/systeminformation'):
                headers['Content-Type'] = 'application/vnd.sap.adt.core.http.systeminformation.v1+json'
                body = json.dumps({'userName': 'DEVELOPER', 'client': '001'}).encode()
            elif self.path.startswith('/sap/bc/adt/discovery'):
                headers['Content-Type'] = 'application/atomsvc+xml'
                body = discovery
            elif self.path.startswith('/sap/public/bc/icf/logoff'):
                with session_lock:
                    sessions.remove(session_id)
                    evidence['logged_off'].append(session_id)
                headers['Set-Cookie'] = 'SAP_SESSIONID_TST_001=; Max-Age=0; Path=/'
                body = b''
            else:
                self.reply(404)
                return
            self.reply(200, body, headers)

    server = ThreadingHTTPServer(('127.0.0.1', 0), Handler)
    server.daemon_threads = True
    tls = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    tls.load_cert_chain(cert_path, key_path)
    server.socket = tls.wrap_socket(server.socket, server_side=True)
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


class NegotiateHttpTests(unittest.TestCase):
    def test_cli_and_mcp_use_real_mutual_kerberos_over_verified_https(self):
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            with https_peer(realm) as (port, certificate, evidence):
                args, environment = client_settings(realm, port, certificate)
                cli = subprocess.run([*args, '--json', 'discover', 'services'], env=environment, cwd=realm.directory,
                                     capture_output=True, text=True, timeout=20)
                self.assertEqual(cli.returncode, 0, 'Actual CLI discovery did not authenticate successfully')
                self.assertTrue(json.loads(cli.stdout))
                requests = [
                    {'jsonrpc': '2.0', 'id': 1, 'method': 'initialize', 'params': {
                        'protocolVersion': '2025-06-18', 'capabilities': {},
                        'clientInfo': {'name': 'negotiate-acceptance', 'version': '1'}}},
                    {'jsonrpc': '2.0', 'method': 'notifications/initialized'},
                    {'jsonrpc': '2.0', 'id': 2, 'method': 'tools/call',
                     'params': {'name': 'adt_discover', 'arguments': {}}},
                    {'jsonrpc': '2.0', 'id': 3, 'method': 'tools/call',
                     'params': {'name': 'adt_discover', 'arguments': {}}},
                ]
                mcp = subprocess.run([*args, 'mcp'], env=environment, cwd=realm.directory,
                    input=''.join(json.dumps(request) + '\n' for request in requests),
                    capture_output=True, text=True, timeout=20)
                self.assertEqual(mcp.returncode, 0, 'MCP process failed')
                responses = [json.loads(line) for line in mcp.stdout.splitlines() if line.strip()]
                for request_id in (2, 3):
                    discovered = next(response for response in responses if response.get('id') == request_id)
                    self.assertIn('result', discovered)
                    self.assertFalse(discovered['result'].get('isError', False))
                doctor = subprocess.run([*(arg for arg in args if arg != '-vv'), 'doctor', '--json'], env=environment, cwd=realm.directory,
                    capture_output=True, text=True, timeout=20)
                report = json.loads(doctor.stdout)
                self.assertEqual(doctor.returncode, 0, 'Doctor failed: ' + str([
                    c for c in report['checks'] if c['status'] == 'failed']))
                self.assertTrue(report['ok'])
                self.assertEqual(next(c for c in report['checks'] if c['stage'] == 'authentication_mode')['detail'], 'negotiate')
                self.assertEqual(evidence['identities'], [realm.client_principal] * 3)
                self.assertEqual(evidence['errors'], [])
                self.assertFalse(evidence['basic'])
                self.assertEqual(len(evidence['logged_off']), 3)
                self.assertTrue(set(evidence['issued']) == set(evidence['logged_off']), 'Not every issued session was logged off')
                self.assertTrue('Negotiate authentication probe' in cli.stderr, 'CLI probe trace missing')
                self.assertTrue('Negotiate authentication probe' in mcp.stderr, 'MCP probe trace missing')
                self.assertTrue('<redacted>' in cli.stderr, 'CLI verbose logging was not exercised')
                self.assertTrue('<redacted>' in mcp.stderr, 'MCP verbose logging was not exercised')
                for token in evidence['tokens']:
                    self.assertFalse(token in cli.stdout + cli.stderr + mcp.stdout + mcp.stderr + doctor.stdout + doctor.stderr,
                                     'Authentication token appeared in process output')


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



if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--binary', required=True, type=Path)
    arguments, remaining = parser.parse_known_args()
    BINARY = arguments.binary.resolve()
    unittest.main(argv=[__file__, *remaining])
