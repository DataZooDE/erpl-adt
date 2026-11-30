"""Credential fixtures must clean up even when their acceptance assertion fails."""
import importlib.util
import json
import os
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

SCRIPT = Path(__file__).resolve().parents[2] / 'scripts/ci/native_profile_acceptance.py'
SPEC = importlib.util.spec_from_file_location('native_profile_acceptance', SCRIPT)
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)
IDENTIFIER = '0123456789abcdef0123456789abcdef'


class UnexpectedCommand(Exception):
    pass


class NativeFixtureCleanupTests(unittest.TestCase):
    def test_live_acceptance_rejects_a_credential_left_after_cli_removal(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            config = root / 'sap.yaml'
            config.write_text('connection: {}')
            def run(command, **kwargs):
                output = '{}'
                if 'enroll' in command:
                    (root / 'live-native-profiles.json').write_text(json.dumps({
                        'profiles': {'LIVE': {'id': IDENTIFIER}}}))
                elif 'effective' in command:
                    output = json.dumps({'sources': {'password': 'profile:LIVE:native'}})
                elif 'doctor' in command:
                    output = '{"ok":true}'
                elif 'object' in command:
                    output = json.dumps({'name': 'CL_ABAP_RANDOM', 'type': 'CLAS/OC'})
                elif 'discover' in command:
                    output = json.dumps({'workspaces': [{'services': [{'href': '/sap/bc/adt/oo/classes'}]}]})
                elif command[1:2] == ['read']:
                    output = 'ok'
                elif command[1:2] == ['remove']:
                    output = 'ok'
                return subprocess.CompletedProcess(command, 0, output, '')
            with patch.object(MODULE.subprocess, 'run', side_effect=run):
                with self.assertRaisesRegex(AssertionError, 'did not remove'):
                    MODULE.verify_native_sap_profile('/test/build/test/peer',
                        {'TEST_PASSWORD': 'PRIVATE_TEST_PASSWORD'}, root, config, 'TEST_PASSWORD')

    def test_live_migration_failure_removes_plaintext_fixture_and_native_entry(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            config = root / 'sap.yaml'
            config.write_text('connection: {}')
            removed = []
            def run(command, **kwargs):
                if 'effective' in command:
                    output = json.dumps({'connection': {'host': 'fixture.test', 'port': 443,
                        'https': True, 'user': 'TEST', 'client': '040', 'auth': 'basic'}})
                    return subprocess.CompletedProcess(command, 0, output, '')
                if 'migrate' in command:
                    self.assertIn('PRIVATE_TEST_PASSWORD', (root / '.adt.creds').read_text())
                    return subprocess.CompletedProcess(command, 1,
                        'Native credential cleanup failed; entry ID: ' + IDENTIFIER, '')
                if command[1:2] == ['remove']:
                    removed.append(command[2])
                    return subprocess.CompletedProcess(command, 0, 'ok', '')
                raise UnexpectedCommand('Unexpected live migration fixture command')
            with patch.object(MODULE.subprocess, 'run', side_effect=run):
                with self.assertRaisesRegex(AssertionError, 'Live native profile command failed'):
                    MODULE.verify_native_sap_profile('/test/build/test/peer',
                        {'TEST_PASSWORD': 'PRIVATE_TEST_PASSWORD'}, root, config,
                        'TEST_PASSWORD', migrate=True)
            self.assertEqual(removed, [IDENTIFIER])
            self.assertFalse((root / '.adt.creds').exists())

    def test_live_acceptance_rejects_json_escaped_password_disclosure(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            config = root / 'sap.yaml'
            config.write_text('connection: {}')
            password = 'PRIVATE_"\\_漢'
            def run(command, **kwargs):
                if 'enroll' in command:
                    return subprocess.CompletedProcess(command, 1, json.dumps({'password': password}), '')
                raise UnexpectedCommand('Unexpected command after password disclosure')
            with patch.object(MODULE.subprocess, 'run', side_effect=run):
                with self.assertRaisesRegex(AssertionError, 'SAP password disclosed'):
                    MODULE.verify_native_sap_profile('/test/build/test/peer',
                        {'TEST_PASSWORD': password}, root, config, 'TEST_PASSWORD')

    def test_live_evidence_rejects_echoed_uri_and_empty_discovery(self):
        discovery = {'workspaces': [{'services': [{'href': '/sap/bc/adt/oo/classes'}]}]}
        object_info = {'name': 'CL_ABAP_RANDOM', 'type': 'CLAS/OC'}
        for services, metadata in (({'workspaces': []}, object_info),
            (discovery, {'uri': '/sap/bc/adt/oo/classes/cl_abap_random'}),
            (discovery, {'name': 'CL_ABAP_RANDOM', 'type': 'PROG/P'})):
            with self.subTest(services=services, metadata=metadata):
                with self.assertRaises(AssertionError):
                    MODULE._assert_live_sap_results(services, metadata)
        MODULE._assert_live_sap_results(discovery, object_info)

    def test_live_migration_checks_identity_and_password_leftovers(self):
        for fault in ('identity', 'plaintext', 'escaped', None):
            with self.subTest(fault=fault), tempfile.TemporaryDirectory() as temporary:
                root = Path(temporary)
                config = root / 'sap.yaml'
                config.write_text('connection: {}')
                password = 'PRIVATE_"\\_漢'
                expected = {'host': 'fixture.test', 'port': 443, 'https': True,
                            'user': 'TEST', 'client': '040', 'auth': 'basic'}
                def run(command, **kwargs):
                    output = '{}'
                    if 'effective' in command:
                        connection = dict(expected)
                        if '--config' not in command and fault == 'identity':
                            connection['client'] = '999'
                        output = json.dumps({'connection': connection,
                            'profile': {'source': 'legacy_reference'},
                            'sources': {'password': 'profile:LIVE:native'}})
                    elif 'migrate' in command:
                        legacy = root / '.adt.creds'
                        if os.name != 'nt':
                            self.assertEqual(legacy.stat().st_mode & 0o777, 0o600)
                        (root / 'live-native-profiles.json').write_text(json.dumps({
                            'profiles': {'LIVE': {'id': IDENTIFIER}}}))
                        legacy.write_text(json.dumps({'schema_version': 1,
                            'profile_reference': {'name': 'LIVE', 'id': IDENTIFIER}}))
                        if fault in ('plaintext', 'escaped'):
                            spill = password if fault == 'plaintext' else json.dumps(password)
                            (root / '.profiles-leftover.tmp').write_text(spill, encoding='utf-8')
                    elif 'doctor' in command:
                        self.assertNotIn('TEST_PASSWORD', kwargs['env'])
                        self.assertNotIn('--profile', command)
                        output = '{"ok":true}'
                    elif 'discover' in command:
                        output = json.dumps({'workspaces': [{'services': [{'href': '/sap/bc/adt/oo/classes'}]}]})
                    elif 'object' in command:
                        output = json.dumps({'name': 'CL_ABAP_RANDOM', 'type': 'CLAS/OC'})
                    elif command[1:2] == ['read']:
                        return subprocess.CompletedProcess(command, 1, 'missing', '')
                    elif command[1:2] == ['remove']:
                        return subprocess.CompletedProcess(command, 0, 'ok', '')
                    return subprocess.CompletedProcess(command, 0, output, '')
                with patch.object(MODULE.subprocess, 'run', side_effect=run):
                    def check():
                        MODULE.verify_native_sap_profile('/test/build/test/peer',
                            {'TEST_PASSWORD': password}, root, config, 'TEST_PASSWORD', migrate=True)
                    if fault:
                        with self.assertRaisesRegex(AssertionError, 'identity changed|password disclosed'):
                            check()
                    else:
                        check()
                self.assertFalse((root / '.adt.creds').exists())

    def test_removal_requires_positive_missing_evidence(self):
        for status, output in ((0, 'ok\n'), (1, 'denied\n'), (0, 'missing\n')):
            with self.subTest(status=status, output=output):
                result = subprocess.CompletedProcess([], status, output, '')
                with patch.object(MODULE.subprocess, 'run', return_value=result):
                    with self.assertRaises(AssertionError):
                        MODULE._assert_native_entry_missing('/test/peer', {}, IDENTIFIER)
        result = subprocess.CompletedProcess([], 1, 'missing\n', '')
        with patch.object(MODULE.subprocess, 'run', return_value=result):
            MODULE._assert_native_entry_missing('/test/peer', {}, IDENTIFIER)

    def test_enrollment_failure_cleans_up_committed_or_reported_entry(self):
        for variant, failure in [(variant, failure) for variant in ('offline', 'live')
                                 for failure in ('disclosure', 'partial', 'timeout', 'temporary')]:
            with self.subTest(variant=variant, failure=failure), tempfile.TemporaryDirectory() as temporary:
                root = Path(temporary)
                removed = []

                def run(command, **kwargs):
                    if 'enroll' in command:
                        if failure != 'partial':
                            filename = 'enrolled-profiles.json' if variant == 'offline' else 'live-native-profiles.json'
                            if failure == 'temporary':
                                filename = '.profiles-' + IDENTIFIER + '.tmp'
                            (root / filename).write_text(json.dumps({
                                'profiles': {'ENROLLED': {'id': IDENTIFIER}}}))
                        if failure in ('timeout', 'temporary'):
                            raise subprocess.TimeoutExpired(command, 30)
                        output = ('PLANTED_NATIVE_ENROLLMENT_114' if failure == 'disclosure'
                                  else 'Native credential cleanup failed; entry ID: ' + IDENTIFIER)
                        return subprocess.CompletedProcess(command, 0 if failure == 'disclosure' else 1, output, '')
                    if command[1:2] == ['remove']:
                        removed.append(command[2])
                        return subprocess.CompletedProcess(command, 0, 'ok\n', '')
                    raise UnexpectedCommand('Unexpected command during failed enrollment')

                with patch.object(MODULE.subprocess, 'run', side_effect=run):
                    with self.assertRaises((AssertionError, subprocess.TimeoutExpired)):
                        if variant == 'offline':
                            MODULE.verify_native_enrollment('/test/build/test/peer', {}, root)
                        else:
                            config = root / 'sap.yaml'
                            config.write_text('connection: {}')
                            MODULE.verify_native_sap_profile('/test/build/test/peer',
                                {'TEST_LIVE_PASSWORD': 'PLANTED_NATIVE_ENROLLMENT_114'}, root,
                                config, 'TEST_LIVE_PASSWORD')
                self.assertEqual(removed, [IDENTIFIER])


if __name__ == '__main__':
    unittest.main()
