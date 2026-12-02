"""macOS cache selection regressions for the shared MIT provider.

The full exchange suite is test_negotiate_provider.py; native API: collection
switching and real SAP acceptance are separate required gates.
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



if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--peer', required=True, type=Path)
    args = parser.parse_args()
    provider.PEER = args.peer.resolve()
    names = (
        'test_missing_cache_cannot_use_available_client_keytab',
        'test_explicit_file_cache_accepts_prefixed_and_plain_path',
    )
    suite = unittest.TestSuite(AppleProviderTests(name) for name in names)
    result = unittest.TextTestRunner(verbosity=2).run(suite)
    raise SystemExit(0 if result.wasSuccessful() else 1)
