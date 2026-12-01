"""Real macOS API: cache switching and expiry on disposable native CI runners.

Uses Apple's kinit/kswitch/kdestroy with a private MIT realm. Refuses a runner
with preexisting native caches. Cleanup targets only the two test principals.
FILE-cache acceptance and real SAP acceptance remain separate gates.
"""
import argparse
from datetime import datetime, timezone
import json
import os
import re
from pathlib import Path
import subprocess
import sys
import time
import unittest
from unittest.mock import patch

import test_negotiate_provider as provider


class NativeCacheTests(provider.ProviderTests):
    def native(self, command, *args, check=True):
        result = subprocess.run(['/usr/bin/' + command, *args], env=os.environ.copy(),
                                stdin=subprocess.DEVNULL, capture_output=True, text=True, timeout=20)
        if check and result.returncode:
            self.fail(f'Native {command} failed with exit {result.returncode}')
        return result

    def caches(self):
        rows = json.loads(self.native('klist', '--json', '-l').stdout)
        self.assertIsInstance(rows, list)
        return sorted((row['Name'], row['Cache name']) for row in rows)

    def reset_and_authenticate(self, realm, process):
        process.stdin.write('{"reset":true}\n')
        process.stdin.flush()
        self.authenticate_peer(realm, process)

    def tgt_expiry(self, realm):
        document = json.loads(self.native('klist', '--json').stdout)
        self.assertIsInstance(document.get('tickets'), list, 'Native klist omitted ticket list')
        tickets = [ticket for ticket in document['tickets']
                   if ticket['Principal'] == 'krbtgt/' + realm.name + '@' + realm.name]
        self.assertEqual(len(tickets), 1, 'Expected exactly one native realm TGT')
        return datetime.strptime(tickets[0]['Expires'], '%Y%m%d%H%M%S').replace(
            tzinfo=timezone.utc).timestamp()

    def test_native_renewable_ticket_in_same_process(self):
        with provider.ProviderRealm() as realm:
            realm.environment.pop('KRB5CCNAME')
            environment = {**os.environ, **realm.environment, 'LC_ALL': 'C', 'TZ': 'UTC'}
            environment.pop('KRB5CCNAME', None)
            with patch.dict(os.environ, environment, clear=True):
                self.assertEqual(self.caches(), [], 'Refusing to alter preexisting native caches')
                try:
                    self.native('kinit', '-k', '-t', str(realm.directory / 'client.keytab'),
                                '-l', '40s', '-r', '1h', realm.client_principal)
                    acquired = time.monotonic()
                    initial = self.caches()
                    original_expiry = self.tgt_expiry(realm)
                    kdc_log = realm.directory / 'kdc-details.log'
                    original_log = kdc_log.read_text()
                    ticket_target = re.escape(realm.client_principal + ' for krbtgt/' +
                                              realm.name + '@' + realm.name)
                    issued = re.findall(r'AS_REQ[^\n]*ISSUE: authtime (\d+),[^\n]*' +
                                        ticket_target, original_log)
                    self.assertTrue(issued, 'KDC did not record the initial native login')
                    with self.peer(realm) as process:
                        self.authenticate_peer(realm, process)
                        time.sleep(max(0, acquired + 20 - time.monotonic()))
                        self.assertLess(time.monotonic(), acquired + 35,
                                        'Runner missed the ticket renewal window')
                        # Renewal uses the existing renewable TGT; no password or
                        # keytab is supplied to this command.
                        before_renewal = kdc_log.read_text()
                        self.native('kinit', '-R')
                        renewal_log = kdc_log.read_text()[len(before_renewal):]
                        self.assertNotIn('AS_REQ', renewal_log, 'Renewal performed a fresh login')
                        renewed = re.findall(r'TGS_REQ[^\n]*ISSUE: authtime (\d+),[^\n]*' +
                                             ticket_target, renewal_log)
                        self.assertIn(issued[-1], renewed,
                                      'Renewed TGT did not preserve original authentication time')
                        self.assertGreater(self.tgt_expiry(realm), original_expiry,
                                           'Renewal did not extend the native TGT')
                        self.assertEqual(self.caches(), initial)
                        # The original TGT and service ticket are now expired.
                        # Authentication must use the renewed cache, not a held
                        # credential or the service ticket from the first exchange.
                        deadline = time.monotonic() + 45
                        while time.time() < original_expiry + 2:
                            self.assertLess(time.monotonic(), deadline,
                                            'Wall clock did not pass original ticket expiry')
                            time.sleep(0.5)
                        self.assertEqual(self.native('klist', '-t', check=False).returncode, 0)
                        self.reset_and_authenticate(realm, process)
                        self.assertIsNone(process.poll())
                finally:
                    self.native('kdestroy', '-p', realm.client_principal, check=False)
                    self.assertEqual(self.caches(), [], 'Temporary native cache cleanup failed')

    def test_native_expiry_and_reacquisition_in_same_process(self):
        with provider.ProviderRealm() as realm:
            realm.environment.pop('KRB5CCNAME')
            environment = {**os.environ, **realm.environment, 'LC_ALL': 'C'}
            environment.pop('KRB5CCNAME', None)
            keytab = str(realm.directory / 'client.keytab')
            with patch.dict(os.environ, environment, clear=True):
                self.assertEqual(self.caches(), [], 'Refusing to alter preexisting native caches')
                try:
                    self.native('kinit', '-k', '-t', keytab, '-l', '10s',
                                realm.client_principal)
                    initial = self.caches()
                    self.assertEqual(self.native('klist', '-t', check=False).returncode, 0)
                    with self.peer(realm, environment={
                            'KRB5_CLIENT_KTNAME': 'FILE:' + keytab}) as process:
                        self.authenticate_peer(realm, process)
                        # Let the ticket expire in the cache just authenticated
                        # with. Verify the fixture expired independently of the
                        # provider, rather than assuming a sleep proves expiry.
                        deadline = time.monotonic() + 20
                        while self.native('klist', '-t', check=False).returncode == 0:
                            self.assertLess(time.monotonic(), deadline,
                                            'Native ticket did not expire')
                            time.sleep(0.5)
                        time.sleep(2)  # Beyond the fixture's one-second clock skew.
                        self.assertEqual(self.caches(), initial)
                        process.stdin.write('{"reset":true}\n')
                        process.stdin.flush()
                        ready = self.receive(process)
                        failed = self.step(process) if ready.get('ready') else ready
                        self.assertIn('Kerberos ticket has expired', failed.get('error', ''))
                        self.assertNotIn('token', failed, 'Expired cache emitted a token')
                        self.native('kinit', '-k', '-t', keytab, realm.client_principal)
                        self.reset_and_authenticate(realm, process)
                        self.assertIsNone(process.poll())
                        self.assertEqual([name for name, _ in self.caches()],
                                         [realm.client_principal])
                finally:
                    self.native('kdestroy', '-p', realm.client_principal, check=False)
                    self.assertEqual(self.caches(), [], 'Temporary native cache cleanup failed')

    def test_native_default_switches_in_existing_and_new_processes(self):
        with provider.ProviderRealm() as realm:
            first = realm.client_principal
            second = 'other@' + realm.name
            second_keytab = realm.directory / 'other.keytab'
            realm._run('kadmin.local', '-r', realm.name, '-q', f'addprinc -randkey {second}')
            realm._run('kadmin.local', '-r', realm.name, '-q',
                       f'ktadd -k "{second_keytab}" -norandkey {second}')
            # Leave the fixture's FILE ticket on disk but remove its selection.
            # The production peer must discover the native API: primary itself.
            realm.environment.pop('KRB5CCNAME')
            environment = {**os.environ, **realm.environment, 'LC_ALL': 'C'}
            environment.pop('KRB5CCNAME', None)
            with patch.dict(os.environ, environment, clear=True):
                self.assertEqual(self.caches(), [], 'Refusing to alter preexisting native caches')
                try:
                    self.native('kinit', '-k', '-t', str(realm.directory / 'client.keytab'), first)
                    self.native('kinit', '-k', '-t', str(second_keytab), second)
                    initial = self.caches()
                    self.assertEqual(sorted(name for name, _ in initial), sorted((first, second)))
                    self.native('kswitch', '-p', first)
                    with self.peer(realm) as process:
                        pid = process.pid
                        self.authenticate_peer(realm, process)
                        self.assertEqual(self.caches(), initial, 'Exchange changed cache identity/count')
                        self.native('kswitch', '-p', second)
                        realm.client_principal = second
                        self.reset_and_authenticate(realm, process)
                        with self.peer(realm) as separate:
                            self.authenticate_peer(realm, separate)
                        self.assertEqual(self.caches(), initial)
                        self.native('kswitch', '-p', first)
                        realm.client_principal = first
                        self.reset_and_authenticate(realm, process)
                        self.assertEqual(process.pid, pid)
                        self.assertIsNone(process.poll())
                        self.assertEqual(self.caches(), initial)
                finally:
                    for principal in (first, second):
                        self.native('kdestroy', '-p', principal, check=False)
                    self.assertEqual(self.caches(), [], 'Temporary native cache cleanup failed')
                # A usable ambient keytab must not recreate native credentials.
                for mode in (None, 'tls'):
                    with self.peer(realm, mode=mode, environment={
                            'KRB5_CLIENT_KTNAME': 'FILE:' + str(realm.directory / 'client.keytab')}) as process:
                        rejected = self.receive(process)
                        self.assertIn('Kerberos credentials are unavailable', rejected.get('error', ''))
                        self.assertNotIn('token', rejected)
                    self.assertEqual(self.caches(), [])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--peer', required=True, type=Path)
    args = parser.parse_args()
    if sys.platform != 'darwin':
        parser.error('This acceptance test requires native macOS')
    provider.PEER = args.peer.resolve()
    suite = unittest.TestSuite(NativeCacheTests(name) for name in (
        'test_native_default_switches_in_existing_and_new_processes',
        'test_native_expiry_and_reacquisition_in_same_process',
        'test_native_renewable_ticket_in_same_process',
    ))
    result = unittest.TextTestRunner(verbosity=2).run(suite)
    raise SystemExit(0 if result.wasSuccessful() else 1)
