"""Paste the documented PowerShell setup into a real terminal, without SAP access.

This POSIX regression complements native Windows console acceptance; it does not
claim Windows terminal equivalence. Only a fixed, public dummy value is entered.
"""
import os
from pathlib import Path
import re
import shutil
import signal
import subprocess
import tempfile
import time
import unittest

GUIDE = Path(__file__).resolve().parents[2] / 'docs/getting-started.md'
PWSH = shutil.which('pwsh')
DUMMY = 'first-run-public-dummy'


@unittest.skipUnless(os.name == 'posix' and PWSH, 'requires POSIX terminal and pwsh')
class PowerShellPasteTests(unittest.TestCase):
    def test_setup_with_line_editor(self):
        self.check_paste(False)

    def test_setup_without_line_editor(self):
        self.check_paste(True)

    def check_paste(self, remove_line_editor):
        import fcntl
        import pty
        import select
        import struct
        import termios

        text = GUIDE.read_text(encoding='utf-8')
        block = text.split('<!-- acceptance:first-run:powershell-setup -->', 1)[1]
        block = block.split('```powershell\n', 1)[1].split('```', 1)[0]
        with tempfile.TemporaryDirectory(prefix='first run prompt ') as directory:
            root = Path(directory)
            (root / 'SAP Profiles').mkdir()
            (root / 'SAP Profiles/sap.yaml').write_text('connection: {}\n')
            binary = root / 'erpl-adt.exe'
            binary.write_text('#!/bin/sh\nexit 99\n')
            binary.chmod(0o700)  # Discovery only: the setup never executes this file.
            environment = {key: value for key, value in os.environ.items()
                           if not key.startswith('ADT_')}
            environment.update(HOME=str(root), TERM='dumb',
                               PATH=str(root) + os.pathsep + environment['PATH'])
            master, slave = pty.openpty()
            fcntl.ioctl(slave, termios.TIOCSWINSZ, struct.pack('HHHH', 40, 160, 0, 0))
            startup = "function prompt { 'PROBE_READY> ' }"
            if remove_line_editor:
                startup = 'Remove-Module PSReadLine -ErrorAction SilentlyContinue; ' + startup
            process = subprocess.Popen(
                [PWSH, '-NoLogo', '-NoProfile', '-NoExit', '-Command', startup],
                stdin=slave, stdout=slave, stderr=slave, env=environment,
                start_new_session=True)
            os.close(slave)
            transcript = bytearray()
            stage = 0
            deadline = time.monotonic() + 60
            try:
                while time.monotonic() < deadline:
                    if not select.select([master], [], [], 0.1)[0]:
                        continue
                    try:
                        data = os.read(master, 65536)
                    except OSError:
                        break
                    if not data:
                        break
                    transcript.extend(data)
                    self.assertLess(len(transcript), 1_000_000, 'unexpected terminal output')
                    if b'\x1b[6n' in data:
                        os.write(master, b'\x1b[1;1R')
                    if stage == 0 and b'PROBE_READY> ' in transcript:
                        stage = 1
                        transcript.clear()
                        os.write(master, block.replace('\n', '\r').encode() + b'\r')
                    elif stage == 1 and re.search(rb'SAP password: ?$', transcript):
                        stage = 2
                        transcript.clear()
                        os.write(master, DUMMY.encode() + b'\r')
                    elif stage == 2 and b'PROBE_READY> ' in transcript:
                        stage = 3
                        transcript.clear()
                        check = (
                            f"if (($env:ADT_PASSWORD -ceq '{DUMMY}') -and "
                            "(Test-Path -LiteralPath $ADT_BINARY) -and "
                            "(Test-Path -LiteralPath $ADT_PROFILE) -and "
                            "($ADT_OBJECT -ceq '/sap/bc/adt/oo/classes/cl_abap_random')) "
                            "{ 'PROBE_PASS' } else { 'PROBE_FAIL' }; exit\r")
                        os.write(master, check.encode())
                cleaned = re.sub(rb'\x1b\[[0-?]*[ -/]*[@-~]', b'', transcript)
                self.assertEqual(stage, 3, f'setup did not complete interactive input; stage={stage}')
                self.assertRegex(cleaned, rb'(?:^|[\r\n])PROBE_PASS[\r\n]',
                                 'setup did not resolve paths and export entered dummy value')
            finally:
                if process.poll() is None:
                    os.killpg(process.pid, signal.SIGKILL)
                process.wait(timeout=5)
                os.close(master)


if __name__ == '__main__':
    unittest.main()
