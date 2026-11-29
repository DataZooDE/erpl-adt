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


class NativeFixtureCleanupTests(unittest.TestCase):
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
                    self.fail('Unexpected command during failed enrollment')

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
