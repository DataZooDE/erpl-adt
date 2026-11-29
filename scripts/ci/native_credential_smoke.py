"""Exercise the real Linux Secret Service adapter in a disposable login session.

Run with uv run --no-project python. No desktop keyring or SAP credentials are
used. Requires dbus-run-session, gdbus and gnome-keyring-daemon on the test host.
"""
import argparse
import os
from pathlib import Path
import re
import shutil
import socket
import subprocess
import tempfile
import threading
import time
from native_profile_acceptance import verify_native_profile, verify_native_enrollment, verify_native_sap_profile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--peer', required=True, type=Path)
    parser.add_argument('--sap-config', type=Path, help='Optional live SAP connection YAML; read-only acceptance')
    parser.add_argument('--sap-password-env', help='Explicit password variable for optional live SAP acceptance')
    parser.add_argument('--daemon', default=shutil.which('gnome-keyring-daemon'))
    parser.add_argument('--inside-bus', action='store_true', help=argparse.SUPPRESS)
    parser.add_argument('--deny-read', action='store_true', help=argparse.SUPPRESS)
    args = parser.parse_args()
    if bool(args.sap_config) != bool(args.sap_password_env):
        parser.error('--sap-config and --sap-password-env must be supplied together')
    if not args.daemon or not shutil.which('gdbus') or not shutil.which('dbus-run-session'):
        parser.error('Install gnome-keyring and D-Bus test tools, or supply --daemon.')
    peer = str(args.peer.resolve())
    if not args.inside_bus:
        dependencies = subprocess.run(['ldd', peer], capture_output=True, text=True, check=True)
        assert 'libdbus' not in dependencies.stdout, 'D-Bus must be statically linked'
        worker = ['uv', 'run', '--no-project', 'python',
            str(Path(__file__).resolve()), '--inside-bus', '--peer', peer,
            '--daemon', args.daemon]
        if args.sap_config:
            worker.extend(['--sap-config', str(args.sap_config.resolve()), '--sap-password-env', args.sap_password_env])
        with tempfile.TemporaryDirectory(prefix='erpl-private-bus-') as directory:
            root = Path(directory)
            env = dict(os.environ)
            env['ERPL_ADT_TEST_PARENT_BUS'] = env.get('DBUS_SESSION_BUS_ADDRESS', '')
            for variable, name in [('HOME', 'home'), ('XDG_DATA_HOME', 'data'),
                                   ('XDG_CONFIG_HOME', 'config'), ('XDG_RUNTIME_DIR', 'runtime')]:
                (root / name).mkdir(mode=0o700)
                env[variable] = str(root / name)
            for variable in ('GNOME_KEYRING_CONTROL', 'DISPLAY', 'WAYLAND_DISPLAY', 'DBUS_STARTER_ADDRESS'):
                env.pop(variable, None)
            for mode in ('normal', 'denied'):
                socket_path = root / (mode + '.sock')
                env['ERPL_ADT_TEST_PRIVATE_SOCKET'] = str(socket_path)
                policy = root / (mode + '.conf')
                deny = '<deny send_interface="org.freedesktop.Secret.Item" send_member="GetSecret"/>' if mode == 'denied' else ''
                # Deliberately no service directories: even gdbus cannot activate
                # a daemon with the real desktop's environment or keyring.
                policy.write_text('<busconfig><type>session</type><listen>unix:path=' + str(socket_path) +
                    '</listen><auth>EXTERNAL</auth><policy context="default">' +
                    '<allow send_destination="*"/><allow receive_sender="*"/><allow own="*"/>' +
                    deny + '</policy></busconfig>')
                result = subprocess.run(['dbus-run-session', '--config-file=' + str(policy),
                    '--', *worker, *(['--deny-read'] if mode == 'denied' else [])], env=env, check=False)
                if result.returncode:
                    return result.returncode
        return 0
    socket_path = os.environ.get('ERPL_ADT_TEST_PRIVATE_SOCKET')
    address = os.environ.get('DBUS_SESSION_BUS_ADDRESS', '')
    if not socket_path or address.split(',')[0] != 'unix:path=' + socket_path or address == os.environ.get('ERPL_ADT_TEST_PARENT_BUS'):
        parser.error('The worker must run on the private bus created by this script.')

    with tempfile.TemporaryDirectory(prefix='erpl-native-keyring-') as directory:
        root = Path(directory)
        for name in ('home', 'data', 'runtime', 'control'):
            (root / name).mkdir(mode=0o700)
        env = dict(os.environ)
        env.update(HOME=str(root / 'home'), XDG_DATA_HOME=str(root / 'data'),
                   XDG_RUNTIME_DIR=str(root / 'runtime'))
        for name in ('GNOME_KEYRING_CONTROL', 'DISPLAY', 'WAYLAND_DISPLAY'):
            env.pop(name, None)
        identifier = '0123456789abcdef0123456789abcdef'
        second = 'abcdef0123456789abcdef0123456789'
        payload = '{"password":"PLANTED_NATIVE_114_ä","identity":"test-only"}'

        def expect(action, expected, secret='', key=identifier, environment=None):
            result = subprocess.run([peer, action, key], input=secret, env=environment or env,
                                    capture_output=True, text=True, encoding='utf-8', timeout=15)
            assert result.stdout.strip() == expected, (
                f'{action}: expected {expected}, got {result.stdout!r}; exit={result.returncode}')
            assert result.returncode == (0 if expected == 'ok' else 1)
            assert 'PLANTED_NATIVE' not in result.stdout + result.stderr

        def bus(method, *arguments):
            return subprocess.run([
                'gdbus', 'call', '--session', '--dest', 'org.freedesktop.secrets',
                '--object-path', '/org/freedesktop/secrets', '--method', method,
                *arguments], env=env, capture_output=True, text=True, timeout=10)

        def service_owned():
            result = subprocess.run([
                'gdbus', 'call', '--session', '--dest', 'org.freedesktop.DBus',
                '--object-path', '/org/freedesktop/DBus', '--method',
                'org.freedesktop.DBus.NameHasOwner', 'org.freedesktop.secrets'],
                env=env, capture_output=True, text=True, timeout=3)
            assert result.returncode == 0, 'Private bus stopped'
            return 'true' in result.stdout

        def stop_daemon(daemon):
            if daemon.poll() is None:
                daemon.terminate()
                try:
                    daemon.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    daemon.kill()
                    daemon.wait(timeout=5)
            for _ in range(50):
                if not service_owned():
                    return
                time.sleep(0.1)
            raise AssertionError('Isolated daemon still owns the service name')

        assert not service_owned(), 'Private test bus already has a Secret Service'
        no_bus = dict(env)
        no_bus.pop('DBUS_SESSION_BUS_ADDRESS', None)
        expect('read', 'unavailable', environment=no_bus)
        # A local first address must not authorize a remote fallback address.
        # Observe actual connections instead of relying only on the error text.
        with socket.socket() as listener:
            listener.bind(('127.0.0.1', 0))
            listener.listen(1)
            listener.settimeout(1)
            connections = []
            def observe_remote():
                try:
                    client, _ = listener.accept()
                    connections.append(True)
                    client.close()
                except TimeoutError:
                    pass
            observer = threading.Thread(target=observe_remote)
            observer.start()
            remote_fallback = dict(env)
            remote_fallback['DBUS_SESSION_BUS_ADDRESS'] = (
                'unix:path=' + str(root / 'absent-bus') +
                ';tcp:host=127.0.0.1,port=' + str(listener.getsockname()[1]))
            try:
                expect('read', 'unavailable', environment=remote_fallback)
            finally:
                observer.join(timeout=3)
            assert not observer.is_alive()
            assert not connections, 'Adapter attempted a remote D-Bus fallback'
        expect('read', 'unavailable')
        assert not service_owned(), 'Adapter activated a service'
        with (root / 'daemon.log').open('w') as log:
            def start_daemon():
                process = subprocess.Popen([
                    args.daemon, '--foreground', '--unlock', '--components=secrets',
                    '--control-directory', str(root / 'control')], env=env, stdin=subprocess.PIPE,
                    stdout=log, stderr=log)
                try:
                    process.stdin.write(b'ISOLATED_TEST_KEYRING_114\n')
                    process.stdin.close()
                    for _ in range(100):
                        if service_owned():
                            return process
                        assert process.poll() is None, 'Isolated keyring daemon exited'
                        time.sleep(0.1)
                    raise AssertionError('Isolated keyring service did not start')
                except BaseException:
                    stop_daemon(process)
                    raise

            daemon = start_daemon()
            try:
                before = {path: path.read_bytes() for path in (root / 'data/keyrings').glob('*.keyring')}
                expect('read', 'missing')
                expect('create', 'ok', payload)
                if args.deny_read:
                    expect('verify', 'denied', payload)
                    expect('remove', 'ok')
                    print('Native Secret Service permission-denied check passed.', flush=True)
                    return 0
                verify_native_profile(peer, env, root)
                migration_root = root / 'migration'
                migration_root.mkdir()
                verify_native_profile(peer, env, migration_root, migrate=True)
                verify_native_enrollment(peer, env, root)
                if args.sap_config:
                    live_enrollment_root = root / 'live-enrollment'
                    live_enrollment_root.mkdir()
                    verify_native_sap_profile(peer, env, live_enrollment_root, args.sap_config, args.sap_password_env)
                    live_migration_root = root / 'live-migration'
                    live_migration_root.mkdir()
                    verify_native_sap_profile(peer, env, live_migration_root, args.sap_config,
                                              args.sap_password_env, migrate=True)
                expect('verify', 'ok', payload)  # a different client process reads it
                alias = bus('org.freedesktop.Secret.Service.ReadAlias', 'default')
                assert alias.returncode == 0 and '/collection/session' not in alias.stdout
                for _ in range(50):
                    files = list((root / 'data/keyrings').glob('*.keyring'))
                    if files and any(path.read_bytes() != before.get(path) for path in files):
                        break
                    time.sleep(0.1)
                else:
                    raise AssertionError('No persistent keyring file changed after enrollment')
                stop_daemon(daemon)
                daemon = start_daemon()
                expect('verify', 'ok', payload)  # the restarted service must load it from disk
                expect('create', 'conflict', 'replacement-must-not-be-stored')
                expect('verify', 'ok', payload)
                expect('remove', 'ok')
                expect('read', 'missing')
                expect('remove', 'missing')
                expect('create', 'invalid', '')
                expect('create', 'invalid', 'x' * 2049)
                # A user can point "default" at GNOME's memory-only session
                # collection. Enrollment must not report durable storage then.
                alias = bus('org.freedesktop.Secret.Service.ReadAlias', 'default')
                persistent = re.search(r"(/org/freedesktop/secrets/[a-zA-Z0-9_/]+)", alias.stdout)
                assert alias.returncode == 0 and persistent
                changed = bus('org.freedesktop.Secret.Service.SetAlias', 'default',
                              '/org/freedesktop/secrets/collection/session')
                assert changed.returncode == 0, 'Cannot configure the session-collection regression'
                try:
                    expect('create', 'unavailable', payload, key=second)
                finally:
                    restored = bus('org.freedesktop.Secret.Service.SetAlias', 'default', persistent[1])
                    assert restored.returncode == 0, 'Cannot restore the isolated default collection'
                expect('create', 'ok', payload)
                alias = bus('org.freedesktop.Secret.Service.ReadAlias', 'default')
                assert alias.returncode == 0, 'Cannot find isolated default keyring'
                path = re.search(r"(/org/freedesktop/secrets/[a-zA-Z0-9_/]+)", alias.stdout)
                assert path, 'Default keyring alias is missing'
                locked = bus('org.freedesktop.Secret.Service.Lock', "['" + path[1] + "']")
                assert locked.returncode == 0, 'Cannot lock isolated keyring'
                expect('read', 'locked')
                expect('create', 'locked', payload, key=second)
                expect('remove', 'locked')
                for saved in (root / 'data').rglob('*'):
                    if saved.is_file():
                        assert b'PLANTED_NATIVE' not in saved.read_bytes(), 'Secret persisted as plaintext'
                print('Native Secret Service persistence, conflict, removal, locked and unavailable checks passed.', flush=True)
            finally:
                stop_daemon(daemon)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
