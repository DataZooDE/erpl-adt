"""Disposable, unprivileged MIT realm for real HTTP Negotiate acceptance tests.

Does not alter machine Kerberos configuration, global credential caches or SAP.
Requires MIT krb5kdc, kdb5_util, kadmin.local and kinit in PATH.
"""
import os
from pathlib import Path
import secrets
import re
import shutil
import socket
import subprocess
import tempfile
import time


class KerberosRealm:
    name = 'ERPL118.TEST'
    service_principal = 'HTTP/sap.erpl118.test@' + name
    client_principal = 'developer@' + name

    def __init__(self, forwardable=False, *, client_password=None,
                 service_principal=None, clock_skew_seconds=1):
        if client_password is not None and (not isinstance(client_password, str) or
                not client_password or any(character in client_password for character in '\r\n\0')):
            raise ValueError('Test client password must be a nonempty single line')
        if type(clock_skew_seconds) is not int or not 1 <= clock_skew_seconds <= 300:
            raise ValueError('Test clock skew must be between 1 and 300 seconds')
        if service_principal is not None:
            if not isinstance(service_principal, str) or not re.fullmatch(
                    r'HTTP/[A-Za-z0-9._-]+@' + re.escape(self.name), service_principal):
                raise ValueError('Test service must be an HTTP principal in the isolated realm')
            self.service_principal = service_principal
        self.client_password = client_password
        self.clock_skew_seconds = clock_skew_seconds
        self.forwardable = forwardable
        self.process = None
        self._temporary = None
        self._log = None
        self.directory = None
        self.environment = {}

    def _run(self, *arguments, input_text=None):
        result = subprocess.run(arguments, env={**os.environ, **self.environment},
                                input=input_text, text=True, capture_output=True, timeout=15)
        if result.returncode:
            # Never include command arguments, keytab data or credentials in failures.
            diagnostic = result.stderr
            if self.client_password is not None:
                diagnostic = diagnostic.replace(self.client_password, '[redacted]')
            raise RuntimeError(f'{Path(arguments[0]).name} failed with exit {result.returncode}: '
                               + diagnostic[-500:])
        return result

    def __enter__(self):
        for command in ('krb5kdc', 'kdb5_util', 'kadmin.local', 'kinit'):
            if not shutil.which(command):
                raise RuntimeError(f'MIT Kerberos prerequisite missing: {command}')
        self._temporary = tempfile.TemporaryDirectory(prefix='erpl118-krb-')
        self.directory = Path(self._temporary.name)
        try:
            with socket.socket() as reservation:
                reservation.bind(('127.0.0.1', 0))
                port = reservation.getsockname()[1]
            self.environment = {
                'KRB5_CONFIG': str(self.directory / 'krb5.conf'),
                'KRB5_KDC_PROFILE': str(self.directory / 'kdc.conf'),
                'KRB5CCNAME': 'FILE:' + str(self.directory / 'client.ccache'),
                'KRB5_KTNAME': 'FILE:' + str(self.directory / 'service.keytab'),
                'KRB5_CLIENT_KTNAME': 'FILE:' + str(self.directory / 'no-automatic-client.keytab'),
                'KRB5_TRACE': '/dev/null',
                'GSS_USE_PROXY': 'no',
                'KRB5RCACHEDIR': str(self.directory),
                'KRB5RCACHENAME': 'file2:' + str(self.directory / 'replay.cache'),
            }
            (self.directory / 'krb5.conf').write_text(f'''[libdefaults]
 default_realm = {self.name}
 dns_lookup_kdc = false
 dns_lookup_realm = false
 dns_canonicalize_hostname = false
 rdns = false
 udp_preference_limit = 1
 clockskew = {self.clock_skew_seconds}
[logging]
 kdc = FILE:{self.directory}/kdc-details.log
 admin_server = FILE:{self.directory}/kadmin.log
 default = FILE:{self.directory}/krb5lib.log
[domain_realm]
 .erpl118.test = {self.name}
 erpl118.test = {self.name}
[realms]
 {self.name} = {{
  kdc = 127.0.0.1:{port}
 }}
''')
            (self.directory / 'kdc.conf').write_text(f'''[kdcdefaults]
 kdc_listen = 127.0.0.1:{port}
 kdc_tcp_listen = 127.0.0.1:{port}
[realms]
 {self.name} = {{
  database_name = {self.directory}/principal
  key_stash_file = {self.directory}/stash
  acl_file = {self.directory}/kadm5.acl
  supported_enctypes = aes256-cts-hmac-sha1-96:normal aes128-cts-hmac-sha1-96:normal
  max_life = 1h
  max_renewable_life = 2h
 }}
''')
            # Feed the random master secret on stdin, never argv or a persistent config.
            master = secrets.token_urlsafe(32)
            self._run('kdb5_util', 'create', '-s', '-r', self.name,
                      input_text=master + '\n' + master + '\n')
            for principal, filename in ((self.client_principal, 'client.keytab'),
                                        (self.service_principal, 'service.keytab')):
                if principal == self.client_principal and self.client_password is not None:
                    self._run('kadmin.local', '-r', self.name, '-q', f'addprinc +requires_preauth {principal}',
                              input_text=self.client_password + '\n' + self.client_password + '\n')
                else:
                    self._run('kadmin.local', '-r', self.name, '-q', f'addprinc -randkey {principal}')
                self._run('kadmin.local', '-r', self.name, '-q',
                          f'ktadd -k "{self.directory / filename}" -norandkey {principal}')
                (self.directory / filename).chmod(0o600)
            if self.forwardable:
                self._run('kadmin.local', '-r', self.name, '-q',
                          f'modprinc +ok_as_delegate {self.service_principal}')
            self._log = (self.directory / 'kdc.log').open('w')
            for attempt in range(3):
                try:
                    self.process = subprocess.Popen(
                        ['krb5kdc', '-n', '-r', self.name, '-P', str(self.directory / 'kdc.pid')],
                        env={**os.environ, **self.environment}, stdout=self._log, stderr=self._log)
                    deadline = time.monotonic() + 10
                    while True:
                        if self.process.poll() is not None:
                            raise RuntimeError('Isolated KDC exited before becoming ready: ' +
                                               self._kdc_diagnostics())
                        try:
                            with socket.create_connection(('127.0.0.1', port), timeout=0.2):
                                break
                        except OSError:
                            if time.monotonic() >= deadline:
                                raise RuntimeError('Isolated KDC startup timeout: ' + self._kdc_diagnostics()) from None
                            time.sleep(0.05)
                    self.acquire_ticket()
                    if self.process.poll() is not None:
                        raise RuntimeError('Isolated KDC exited during ticket acquisition: ' + self._kdc_diagnostics())
                    break
                except (RuntimeError, OSError, subprocess.TimeoutExpired):
                    self._stop_kdc()
                    if attempt == 2:
                        raise
                    with socket.socket() as reservation:
                        reservation.bind(('127.0.0.1', 0))
                        replacement = reservation.getsockname()[1]
                    for filename in ('krb5.conf', 'kdc.conf'):
                        path = self.directory / filename
                        path.write_text(path.read_text().replace(f'127.0.0.1:{port}',
                                                                 f'127.0.0.1:{replacement}'))
                    port = replacement
            return self
        except BaseException:
            self.__exit__(None, None, None)
            raise

    def acquire_ticket(self, lifetime="10m"):
        self._run('kinit', *(['-f'] if self.forwardable else []), '-k', '-t', str(self.directory / 'client.keytab'),
                  '-l', lifetime, '-r', '1h', self.client_principal)

    def _kdc_diagnostics(self):
        tails = []
        for name in ('kdc.log', 'kdc-details.log'):
            path = self.directory / name
            if path.exists():
                tails.append(name + ': ' + path.read_text(errors='replace')[-1000:])
        return '\n'.join(tails)

    def _stop_kdc(self):
        if self.process is not None and self.process.poll() is None:
            self.process.terminate()
            try:
                self.process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                self.process.kill()
                self.process.wait(timeout=5)

    def __exit__(self, *_):
        try:
            self._stop_kdc()
        finally:
            if self._log is not None:
                self._log.close()
            if self._temporary is not None:
                self._temporary.cleanup()
