"""Real Kerberos infrastructure checks, not SAP/ADT acceptance.

uv run --with gssapi python scripts/ci/test_negotiate_realm.py
"""
import os
import secrets
import subprocess
import time
import unittest
from unittest.mock import patch

import gssapi
from negotiate_realm import KerberosRealm


class RealmTests(unittest.TestCase):
    def test_password_is_redacted_from_failed_tool_diagnostics(self):
        password = secrets.token_urlsafe(24)
        realm = KerberosRealm(client_password=password)
        # Truncating first would leave the last ten password characters intact.
        failure = subprocess.CompletedProcess(['kinit'], 1, '', 'x' * 600 + password + 'y' * 490)
        with patch('negotiate_realm.subprocess.run', return_value=failure):
            with self.assertRaises(RuntimeError) as error:
                realm._run('kinit', realm.client_principal, input_text=password + '\n')
        self.assertFalse(password in str(error.exception), 'Failure diagnostic disclosed the test password')
        self.assertFalse(any(password[index:index + 6] in str(error.exception)
                             for index in range(len(password) - 5)),
                         'Truncation disclosed a password fragment')
        self.assertIn('kinit failed with exit 1', str(error.exception))

    def test_password_client_and_explicit_service_for_native_windows(self):
        password = secrets.token_urlsafe(24)
        service = 'HTTP/A4H.wdf.sap.corp@ERPL118.TEST'
        with patch('negotiate_realm.subprocess.run', wraps=subprocess.run) as commands:
            with KerberosRealm(client_password=password, service_principal=service,
                               clock_skew_seconds=60) as realm:
                self.assertEqual(realm.service_principal, service)
                self.assertIn('clockskew = 60', (realm.directory / 'krb5.conf').read_text())
                realm._run('kdestroy')
                realm._run('kinit', realm.client_principal, input_text=password + '\n')
                with patch.dict(os.environ, realm.environment):
                    target = gssapi.Name(service, gssapi.NameType.kerberos_principal)
                    client = gssapi.SecurityContext(name=target, mech=gssapi.MechType.kerberos,
                        flags=[gssapi.RequirementFlag.mutual_authentication])
                    server = gssapi.SecurityContext(usage='accept')
                    client.step(server.step(client.step()))
                    self.assertTrue(client.complete and server.complete)
                    self.assertIn(gssapi.RequirementFlag.mutual_authentication, client.actual_flags)
                    self.assertEqual(str(server.initiator_name), realm.client_principal)
                    self.assertEqual(str(server.target_name), service)
                realm._run('kdestroy')
                log = realm.directory / 'kdc-details.log'
                before = log.read_text()
                with self.assertRaises(RuntimeError):
                    realm._run('kinit', realm.client_principal, input_text='incorrect-test-password\n')
                self.assertIn('PREAUTH_FAILED', log.read_text()[len(before):])
                self.assertFalse((realm.directory / 'client.ccache').exists())
                with patch.dict(os.environ, realm.environment):
                    with self.assertRaises(gssapi.exceptions.GSSError) as missing:
                        gssapi.SecurityContext(name=target, mech=gssapi.MechType.kerberos).step()
                    self.assertEqual(missing.exception.maj_code, 458752)
                directory = realm.directory
                process = realm.process
            for call in commands.call_args_list:
                self.assertFalse(password in repr(call.args), 'Test password appeared in process arguments')
            self.assertFalse(directory.exists())
            self.assertIsNotNone(process.poll(), 'KDC survived fixture cleanup')

    def test_real_mutual_authentication_and_credential_boundaries(self):
        previous = {key: os.environ.get(key) for key in ('KRB5_CONFIG', 'KRB5CCNAME', 'KRB5_KTNAME')}
        with KerberosRealm() as realm:
            with patch.dict(os.environ, realm.environment):
                target = gssapi.Name(realm.service_principal, gssapi.NameType.kerberos_principal)
                credentials = gssapi.Credentials(name=target, usage='accept')
                client = gssapi.SecurityContext(name=target, mech=gssapi.MechType.kerberos,
                                               flags=[gssapi.RequirementFlag.mutual_authentication])
                server = gssapi.SecurityContext(creds=credentials, usage='accept')
                token = client.step()
                reply = server.step(token)
                client.step(reply)
                self.assertTrue(client.complete)
                self.assertTrue(server.complete)
                self.assertEqual(str(server.initiator_name), realm.client_principal)
                self.assertIsNone(server.delegated_creds)
                self.assertIn(gssapi.RequirementFlag.mutual_authentication, client.actual_flags)
                wrong = gssapi.Name('HTTP/wrong.example.test@' + realm.name,
                                    gssapi.NameType.kerberos_principal)
                with self.assertRaises(gssapi.exceptions.GSSError) as unknown:
                    gssapi.SecurityContext(name=wrong, mech=gssapi.MechType.kerberos).step()
                self.assertEqual(unknown.exception.min_code, 2529638919)  # MIT server unknown
                with patch.dict(os.environ, {'KRB5CCNAME': 'FILE:' + str(realm.directory / 'missing.ccache')}):
                    with self.assertRaises(gssapi.exceptions.GSSError) as missing:
                        gssapi.SecurityContext(name=target, mech=gssapi.MechType.kerberos).step()
                    self.assertEqual(missing.exception.maj_code, 458752)  # GSS_S_NO_CRED
            directory = realm.directory
            process = realm.process
        self.assertIsNotNone(process.poll(), 'KDC survived fixture cleanup')
        self.assertFalse(directory.exists(), 'Private keytabs/cache survived fixture cleanup')
        self.assertEqual(previous, {key: os.environ.get(key) for key in previous})

    def test_expired_ticket_fails_and_reacquisition_restores_access(self):
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            target = gssapi.Name(realm.service_principal, gssapi.NameType.kerberos_principal)
            realm.acquire_ticket(lifetime='1s')
            time.sleep(3)
            with self.assertRaises(gssapi.exceptions.GSSError) as expired:
                gssapi.SecurityContext(name=target, mech=gssapi.MechType.kerberos).step()
            self.assertEqual(expired.exception.min_code, 2529638944)  # MIT ticket expired
            realm.acquire_ticket()
            self.assertTrue(gssapi.SecurityContext(name=target, mech=gssapi.MechType.kerberos).step())

    def test_partial_setup_failure_removes_private_files(self):
        realm = KerberosRealm()
        original = realm._run
        def fail_keytab(*args, **kwargs):
            if args[0] == 'kadmin.local':
                raise RuntimeError('injected keytab setup failure')
            return original(*args, **kwargs)
        with patch.object(realm, '_run', side_effect=fail_keytab):
            with self.assertRaisesRegex(RuntimeError, 'injected'):
                with realm:
                    self.fail('setup should fail')
        self.assertFalse(realm.directory.exists())

    def test_isolation_configuration_and_spnego(self):
        with KerberosRealm() as realm, patch.dict(os.environ, realm.environment):
            self.assertEqual(realm.environment.get('GSS_USE_PROXY'), 'no')
            config = (realm.directory / 'krb5.conf').read_text()
            self.assertIn('[logging]', config)
            self.assertIn('clockskew = 1', config)
            listeners = [line.strip().split(' = ', 1)[1]
                         for line in (realm.directory / 'kdc.conf').read_text().splitlines()
                         if line.strip().startswith(('kdc_listen = ', 'kdc_tcp_listen = '))]
            self.assertEqual(len(listeners), 2)
            self.assertTrue(all(address.startswith('127.0.0.1:') for address in listeners))
            self.assertEqual(listeners[0], listeners[1])
            target = gssapi.Name('HTTP@sap.erpl118.test', gssapi.NameType.hostbased_service)
            initiator = gssapi.SecurityContext(name=target,
                mech=gssapi.OID.from_int_seq('1.3.6.1.5.5.2'),
                flags=[gssapi.RequirementFlag.mutual_authentication])
            acceptor = gssapi.SecurityContext(usage='accept')
            initiator.step(acceptor.step(initiator.step()))
            self.assertTrue(initiator.complete)
            self.assertTrue(acceptor.complete)
            self.assertEqual(acceptor.mech, gssapi.MechType.kerberos)

    def test_startup_failure_terminates_kdc(self):
        realm = KerberosRealm()
        with patch.object(realm, 'acquire_ticket', side_effect=RuntimeError('injected kinit failure')):
            with self.assertRaisesRegex(RuntimeError, 'injected'):
                with realm:
                    self.fail('setup should fail')
        self.assertIsNotNone(realm.process.poll())
        self.assertFalse(realm.directory.exists())

    def test_transient_startup_failure_is_retried(self):
        realm = KerberosRealm()
        original = realm.acquire_ticket
        attempts = []
        def acquire():
            attempts.append(realm.process)
            if len(attempts) == 1:
                raise RuntimeError('transient startup collision')
            return original()
        with patch.object(realm, 'acquire_ticket', side_effect=acquire):
            with realm:
                self.assertEqual(len(attempts), 2)
                self.assertIsNotNone(attempts[0].poll())
        self.assertFalse(realm.directory.exists())


if __name__ == '__main__':
    unittest.main()
