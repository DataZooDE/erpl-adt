"""Native Apple initiator against a separate MIT acceptor and disposable KDC.

This is provider interoperability acceptance, not real SAP acceptance. The C++
peer must link Apple's GSS.framework; Python must link Homebrew MIT Kerberos.
"""
import argparse
from pathlib import Path
import unittest

import test_negotiate_provider as provider


class AppleProviderTests(provider.ProviderTests):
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
    args = parser.parse_args()
    provider.PEER = args.peer.resolve()
    suite = unittest.TestSuite(AppleProviderTests(name) for name in (
        'test_real_mutual_spnego_with_channel_binding',
        'test_explicit_tls_mode_uses_complete_raw_kerberos_without_mutual_or_delegation',
    ))
    result = unittest.TextTestRunner(verbosity=2).run(suite)
    raise SystemExit(0 if result.wasSuccessful() else 1)
