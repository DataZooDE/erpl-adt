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
        for failure in ('disclosure', 'partial', 'timeout'):
            with self.subTest(failure=failure), tempfile.TemporaryDirectory() as temporary:
                root = Path(temporary)
                removed = []

                def run(command, **kwargs):
                    if 'enroll' in command:
                        if failure != 'partial':
                            (root / 'enrolled-profiles.json').write_text(json.dumps({
                                'profiles': {'ENROLLED': {'id': IDENTIFIER}}}))
                        if failure == 'timeout':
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
                        MODULE.verify_native_enrollment('/test/build/test/peer', {}, root)
                self.assertEqual(removed, [IDENTIFIER])


if __name__ == '__main__':
    unittest.main()
