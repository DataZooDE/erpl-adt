"""Native Apple initiator against a separate MIT acceptor and disposable KDC.

This is provider interoperability acceptance, not real SAP acceptance. The C++
peer must link Apple's GSS.framework; Python must link Homebrew MIT Kerberos.
"""
import argparse
import os
import shutil
from pathlib import Path
import unittest
from unittest.mock import patch

import test_negotiate_provider as provider


class AppleProviderTests(provider.ProviderTests):
    def test_explicit_file_cache_accepts_prefixed_and_plain_path(self):
        with provider.ProviderRealm() as realm, patch.dict(os.environ, realm.environment):
            path = str(realm.directory / 'client.ccache')
            colon_path = str(realm.directory / 'client:alias.ccache')
            shutil.copyfile(path, colon_path)
            Path(colon_path).chmod(0o600)
            for cache_name in ('FILE:' + path, path, colon_path):
                with self.subTest(cache_form='prefixed' if cache_name.startswith('FILE:') else
                                  'absolute-colon' if ':' in cache_name else 'plain'):
                    with self.peer(realm, environment={'KRB5CCNAME': cache_name}) as process:
                        response = self.receive(process)
                        self.assertTrue(response.get('ready'), response.get('error', 'No provider response'))
                        first = self.step(process)
                        self.assertNotIn('error', first)
                        self.assertTrue(first.get('token'), 'Selected cache failed during the first token step')

    def test_missing_cache_cannot_use_available_client_keytab(self):
        with provider.ProviderRealm() as realm, patch.dict(os.environ, realm.environment):
            # This keytab is usable: the realm used it to obtain the initial TGT.
            # Remove that TGT, leave the keytab available, then exercise both modes.
            (realm.directory / 'client.ccache').unlink()
            for cache_name in (realm.environment['KRB5CCNAME'], str(realm.directory / 'client.ccache')):
                environment = {'KRB5_CLIENT_KTNAME': 'FILE:' + str(realm.directory / 'client.keytab'),
                               'KRB5CCNAME': cache_name}
                for mode in (None, 'tls'):
                    with self.peer(realm, environment=environment, mode=mode) as process:
                        response = self.receive(process)
                        self.assertIn('Kerberos credentials are unavailable', response.get('error', ''))
                        self.assertNotIn('token', response)
            self.assertFalse((realm.directory / 'client.ccache').exists(),
                             'Provider recreated a ticket cache from the client keytab')

    def test_native_acceptor_exchange_and_binding_negative_control(self):
        # One realm per process: Apple's acceptor caches its keytab path. A
        # matched-binding positive paired with a mismatched-binding rejection
        # verifies binding without relying on MIT's channel_bound result flag.
        with provider.ProviderRealm() as realm, patch.dict(os.environ, realm.environment):
            for mode in (None, 'tls'):
                with self.subTest(policy=mode or 'mutual'):
                    with self.peer(realm, mode=mode) as process:
                        self.assertTrue(self.receive(process).get('ready'))
                        first = self.step(process)
                        self.assertNotIn('error', first)
                        self.assert_kerberos_offer(bytes.fromhex(first['token']))
                        server = provider.gssapi.SecurityContext(usage='accept',
                            channel_bindings=provider.ChannelBindings(
                                application_data=b'tls-server-end-point:' + provider.BINDING))
                        reply = server.step(bytes.fromhex(first['token']))
                        if mode is None:
                            self.assertFalse(first['complete'])
                            self.assertTrue(reply)
                            final = self.step(process, reply)
                            self.assertNotIn('error', final)
                            self.assertTrue(final['complete'])
                            self.assertTrue(final['mutual'])
                            self.assertTrue(final['kerberos'])
                        else:
                            self.assertTrue(first['complete'])
                            self.assertFalse(first['mutual'])
                            self.assertFalse(reply)
                        self.assertTrue(server.complete)
                        self.assertEqual(str(server.target_name), realm.service_principal)
                        self.assertEqual(str(server.initiator_name), realm.client_principal)
                        self.assertEqual(server.mech, provider.gssapi.MechType.kerberos)
                        self.assertIsNone(server.delegated_creds)
                        self.assertIn('error', self.step(process))
                    with self.peer(realm, mode=mode) as process:
                        self.assertTrue(self.receive(process).get('ready'))
                        first = self.step(process)
                        self.assertNotIn('error', first)
                        server = provider.gssapi.SecurityContext(usage='accept',
                            channel_bindings=provider.ChannelBindings(application_data=b'wrong'))
                        with self.assertRaises(provider.gssapi.exceptions.BadChannelBindingsError):
                            server.step(bytes.fromhex(first['token']))
                            _ = server.complete

    def assert_kerberos_offer(self, token):
        # Raw initial Kerberos GSS token: application tag, exact outer length,
        # Kerberos mechanism OID, then AP-REQ token identifier. No SPNEGO/NTLM.
        self.assertGreaterEqual(len(token), 15)
        self.assertEqual(token[0], 0x60)
        length = token[1]
        offset = 2
        if length & 128:
            count = length & 127
            self.assertTrue(0 < count <= 4)
            self.assertGreaterEqual(len(token), offset + count)
            length = int.from_bytes(token[offset:offset + count], 'big')
            offset += count
        self.assertEqual(length, len(token) - offset)
        self.assertEqual(token[offset:offset + 13], bytes.fromhex('06092a864886f7120102020100'))


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--peer', required=True, type=Path)
    parser.add_argument('--native-acceptor', action='store_true')
    args = parser.parse_args()
    provider.PEER = args.peer.resolve()
    names = ('test_native_acceptor_exchange_and_binding_negative_control',) if args.native_acceptor else (
        'test_real_mutual_spnego_with_channel_binding',
        'test_missing_cache_cannot_use_available_client_keytab',
        'test_explicit_file_cache_accepts_prefixed_and_plain_path',
        'test_mismatched_binding_is_rejected_by_real_acceptor',
        'test_spnego_ntlm_selection_and_corrupt_server_proof_fail_closed',
        'test_explicit_tls_mode_uses_complete_raw_kerberos_without_mutual_or_delegation',
    )
    suite = unittest.TestSuite(AppleProviderTests(name) for name in names)
    result = unittest.TextTestRunner(verbosity=2).run(suite)
    raise SystemExit(0 if result.wasSuccessful() else 1)
