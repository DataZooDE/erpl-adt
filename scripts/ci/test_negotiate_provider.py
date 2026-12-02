"""Real C++ provider / MIT acceptor tests; not HTTP or SAP product acceptance.

uv run --no-project --with gssapi==1.12.0 python scripts/ci/test_negotiate_provider.py --peer PATH
"""
import argparse
from contextlib import contextmanager
import json
import os
from pathlib import Path
import select
import subprocess
import sys
import time
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import gssapi
from gssapi.raw import ChannelBindings
from negotiate_realm import KerberosRealm

PEER = None
BINDING = bytes(range(32))


class ProviderRealm(KerberosRealm):
    service_principal = 'HTTP/Sap.MixedCase.erpl118.test@ERPL118.TEST'

    def __init__(self):
        super().__init__(forwardable=True)


class ProviderTests(unittest.TestCase):
    @contextmanager
    def peer(self, realm, principal=None, environment=None, binding=BINDING, mode=None):
        process = subprocess.Popen([str(PEER), principal or realm.service_principal, binding.hex(),
                                    *([mode] if mode else [])],
                                   env={**os.environ, **realm.environment, **(environment or {})},
                                   stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                   stderr=subprocess.DEVNULL, text=True, bufsize=1)
        try:
            yield process
        finally:
            process.stdin.close()
            try:
                process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait(timeout=5)
            process.stdout.close()

    def receive(self, process):
        ready, _, _ = select.select([process.stdout], [], [], 10)
        self.assertTrue(ready, 'Provider response timed out')
        line = process.stdout.readline()
        self.assertTrue(line, 'Provider exited without response')
        return json.loads(line)

    def step(self, process, token=None):
        process.stdin.write(json.dumps({'token': token.hex() if token is not None else None}) + '\n')
        process.stdin.flush()
        return self.receive(process)

    def assert_kerberos_offer(self, token):
        def children(data):
            result = []
            offset = 0
            while offset < len(data):
                self.assertLess(offset + 1, len(data), 'Truncated DER token')
                tag, length = data[offset], data[offset + 1]
                offset += 2
                if length & 128:
                    count = length & 127
                    self.assertTrue(0 < count <= 4 and offset + count <= len(data), 'Invalid DER length')
                    length = int.from_bytes(data[offset:offset + count], 'big')
                    offset += count
                self.assertLessEqual(offset + length, len(data), 'Truncated DER value')
                result.append((tag, data[offset:offset + length]))
                offset += length
            return result
        def unwrap(data, tag):
            values = children(data)
            self.assertTrue(len(values) == 1 and values[0][0] == tag, 'Unexpected SPNEGO framing')
            return values[0][1]
        wrapper = children(unwrap(token, 0x60))
        self.assertTrue(len(wrapper) == 2 and wrapper[0] == (6, bytes.fromhex('2b0601050502')),
                        'Initial token is not SPNEGO')
        self.assertEqual(wrapper[1][0], 0xa0)
        fields = children(unwrap(wrapper[1][1], 0x30))
        mechanisms = [value for tag, value in fields if tag == 0xa0]
        self.assertEqual(len(mechanisms), 1)
        offered = children(unwrap(mechanisms[0], 0x30))
        self.assertTrue(offered == [(6, bytes.fromhex('2a864886f712010202'))],
                        'Provider did not offer exactly the Kerberos mechanism')

    def authenticate(self, realm):
        with self.peer(realm) as process:
            self.authenticate_peer(realm, process)

    def authenticate_peer(self, realm, process, binding=BINDING):
        self.assertTrue(self.receive(process).get('ready'), 'Provider creation failed')
        first = self.step(process)
        self.assertNotIn('error', first, 'Initial Kerberos step failed')
        self.assertFalse(first['complete'])
        self.assert_kerberos_offer(bytes.fromhex(first['token']))
        server = gssapi.SecurityContext(usage='accept', channel_bindings=ChannelBindings(
            application_data=b'tls-server-end-point:' + binding))
        reply = server.step(bytes.fromhex(first['token']))
        final = self.step(process, reply)
        self.assertNotIn('error', final, 'Final Kerberos step failed')
        self.assertTrue(final['complete'])
        self.assertTrue(final['mutual'])
        self.assertTrue(final['kerberos'])
        self.assertFalse(final['delegated'])
        self.assertTrue(server.complete)
        self.assertIn(gssapi.RequirementFlag.channel_bound, server.actual_flags)
        self.assertEqual(str(server.target_name), realm.service_principal)
        self.assertEqual(str(server.initiator_name), realm.client_principal)
        self.assertEqual(server.mech, gssapi.MechType.kerberos)
        self.assertIsNone(server.delegated_creds)
        self.assertIn('error', self.step(process), 'Completed context was reusable')


    def test_real_mutual_spnego_with_channel_binding(self):
        with ProviderRealm() as realm, patch.dict(os.environ, realm.environment):
            self.authenticate(realm)

    def test_explicit_tls_mode_uses_complete_raw_kerberos_without_mutual_or_delegation(self):
        with ProviderRealm() as realm, patch.dict(os.environ, realm.environment):
            with self.peer(realm, mode='tls') as process:
                self.assertTrue(self.receive(process).get('ready'))
                first = self.step(process)
                self.assertNotIn('error', first)
                self.assertTrue(first['complete'], 'TLS mode must complete rather than disguise incomplete SPNEGO')
                self.assertTrue(first['kerberos'])
                self.assertFalse(first['mutual'])
                self.assertFalse(first['delegated'])
                server = gssapi.SecurityContext(usage='accept', channel_bindings=ChannelBindings(
                    application_data=b'tls-server-end-point:' + BINDING))
                proof = server.step(bytes.fromhex(first['token']))
                self.assertFalse(proof)
                self.assertTrue(server.complete)
                self.assertEqual(server.mech, gssapi.MechType.kerberos)
                self.assertEqual(str(server.target_name), realm.service_principal)
                self.assertEqual(str(server.initiator_name), realm.client_principal)
                self.assertIn(gssapi.RequirementFlag.channel_bound, server.actual_flags)
                self.assertNotIn(gssapi.RequirementFlag.mutual_authentication, server.actual_flags)
                self.assertIsNone(server.delegated_creds)
                self.assertIn('error', self.step(process), 'Completed context was reusable')

    def test_tls_mode_preserves_missing_ticket_wrong_spn_and_binding_failures(self):
        with ProviderRealm() as realm, patch.dict(os.environ, realm.environment):
            scenarios = [
                ({'KRB5CCNAME': 'FILE:' + str(realm.directory / 'missing.ccache'),
                  'KRB5_CLIENT_KTNAME': 'FILE:' + str(realm.directory / 'client.keytab')}, None,
                 'Kerberos credentials are unavailable'),
                ({}, 'HTTP/wrong.example.test@' + realm.name, 'Kerberos service principal was not found'),
            ]
            for environment, principal, expected in scenarios:
                with self.peer(realm, principal, environment, mode='tls') as process:
                    ready = self.receive(process)
                    outcome = self.step(process) if ready.get('ready') else ready
                    self.assertIn(expected, outcome.get('error', ''))
                    self.assertNotIn('token', outcome)
            with self.peer(realm, mode='tls') as process:
                self.assertTrue(self.receive(process).get('ready'))
                first = self.step(process)
                self.assertTrue(first.get('complete'))
                server = gssapi.SecurityContext(usage='accept', channel_bindings=ChannelBindings(application_data=b'wrong'))
                with self.assertRaises(gssapi.exceptions.BadChannelBindingsError):
                    server.step(bytes.fromhex(first['token']))
                    _ = server.complete

    def test_mismatched_binding_is_rejected_by_real_acceptor(self):
        with ProviderRealm() as realm, patch.dict(os.environ, realm.environment), self.peer(realm) as process:
            self.assertTrue(self.receive(process).get('ready'))
            first = self.step(process)
            self.assertNotIn('error', first, 'Initial Kerberos step failed')
            server = gssapi.SecurityContext(usage='accept', channel_bindings=ChannelBindings(application_data=b'wrong'))
            with self.assertRaises(gssapi.exceptions.BadChannelBindingsError):
                server.step(bytes.fromhex(first['token']))
                _ = server.complete  # SPNEGO can defer its error while returning a reject token.

    def test_missing_expired_and_wrong_target_fail_then_new_credentials_work(self):
        with ProviderRealm() as realm, patch.dict(os.environ, realm.environment):
            scenarios = [
                ({'KRB5CCNAME': 'FILE:' + str(realm.directory / 'missing.ccache'),
                  'KRB5_CLIENT_KTNAME': 'FILE:' + str(realm.directory / 'client.keytab')}, None, 'Kerberos credentials are unavailable'),
                ({}, 'HTTP/wrong.example.test@' + realm.name, 'Kerberos service principal was not found'),
            ]
            for environment, principal, expected_code in scenarios:
                with self.peer(realm, principal, environment) as process:
                    ready = self.receive(process)
                    outcome = self.step(process) if ready.get('ready') else ready
                    self.assertIn('error', outcome, 'Missing ticket/wrong SPN unexpectedly authenticated')
                    self.assertIn(expected_code, outcome['error'])
            realm.acquire_ticket(lifetime='1s')
            time.sleep(3)
            with self.peer(realm, environment={'KRB5_CLIENT_KTNAME': 'FILE:' + str(realm.directory / 'client.keytab')}) as process:
                ready = self.receive(process)
                outcome = self.step(process) if ready.get('ready') else ready
                self.assertIn('error', outcome, 'Expired ticket unexpectedly authenticated')
                self.assertIn('Kerberos ticket has expired', outcome['error'])
            realm.acquire_ticket()
            self.authenticate(realm)

    def test_new_context_in_same_process_observes_ticket_renewal(self):
        with ProviderRealm() as realm, patch.dict(os.environ, realm.environment), self.peer(realm) as process:
            self.authenticate_peer(realm, process)
            realm.acquire_ticket(lifetime='1s')
            time.sleep(3)
            process.stdin.write('{"reset":true}\n')
            process.stdin.flush()
            ready = self.receive(process)
            failed = self.step(process) if ready.get('ready') else ready
            self.assertIn('error', failed, 'New context reused expired credentials')
            self.assertIn('Kerberos ticket has expired', failed['error'])
            realm.acquire_ticket()
            process.stdin.write('{"reset":true}\n')
            process.stdin.flush()
            self.authenticate_peer(realm, process)
            for _ in range(3):
                process.stdin.write('{"reset":true}\n')
                process.stdin.flush()
                self.authenticate_peer(realm, process)

    def test_spnego_ntlm_selection_and_corrupt_server_proof_fail_closed(self):
        def der(tag, payload):
            self.assertLess(len(payload), 128)
            return bytes((tag, len(payload))) + payload
        # NegTokenResp selecting NTLM, even though the client only offered Kerberos.
        ntlm_oid = bytes.fromhex('2b06010401823702020a')
        ntlm_selection = der(0xa1, der(0x30,
            der(0xa0, der(0x0a, b'\x01')) + der(0xa1, der(0x06, ntlm_oid))))
        with ProviderRealm() as realm, patch.dict(os.environ, realm.environment):
            for token in (ntlm_selection, b'not-a-kerberos-proof'):
                with self.peer(realm) as process:
                    self.assertTrue(self.receive(process).get('ready'))
                    self.assertNotIn('error', self.step(process))
                    rejected = self.step(process, token)
                    self.assertIn('error', rejected, 'Invalid mechanism/proof was accepted')
                    self.assertNotIn('token', rejected, 'Failure emitted credential token')
                    self.assertIn('error', self.step(process), 'Failed context was reusable')

    def test_fixture_can_delegate_but_provider_never_does(self):
        with ProviderRealm() as realm, patch.dict(os.environ, realm.environment):
            target = gssapi.Name(realm.service_principal, gssapi.NameType.kerberos_principal)
            for delegation_flag in (gssapi.RequirementFlag.delegate_to_peer, gssapi.RequirementFlag.ok_as_delegate):
                client = gssapi.SecurityContext(name=target, mech=gssapi.MechType.kerberos,
                    flags=[gssapi.RequirementFlag.mutual_authentication, delegation_flag])
                server = gssapi.SecurityContext(usage='accept')
                client.step(server.step(client.step()))
                self.assertTrue(server.complete)
                self.assertIsNotNone(server.delegated_creds, 'Fixture cannot detect accidental delegation')
            self.authenticate(realm)

    def test_binary_binding_sizes(self):
        with ProviderRealm() as realm, patch.dict(os.environ, realm.environment):
            for size in (28, 32, 48, 64):
                binding = bytes(range(size))  # Includes NUL, not representable as plain argv text.
                with self.peer(realm, binding=binding) as process:
                    self.authenticate_peer(realm, process, binding)

    def test_valid_proof_from_different_session_is_rejected(self):
        with ProviderRealm() as realm, patch.dict(os.environ, realm.environment):
            with self.peer(realm) as first, self.peer(realm) as second:
                self.assertTrue(self.receive(first).get('ready'))
                self.assertTrue(self.receive(second).get('ready'))
                first_token = self.step(first)
                second_token = self.step(second)
                self.assertTrue(first_token['token'] != second_token['token'], 'Contexts reused an AP-REQ')
                server = gssapi.SecurityContext(usage='accept', channel_bindings=ChannelBindings(
                    application_data=b'tls-server-end-point:' + BINDING))
                proof = server.step(bytes.fromhex(second_token['token']))
                self.assertTrue(server.complete)
                self.assertTrue(self.step(second, proof).get('complete'), 'Control proof did not verify')
                rejected = self.step(first, proof)
                self.assertIn('error', rejected, 'Wrong-session cryptographic proof was accepted')
                self.assertNotIn('token', rejected)

    def test_unreachable_kdc_reports_network_remediation(self):
        with ProviderRealm() as realm, patch.dict(os.environ, realm.environment):
            realm._stop_kdc()
            with self.peer(realm) as process:
                ready = self.receive(process)
                failed = self.step(process) if ready.get('ready') else ready
                self.assertIn('KDC is unreachable', failed.get('error', ''))
                self.assertIn('VPN', failed['error'])

    @unittest.skipUnless(sys.platform == "linux", "Linux-only optional dlopen runtime contract; macOS links MIT statically")
    def test_runtime_is_optional_and_missing_symbols_fail_actionably(self):
        dependencies = subprocess.check_output(['ldd', str(PEER)], text=True)
        self.assertNotIn('libgssapi', dependencies)
        self.assertNotIn('libkrb5', dependencies)
        realm = SimpleNamespace(service_principal='HTTP/sap.example.test@EXAMPLE.TEST', environment={})
        with tempfile.TemporaryDirectory(prefix='erpl118-no-gss-') as directory:
            library = Path(directory) / 'libgssapi_krb5.so.2'
            subprocess.run(['cc', '-shared', '-fPIC', '-x', 'c', '-', '-o', str(library)],
                           input='int no_gss_api(void) { return 0; }', text=True, check=True,
                           capture_output=True, timeout=30)
            with self.peer(realm, environment={'LD_LIBRARY_PATH': directory}) as process:
                response = self.receive(process)
                self.assertIn('runtime is unavailable', response.get('error', ''))

    def test_invalid_principal_and_missing_binding_fail_before_credentials(self):
        realm = SimpleNamespace(service_principal='HTTP/sap.example.test@EXAMPLE.TEST', environment={})
        for principal in ('HTTP/host', 'host@REALM', 'HTTP/@REALM', 'HTTP/host@',
                          'HTTP/host@REALM@OTHER', 'HTTP/host/extra@REALM', 'HTTP/ho st@REALM'):
            with self.peer(realm, principal=principal) as process:
                self.assertIn('explicit HTTP/', self.receive(process).get('error', ''))
        for binding in (b'', b'x' * 65):
            with self.peer(realm, binding=binding) as process:
                self.assertIn('verified TLS endpoint digest', self.receive(process).get('error', ''))


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--peer', required=True, type=Path)
    args, remaining = parser.parse_known_args()
    PEER = args.peer.resolve()
    unittest.main(argv=[__file__, *remaining])
