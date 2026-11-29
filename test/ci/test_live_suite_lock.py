"""Real-process exclusion across worktrees, including crashed-run recovery."""
from pathlib import Path
import os
import subprocess
import socket
import tempfile
import time
import unittest

MODULE = Path(__file__).resolve().parents[1] / 'integration_py'
CHILD = '''
import sys
from pathlib import Path
sys.path.insert(0, sys.argv[1])
from live_suite_lock import LiveSuiteLock
lock = LiveSuiteLock(Path(sys.argv[2]))
if not lock.acquire():
    raise SystemExit(3)
Path(sys.argv[3]).write_text('held')
if sys.argv[4] == 'hold':
    sys.stdin.readline()
lock.close()
'''


class LiveSuiteLockTests(unittest.TestCase):
    def test_worktrees_exclude_each_other_and_recover_after_process_exit(self):
        for crash in (False, True):
            with self.subTest(crash=crash), tempfile.TemporaryDirectory() as temporary:
                root = Path(temporary)
                first_dir, second_dir = root / 'first-worktree', root / 'second-worktree'
                first_dir.mkdir()
                second_dir.mkdir()
                home = root / 'home'
                lock_path = home / '.cache' / 'erpl-adt' / 'live-sap-tests.lock'
                ready = root / 'ready'
                command = ['uv', 'run', '--no-project', 'python', '-c', CHILD,
                           str(MODULE), str(lock_path), str(ready)]
                first = subprocess.Popen([*command, 'hold'], cwd=first_dir, stdin=subprocess.PIPE,
                                         stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
                unavailable = socket.socket()
                unavailable.bind(('127.0.0.1', 0))  # Reserved but not listening: never reach local SAP.
                try:
                    deadline = time.monotonic() + 10
                    while not ready.exists() and first.poll() is None and time.monotonic() < deadline:
                        time.sleep(0.02)
                    if not ready.exists():
                        first.kill()
                        _, error = first.communicate(timeout=5)
                        self.fail('Lock holder failed to start: ' + error)
                    competing = subprocess.run([*command, 'once'], cwd=second_dir,
                                               capture_output=True, text=True, timeout=10)
                    self.assertEqual(competing.returncode, 3, competing.stderr)
                    if not crash:
                        environment = {key: value for key, value in os.environ.items()
                                       if not key.startswith(('SAP_', 'ERPL_ADT_'))}
                        environment.update(HOME=str(home), USERPROFILE=str(home),
                                           SAP_PASSWORD='PLANTED_LOCK_TEST', SAP_BW_AUTOACTIVATE='never',
                                           SAP_HOST='127.0.0.1', SAP_PORT=str(unavailable.getsockname()[1]),
                                           UV_CACHE_DIR=subprocess.check_output(['uv', 'cache', 'dir'], text=True).strip())
                        pytest_command = ['uv', 'run', '--offline', '--frozen', '--project', str(MODULE), 'pytest',
                                          '--collect-only', '-q', str(MODULE / 'test_00_health.py')]
                        blocked = subprocess.run(pytest_command, cwd=second_dir, env=environment,
                                                 capture_output=True, text=True, timeout=30)
                        self.assertEqual(blocked.returncode, 4, blocked.stdout + blocked.stderr)
                        self.assertIn('Another live SAP test suite', blocked.stdout + blocked.stderr)
                        self.assertNotIn('[bw]', blocked.stdout + blocked.stderr)
                        environment.pop('SAP_PASSWORD')
                        for selector in ('SAP_PROFILE_DEPLOY_TEST_CONFIG', 'SAP_PROFILE_TEST_CONFIG',
                                         'SAP_MCP_SETUP_TEST_CONFIG', 'SAP_SNC_TEST_CONFIG'):
                            environment[selector] = str(root / 'explicit-live.yaml')
                            selected = subprocess.run(pytest_command, cwd=second_dir, env=environment,
                                                      capture_output=True, text=True, timeout=30)
                            self.assertEqual(selected.returncode, 4, selected.stdout + selected.stderr)
                            self.assertIn('Another live SAP test suite', selected.stdout + selected.stderr)
                            environment.pop(selector)
                        offline = subprocess.run(pytest_command, cwd=second_dir, env=environment,
                                                 capture_output=True, text=True, timeout=30)
                        self.assertEqual(offline.returncode, 0, offline.stdout + offline.stderr)
                    if crash:
                        first.kill()
                    else:
                        first.stdin.write('\n')
                        first.stdin.flush()
                    first.communicate(timeout=10)
                    deadline = time.monotonic() + 5
                    while True:
                        recovered = subprocess.run([*command, 'once'], cwd=second_dir,
                                                   capture_output=True, text=True, timeout=10)
                        if recovered.returncode != 3 or time.monotonic() >= deadline:
                            break
                        time.sleep(0.05)
                    self.assertEqual(recovered.returncode, 0, recovered.stderr)
                    self.assertTrue(lock_path.exists(), 'Never unlink a shared lock inode')
                finally:
                    unavailable.close()
                    if first.poll() is None:
                        first.kill()
                    first.communicate(timeout=5)
