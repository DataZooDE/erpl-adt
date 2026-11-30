"""CMake must reject a shared D-Bus even if pkg-config finds it first."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest


@unittest.skipUnless(sys.platform.startswith('linux') and shutil.which('cmake') and shutil.which('pkg-config'),
                     'Linux native credential build check')
class StaticDbusTests(unittest.TestCase):
    def configure(self, suffix):
        with tempfile.TemporaryDirectory(prefix='erpl-dbus-linkage-') as directory:
            root = Path(directory)
            (root / 'lib/pkgconfig').mkdir(parents=True)
            (root / 'include').mkdir()
            (root / ('lib/libdbus-1.' + suffix)).touch()
            (root / 'lib/pkgconfig/dbus-1.pc').write_text(
                f'prefix={root}\nName: dbus\nDescription: test linkage fixture\nVersion: 1.16.2\n'
                'Libs: -L${prefix}/lib -ldbus-1\nCflags: -I${prefix}/include\n')
            module = Path(__file__).resolve().parents[2] / 'cmake/StaticDBus.cmake'
            (root / 'CMakeLists.txt').write_text(
                'cmake_minimum_required(VERSION 3.20)\nproject(linkage NONE)\n'
                f'include("{module}")\n')
            env = dict(os.environ)
            env.update(PKG_CONFIG_LIBDIR=str(root / 'lib/pkgconfig'), PKG_CONFIG_PATH='', CMAKE_PREFIX_PATH='')
            return subprocess.run(['cmake', '-S', str(root), '-B', str(root / 'build')],
                                  env=env, capture_output=True, text=True, timeout=30)

    def test_shared_client_is_rejected(self):
        result = self.configure('so')
        self.assertNotEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn('requires static libdbus', result.stdout + result.stderr)

    def test_static_client_is_accepted(self):
        result = self.configure('a')
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)


if __name__ == '__main__':
    unittest.main()
