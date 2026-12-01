"""Native process-isolation tests; no domain join, KDC or SAP configuration needed."""
import ctypes
from ctypes import wintypes
import json
import os
from pathlib import Path
import secrets
import subprocess
import sys
import tempfile
import unittest

from windows_netonly import run_netonly


def session_id():
    class Luid(ctypes.Structure):
        _fields_ = [('low', wintypes.DWORD), ('high', wintypes.LONG)]

    class Statistics(ctypes.Structure):
        _fields_ = [('token_id', Luid), ('authentication_id', Luid),
                    ('expiration', ctypes.c_longlong), ('type', wintypes.DWORD),
                    ('level', wintypes.DWORD), ('charged', wintypes.DWORD),
                    ('available', wintypes.DWORD), ('groups', wintypes.DWORD),
                    ('privileges', wintypes.DWORD), ('modified_id', Luid)]

    kernel = ctypes.WinDLL('kernel32', use_last_error=True)
    advapi = ctypes.WinDLL('advapi32', use_last_error=True)
    kernel.GetCurrentProcess.restype = wintypes.HANDLE
    kernel.CloseHandle.argtypes = [wintypes.HANDLE]
    advapi.OpenProcessToken.argtypes = [wintypes.HANDLE, wintypes.DWORD, ctypes.POINTER(wintypes.HANDLE)]
    advapi.GetTokenInformation.argtypes = [wintypes.HANDLE, ctypes.c_int, ctypes.c_void_p,
                                          wintypes.DWORD, ctypes.POINTER(wintypes.DWORD)]
    token = wintypes.HANDLE()
    if not advapi.OpenProcessToken(kernel.GetCurrentProcess(), 8, ctypes.byref(token)):
        raise OSError('Cannot inspect test token')
    try:
        statistics, length = Statistics(), wintypes.DWORD()
        if not advapi.GetTokenInformation(token, 10, ctypes.byref(statistics),
                                         ctypes.sizeof(statistics), ctypes.byref(length)):
            raise OSError('Cannot inspect test session')
        return [statistics.authentication_id.high, statistics.authentication_id.low]
    finally:
        kernel.CloseHandle(token)


class ValidationTests(unittest.TestCase):
    def test_bad_arguments_are_refused_before_any_native_launch(self):
        base = dict(command=[sys.executable, '-c', 'pass'], user='developer', realm='ERPL118.TEST',
                    password='temporary', cwd=Path.cwd(), environment={key: value for key, value in os.environ.items() if key and '=' not in key}, timeout=10)
        if sys.platform != 'win32':
            with self.assertRaises(OSError):
                run_netonly(**base)
        for change in ({'command': []}, {'user': ''}, {'user': 'developer@ERPL118.TEST'}, {'password': 'bad\0secret'},
                       {'timeout': 0}, {'timeout': True}, {'environment': {'KEY': 'bad\0value'}},
                       {'environment': {'Path': 'a', 'PATH': 'b'}},
                       {'command': [sys.executable, 'x' * 1100]}):
            with self.subTest(fields=list(change)), self.assertRaises(ValueError):
                run_netonly(**{**base, **change})


@unittest.skipUnless(sys.platform == 'win32', 'Requires actual Windows logon APIs')
class NativeTests(unittest.TestCase):
    def test_new_logon_same_local_user_exact_arguments_and_exit_code(self):
        with tempfile.TemporaryDirectory(prefix='erpl118 netonly ') as directory:
            root = Path(directory)
            result = root / 'result.json'
            child = root / 'child.py'
            child.write_text('import json,sys,subprocess\n'
                + 'sys.path.insert(0, ' + repr(str(Path(__file__).parent.resolve())) + ')\n'
                + 'from test_windows_netonly import session_id\n'
                + 'from pathlib import Path\n'
                + 'Path(sys.argv[1]).write_text(json.dumps({"session": session_id(), '
                + '"user": subprocess.check_output(["whoami"],text=True).strip(), "args": sys.argv[2:]}))\n'
                + 'raise SystemExit(7)\n')
            password = secrets.token_urlsafe(24)
            arguments = ['value with spaces', 'quoted"value', 'trailing\\']
            before = session_id()
            code = run_netonly([sys.executable, str(child), str(result), *arguments],
                'erpl118-test', 'ERPL118.TEST', password, cwd=root,
                environment={key: value for key, value in os.environ.items() if key and '=' not in key}, timeout=30)
            self.assertEqual(code, 7)
            report = json.loads(result.read_text())
            self.assertNotEqual(report['session'], before)
            self.assertEqual(session_id(), before, 'Parent logon session changed')
            self.assertEqual(report['user'], subprocess.check_output(['whoami'], text=True).strip())
            self.assertEqual(report['args'], arguments)
            self.assertNotIn(password, result.read_text())

    def test_timeout_removes_descendants(self):
        with tempfile.TemporaryDirectory(prefix='erpl118-netonly-') as directory:
            root = Path(directory)
            child = root / 'child.py'
            pid_file = root / 'pid.txt'
            child.write_text('import subprocess,sys,time\nfrom pathlib import Path\n'
                + 'p=subprocess.Popen([sys.executable,"-c","import time; time.sleep(120)"])\n'
                + 'Path(sys.argv[1]).write_text(str(p.pid))\ntime.sleep(120)\n')
            with self.assertRaises(TimeoutError):
                run_netonly([sys.executable, str(child), str(pid_file)], 'erpl118-test',
                    'ERPL118.TEST', secrets.token_urlsafe(24), cwd=root,
                    environment={key: value for key, value in os.environ.items() if key and '=' not in key}, timeout=10)
            self.assertTrue(pid_file.exists(), 'Child never started; timeout cleanup was not exercised')
            kernel = ctypes.WinDLL('kernel32', use_last_error=True)
            kernel.OpenProcess.argtypes = [wintypes.DWORD, wintypes.BOOL, wintypes.DWORD]
            kernel.OpenProcess.restype = wintypes.HANDLE
            kernel.WaitForSingleObject.argtypes = [wintypes.HANDLE, wintypes.DWORD]
            kernel.WaitForSingleObject.restype = wintypes.DWORD
            kernel.CloseHandle.argtypes = [wintypes.HANDLE]
            process = kernel.OpenProcess(0x00100000, False, int(pid_file.read_text()))
            if process:
                try:
                    self.assertEqual(kernel.WaitForSingleObject(process, 5000), 0,
                                     'Grandchild survived timeout')
                finally:
                    kernel.CloseHandle(process)
            else:
                self.assertEqual(ctypes.get_last_error(), 87, 'Cannot verify descendant termination')


if __name__ == '__main__':
    unittest.main()
