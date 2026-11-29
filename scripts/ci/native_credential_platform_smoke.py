"""Real Windows Credential Manager/macOS Keychain acceptance with test-only IDs."""
import argparse
import contextlib
import os
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile
import uuid


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--peer', required=True, type=Path)
    args = parser.parse_args()
    if sys.platform not in ('win32', 'darwin'):
        parser.error('Use native_credential_smoke.py on Linux.')
    if sys.platform == 'darwin' and os.environ.get('CI', '').lower() != 'true':
        parser.error('The macOS keychain fixture requires a disposable CI account.')
    peer = str(args.peer.resolve())
    payload = '{"password":"PLANTED_PLATFORM_114_ä","identity":"acceptance-only"}'
    identifier, other = uuid.uuid4().hex, uuid.uuid4().hex
    keychain = None
    enrollment_started = False

    def invoke(action, secret='', key=identifier, scope=None):
        selected = scope if scope is not None else keychain
        return subprocess.run([peer, action, key, *([str(selected)] if selected else [])],
                              input=secret, capture_output=True, text=True, encoding='utf-8', timeout=40)

    def expect(action, expected, secret='', key=identifier, scope=None):
        result = invoke(action, secret, key, scope)
        assert result.stdout.strip() == expected, (
            f'{action}: expected {expected}, got {result.stdout!r}; exit={result.returncode}')
        assert result.returncode == (0 if expected == 'ok' else 1)
        assert 'PLANTED_PLATFORM' not in result.stdout + result.stderr

    def security(*arguments):
        return subprocess.run(['security', *map(str, arguments)], capture_output=True,
                              text=True, check=True, timeout=20)

    with tempfile.TemporaryDirectory(prefix='erpl-native-platform-') as directory, contextlib.ExitStack() as cleanup_scope:
        if sys.platform == 'darwin':
            keychain = Path(directory) / 'acceptance.keychain-db'
            original_search = shlex.split(security('list-keychains', '-d', 'user').stdout)
            def cleanup_keychain():
                try:
                    if keychain.exists():
                        security('delete-keychain', keychain)
                finally:
                    security('list-keychains', '-d', 'user', '-s', *original_search)
            cleanup_scope.callback(cleanup_keychain)
            security('create-keychain', '-p', 'PLANTED_KEYCHAIN_PASSWORD_114', keychain)
            # Keep the explicit fixture out of the user's implicit search list.
            security('list-keychains', '-d', 'user', '-s', *original_search)
            security('unlock-keychain', '-p', 'PLANTED_KEYCHAIN_PASSWORD_114', keychain)
        try:
            if keychain:
                expect('read', 'unavailable', scope=Path(directory) / 'missing.keychain-db')
            expect('read', 'missing')
            enrollment_started = True
            expect('create', 'ok', payload)
            expect('verify', 'ok', payload)
            expect('create', 'conflict', 'replacement-must-not-be-stored')
            expect('verify', 'ok', payload)
            expect('remove', 'ok')
            expect('read', 'missing')
            expect('remove', 'missing')
            expect('create', 'invalid', '')
            expect('create', 'invalid', 'x' * 2049)
            expect('create', 'ok', 'x' * 2048)
            expect('verify', 'ok', 'x' * 2048)
            expect('remove', 'ok')
            expect('create', 'ok', payload)
            if keychain:
                security('lock-keychain', keychain)
                expect('read', 'locked')
                expect('create', 'locked', payload, key=other)
                expect('remove', 'locked')
                security('unlock-keychain', '-p', 'PLANTED_KEYCHAIN_PASSWORD_114', keychain)
                expect('verify', 'ok', payload)
            print('Native credential persistence, conflict, removal and size checks passed.', flush=True)
        finally:
            if keychain:
                with contextlib.suppress(subprocess.SubprocessError):
                    security('unlock-keychain', '-p', 'PLANTED_KEYCHAIN_PASSWORD_114', keychain)
            for key in (identifier, other):
                cleanup = invoke('remove', key=key)
                allowed = ('ok', 'missing') if enrollment_started else ('ok', 'missing', 'unavailable')
                assert cleanup.stdout.strip() in allowed, 'Test credential cleanup failed'
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
