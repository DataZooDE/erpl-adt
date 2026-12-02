"""POSIX-host Kerberos checks for the loopback relay used by the Windows VM kit."""
import json
import errno
import secrets
from pathlib import Path
import select
import socket
import subprocess
import sys
import unittest
from unittest.mock import MagicMock, patch

from negotiate_realm import KerberosRealm
from negotiate_kdc_relay import run


class RelayTests(unittest.TestCase):
    def test_listener_survives_transient_receive_errors(self):
        for protocol, method in (('tcp', 'accept'), ('udp', 'recvfrom')):
            with self.subTest(protocol=protocol):
                listener = MagicMock()
                listener.__enter__.return_value = listener
                getattr(listener, method).side_effect = [OSError(errno.ECONNABORTED, 'injected'),
                                                        RuntimeError('next client reached listener')]
                with patch('negotiate_kdc_relay.socket.socket', return_value=listener), \
                     patch('negotiate_kdc_relay.select.select', return_value=([listener], [], [])), \
                     patch('builtins.print'):
                    with self.assertRaisesRegex(RuntimeError, 'next client reached listener'):
                        run(12001, 12002, protocol)

    def test_password_ticket_acquisition_over_each_transport(self):
        for protocol in ('tcp', 'udp'):
            password = secrets.token_urlsafe(24)
            with self.subTest(protocol=protocol), KerberosRealm(client_password=password) as realm:
                original = (realm.directory / 'krb5.conf').read_text()
                upstream = original.split('kdc = 127.0.0.1:', 1)[1].splitlines()[0]
                with socket.socket() as reservation:
                    reservation.bind(('127.0.0.1', 0))
                    port = reservation.getsockname()[1]
                process = subprocess.Popen([sys.executable,
                    str(Path(__file__).with_name('negotiate_kdc_relay.py')),
                    '--listen-port', str(port), '--upstream-port', upstream, '--protocol', protocol],
                    stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
                try:
                    ready, _, _ = select.select([process.stdout], [], [], 5)
                    self.assertTrue(ready, 'Relay did not report readiness')
                    line = process.stdout.readline()
                    self.assertTrue(line, 'Relay exited before readiness')
                    self.assertEqual(json.loads(line), {'ready': True, 'port': port, 'protocol': protocol})
                    config = original.replace('127.0.0.1:' + upstream, '127.0.0.1:' + str(port))
                    self.assertNotIn('kdc = 127.0.0.1:' + upstream + '\n', config)
                    self.assertIn('kdc = 127.0.0.1:' + str(port) + '\n', config)
                    if protocol == 'udp':
                        config = config.replace('udp_preference_limit = 1', 'udp_preference_limit = 65535')
                        self.assertIn('udp_preference_limit = 65535\n', config)
                    path = realm.directory / 'relay.conf'
                    path.write_text(config)
                    realm.environment['KRB5_CONFIG'] = str(path)
                    realm._run('kdestroy')
                    realm._run('kinit', realm.client_principal, input_text=password + '\n')
                    realm._run('klist', '-s')
                    realm._run('kvno', realm.service_principal)
                    self.assertIsNone(process.poll(), 'Relay exited during Kerberos exchange')
                    if protocol == 'tcp':
                        realm._stop_kdc()
                        realm._run('kdestroy')
                        with self.assertRaises(RuntimeError):
                            realm._run('kinit', realm.client_principal, input_text=password + '\n')
                        self.assertFalse((realm.directory / 'client.ccache').exists(),
                                         'Dead upstream produced credentials')
                        self.assertIsNone(process.poll(), 'Dead upstream stopped the listener')
                finally:
                    process.terminate()
                    try:
                        output, error = process.communicate(timeout=5)
                    except subprocess.TimeoutExpired:
                        process.kill()
                        output, error = process.communicate(timeout=5)
                self.assertFalse(password in output + error, 'Relay disclosed test credentials')
                self.assertFalse(output, 'Relay emitted protocol data')
                self.assertFalse(error, 'Relay emitted unexpected diagnostics')
                self.assertIsNotNone(process.poll())


if __name__ == '__main__':
    unittest.main()
