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

from native_profile_acceptance import verify_native_profile, verify_native_enrollment


def write_windows_fixture(identifier, persistence, payload=b''):
    """Plant a deliberately malformed entry, using only this test's random ID."""
    import ctypes
    from ctypes import wintypes

    class Credential(ctypes.Structure):
        _fields_ = [('Flags', wintypes.DWORD), ('Type', wintypes.DWORD),
                    ('TargetName', wintypes.LPWSTR), ('Comment', wintypes.LPWSTR),
                    ('LastWritten', wintypes.FILETIME), ('CredentialBlobSize', wintypes.DWORD),
                    ('CredentialBlob', ctypes.POINTER(wintypes.BYTE)), ('Persist', wintypes.DWORD),
                    ('AttributeCount', wintypes.DWORD), ('Attributes', ctypes.c_void_p),
                    ('TargetAlias', wintypes.LPWSTR), ('UserName', wintypes.LPWSTR)]

    api = ctypes.WinDLL('advapi32', use_last_error=True)
    api.CredWriteW.argtypes = [ctypes.POINTER(Credential), wintypes.DWORD]
    api.CredWriteW.restype = wintypes.BOOL
    blob = (wintypes.BYTE * len(payload)).from_buffer_copy(payload)
    credential = Credential()
    credential.Type = 1  # CRED_TYPE_GENERIC
    credential.TargetName = 'de.datazoo.erpl-adt.profile/' + identifier
    credential.CredentialBlob = blob
    credential.CredentialBlobSize = len(payload)
    credential.Persist = persistence
    if not api.CredWriteW(ctypes.byref(credential), 0):
        raise ctypes.WinError(ctypes.get_last_error())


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
    second_keychain = None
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
            original_default = shlex.split(security('default-keychain', '-d', 'user').stdout)
            second_keychain = Path(directory) / 'other.keychain-db'
            def cleanup_keychain():
                try:
                    security('default-keychain', '-d', 'user', '-s', *original_default)
                    for fixture in (keychain, second_keychain):
                        if fixture.exists():
                            security('delete-keychain', fixture)
                finally:
                    security('list-keychains', '-d', 'user', '-s', *original_search)
            cleanup_scope.callback(cleanup_keychain)
            for fixture in (keychain, second_keychain):
                security('create-keychain', '-p', 'PLANTED_KEYCHAIN_PASSWORD_114', fixture)
                security('set-keychain-settings', fixture)
                security('unlock-keychain', '-p', 'PLANTED_KEYCHAIN_PASSWORD_114', fixture)
            security('default-keychain', '-d', 'user', '-s', second_keychain)
            # Keep the explicit fixture out of the user's implicit search list.
            security('list-keychains', '-d', 'user', '-s', *original_search)
            # The Python parent disables interaction; a fresh executable must
            # retain its independent default policy, not inherit or share it.
            import ctypes
            framework = ctypes.CDLL('/System/Library/Frameworks/Security.framework/Security')
            framework.SecKeychainSetUserInteractionAllowed.argtypes = [ctypes.c_ubyte]
            framework.SecKeychainSetUserInteractionAllowed.restype = ctypes.c_int32
            framework.SecKeychainGetUserInteractionAllowed.argtypes = [ctypes.POINTER(ctypes.c_ubyte)]
            framework.SecKeychainGetUserInteractionAllowed.restype = ctypes.c_int32
            assert framework.SecKeychainSetUserInteractionAllowed(0) == 0
            allowed = ctypes.c_ubyte(1)
            assert framework.SecKeychainGetUserInteractionAllowed(ctypes.byref(allowed)) == 0 and allowed.value == 0
            fresh = subprocess.run([peer, '--interaction-policy'], capture_output=True, text=True, timeout=15)
            assert fresh.returncode == 0 and fresh.stdout.strip() == 'allowed', 'Keychain policy leaked across processes'
        try:
            if keychain:
                expect('read', 'unavailable', scope=Path(directory) / 'missing.keychain-db')
                expect('uninitialized-read', 'unavailable')
                expect('changed-policy-read', 'unavailable')
            expect('read', 'missing')
            enrollment_started = True
            expect('create', 'ok', payload)
            if second_keychain:
                expect('read', 'missing', scope=second_keychain)
                expect('remove', 'missing', scope=second_keychain)
                expect('create', 'ok', 'different-keychain-payload', scope=second_keychain)
            expect('verify', 'ok', payload)
            expect('create', 'conflict', 'replacement-must-not-be-stored')
            expect('verify', 'ok', payload)
            expect('remove', 'ok')
            if second_keychain:
                expect('verify', 'ok', 'different-keychain-payload', scope=second_keychain)
                default = subprocess.run([peer, 'verify', identifier], input='different-keychain-payload',
                                         capture_output=True, text=True, timeout=40)
                assert default.returncode == 0, 'Explicit keychain deletion touched the default keychain'
                expect('remove', 'ok', scope=second_keychain)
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
            def verify_entry_location(entry_id):
                # Attributes only: never request the secret or weaken its ACL.
                security('find-generic-password', '-s', 'de.datazoo.erpl-adt.profile',
                         '-a', entry_id, second_keychain)
                for existing in original_search:
                    located = subprocess.run(['security', 'find-generic-password',
                        '-s', 'de.datazoo.erpl-adt.profile', '-a', entry_id, existing],
                        capture_output=True, text=True, timeout=20)
                    assert located.returncode == 44, 'Native fixture item was not isolated to its keychain'
            verify_native_profile(peer, dict(os.environ), Path(directory),
                                  verify_entry_location if second_keychain else None)
            migration_root = Path(directory) / 'migration'
            migration_root.mkdir()
            verify_native_profile(peer, dict(os.environ), migration_root,
                                  verify_entry_location if second_keychain else None, migrate=True)
            if sys.platform == 'win32':
                verify_native_enrollment(peer, dict(os.environ), Path(directory))
                for persistence, malformed in ((1, b'wrong-persistence'), (3, b'wrong-persistence'),
                                                (2, b''), (2, b'x' * 2049)):
                    write_windows_fixture(other, persistence, malformed)
                    expect('read', 'invalid', key=other)
                    expect('create', 'conflict', payload, key=other)
                    expect('remove', 'ok', key=other)
                verify_native_enrollment(peer, dict(os.environ), Path(directory),
                                         corrupt_credential=lambda key: write_windows_fixture(key, 2))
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
