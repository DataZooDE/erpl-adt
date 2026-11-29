"""Credential fixtures must clean up even when their acceptance assertion fails."""
import importlib.util
import json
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
                    output = 'CL_ABAP_RANDOM'
                elif command[1:2] == ['read']:
                    output = 'ok'
                elif command[1:2] == ['remove']:
                    output = 'ok'
                return subprocess.CompletedProcess(command, 0, output, '')
            with patch.object(MODULE.subprocess, 'run', side_effect=run):
                with self.assertRaisesRegex(AssertionError, 'did not remove'):
                    MODULE.verify_native_sap_profile('/test/build/test/peer',
                        {'TEST_PASSWORD': 'PRIVATE_TEST_PASSWORD'}, root, config, 'TEST_PASSWORD')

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
