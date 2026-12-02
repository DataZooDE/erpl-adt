"""Controlled-peer validation of the real-server session invalidation probe.

This regression is not itself SAP acceptance. The same probe is also run against
the approved local SAP endpoint, with only its own session cookie in memory.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import unittest
from unittest.mock import patch

from negotiate_realm import KerberosRealm
from test_negotiate_http import https_peer, SOURCE_URI, SOURCE, client_settings

PEER = None


class SessionInvalidation(unittest.TestCase):
    def run_peer(self, fail_logoff=False, marker=SOURCE, ignore_logoff=False, tls=False, auxiliary_cookies=False, deletion_cookie=False, late_cookie=False, sso_fallback=False, drop_sso=False, security_requires_sso=False):
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            with https_peer(realm, control={'fail_logoff': fail_logoff,
                                           'ignore_logoff': ignore_logoff,
                                           'omit_final_proof': tls, 'inventory_cookies': auxiliary_cookies, 'inventory_deletion': deletion_cookie,
                                           'inventory_after_logoff': late_cookie, 'sso_fallback': sso_fallback,
                                           'security_requires_sso': security_requires_sso}) as (port, certificate, evidence):
                _, environment = client_settings(realm, port, certificate)
                profile = realm.directory / 'invalidation.yaml'
                # JSON is a YAML subset. No client password/keytab in the profile.
                profile.write_text(json.dumps({'connection': {
                    'host': '127.0.0.1', 'port': port, 'https': True,
                    'auth': 'negotiate', 'client': '001', 'user': 'DEVELOPER',
                    'negotiate_server_auth': 'tls' if tls else 'kerberos-mutual',
                    'kerberos_principal': realm.service_principal,
                    'ca_certificate': str(certificate)}}))
                arguments = [str(PEER), str(profile), SOURCE_URI, marker]
                if drop_sso: arguments.append('--drop-sso-after-logoff')
                result = subprocess.run(arguments,
                    env=environment, capture_output=True, text=True, timeout=40)
                report = json.loads(result.stdout)
                self.assertNotIn('SAP_SESSIONID_', result.stdout)
                for secret in evidence['issued'] + evidence['tokens']:
                    self.assertNotIn(secret, result.stdout + result.stderr)
                self.assertFalse(evidence['basic'])
                self.assertNotIn('private-inventory-cookie', result.stdout + result.stderr)
                self.assertNotIn('private-cookie-name', result.stdout + result.stderr)
                if not fail_logoff and not ignore_logoff:
                    self.assertCountEqual(evidence['issued'], evidence['logged_off'])
                return result.returncode, report

    def test_same_mcp_recovers_after_real_peer_invalidates_its_session(self):
        code, report = self.run_peer()
        self.assertEqual(code, 0, report)
        self.assertTrue(report['verified'], report)
        self.assertTrue(report['checks']['no_automatic_replay'])
        self.assertTrue(report['checks']['same_mcp_source_after_reauthentication'])
        self.assertTrue(report['checks']['final_session_logged_off'])
        self.assertTrue(report['checks']['other_session_unchanged'])
        self.assertTrue(report['checks']['healthy_reused_session_before_logoff'])

    def test_cookie_inventory_is_boolean_only_and_observational(self):
        code, report = self.run_peer(auxiliary_cookies=True)
        self.assertEqual(code, 0, report)
        expected = {'security_session': True, 'sso_ticket': True,
                    'context': False, 'other': True}
        self.assertTrue(report['cookie_inventory']['post_logoff_observed'])
        self.assertEqual(report['cookie_inventory']['received'], expected)
        self.assertEqual(report['cookie_inventory']['post_logoff_sent'], expected)
        self.assertNotIn('private-inventory-cookie', json.dumps(report))
        self.assertNotIn('private-cookie-name', json.dumps(report))

    def test_cookie_deletions_are_not_reported_as_credentials(self):
        code, report = self.run_peer(deletion_cookie=True)
        self.assertEqual(code, 0, report)
        self.assertFalse(report['cookie_inventory']['received']['sso_ticket'])
        self.assertFalse(report['cookie_inventory']['post_logoff_sent']['sso_ticket'])

    def test_final_logoff_cookies_do_not_change_baseline_inventory(self):
        code, report = self.run_peer(late_cookie=True)
        self.assertEqual(code, 0, report)
        self.assertFalse(report['cookie_inventory']['received']['sso_ticket'])
        self.assertFalse(report['cookie_inventory']['post_logoff_sent']['sso_ticket'])

    def test_absent_sso_cookie_is_not_inferred(self):
        code, report = self.run_peer()
        self.assertEqual(code, 0, report)
        self.assertFalse(report['cookie_inventory']['received']['sso_ticket'])
        self.assertFalse(report['cookie_inventory']['post_logoff_sent']['sso_ticket'])

    def test_sso_fallback_alone_does_not_prove_kerberos_reauthentication(self):
        code, report = self.run_peer(auxiliary_cookies=True, sso_fallback=True)
        self.assertEqual(code, 1, report)
        self.assertFalse(report['checks']['stale_session_rejected'])
        self.assertFalse(report['checks']['new_authentication_exchange'])

    def test_explicit_sso_loss_recovers_after_server_logoff(self):
        code, report = self.run_peer(auxiliary_cookies=True, sso_fallback=True, drop_sso=True)
        self.assertEqual(code, 0, report)
        self.assertTrue(report['verified'])
        self.assertTrue(all(report['fault_injection'].values()))
        self.assertFalse(report['cookie_inventory']['post_logoff_sent']['sso_ticket'])
        self.assertTrue(report['cookie_inventory']['post_logoff_sent']['security_session'])

    def test_requested_sso_loss_requires_actual_supplemental_cookie(self):
        code, report = self.run_peer(drop_sso=True)
        self.assertEqual(code, 1, report)
        self.assertFalse(report['verified'])
        self.assertFalse(report['fault_injection']['applied_once'])

    def test_sso_loss_cannot_hide_ignored_server_logoff(self):
        code, report = self.run_peer(auxiliary_cookies=True, sso_fallback=True,
                                     drop_sso=True, ignore_logoff=True)
        self.assertEqual(code, 1, report)
        self.assertFalse(report['verified'])
        self.assertFalse(report['checks']['stale_session_rejected'])

    def test_cookie_loss_alone_cannot_masquerade_as_server_invalidation(self):
        code, report = self.run_peer(auxiliary_cookies=True, sso_fallback=True,
                                     drop_sso=True, ignore_logoff=True, security_requires_sso=True)
        self.assertEqual(code, 1, report)
        self.assertFalse(report['verified'])
        self.assertFalse(report['fault_injection']['security_cookie_alone_accepted_before_logoff'])

    def test_explicit_tls_policy_matches_live_sap_configuration(self):
        code, report = self.run_peer(tls=True)
        self.assertEqual(code, 0, report)
        self.assertTrue(report['verified'])

    def test_failed_logoff_does_not_count_as_invalidation(self):
        code, report = self.run_peer(fail_logoff=True)
        self.assertEqual(code, 1)
        self.assertFalse(report['verified'])
        self.assertFalse(report['checks']['server_logoff'])
        self.assertTrue(report['checks']['initial_discovery'])

    def test_wrong_source_does_not_count_as_recovered(self):
        code, report = self.run_peer(marker='NOT_THE_EXPECTED_SOURCE')
        self.assertEqual(code, 1)
        self.assertFalse(report['verified'])
        self.assertEqual([key for key, value in report['checks'].items() if not value],
                         ['same_mcp_source_after_reauthentication'])

    def test_successful_logoff_response_without_invalidation_is_rejected(self):
        code, report = self.run_peer(ignore_logoff=True)
        self.assertEqual(code, 1, report)
        self.assertTrue(report['checks']['server_logoff'])
        self.assertFalse(report['checks']['stale_session_rejected'])
        self.assertFalse(report['verified'])


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--peer', required=True, type=Path)
    args, rest = parser.parse_known_args()
    PEER = args.peer.resolve()
    unittest.main(argv=[sys.argv[0], *rest])
