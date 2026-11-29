import contextlib
import importlib.util
import io
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch


spec = importlib.util.spec_from_file_location(
    "release_build", Path(__file__).resolve().parents[2] / "scripts/ci/release_build.py")
build = importlib.util.module_from_spec(spec)
spec.loader.exec_module(build)


class ReleaseBuildTests(unittest.TestCase):
    def test_private_compiler_output_never_escapes(self):
        # An actual failed child writes a private-looking diagnostic to both
        # streams. Neither stream nor the raised error may contain its text.
        with tempfile.TemporaryDirectory() as directory:
            stdout, stderr = io.StringIO(), io.StringIO()
            with contextlib.redirect_stdout(stdout), contextlib.redirect_stderr(stderr):
                with self.assertRaises(RuntimeError) as error:
                    build.run_private_stage("Build", [sys.executable, "-c",
                        "import sys; print('PRIVATE SOURCE'); print('PRIVATE SOURCE', file=sys.stderr); sys.exit(7)"],
                        cwd=directory, env=os.environ.copy())
            self.assertIn("exit 7", str(error.exception))
            self.assertNotIn("PRIVATE SOURCE", stdout.getvalue() + stderr.getvalue() + str(error.exception))

    def test_launch_failure_does_not_leak_private_path(self):
        with self.assertRaises(RuntimeError) as error:
            build.run_private_stage("Build", ["/PRIVATE_SOURCE_TREE/not-a-command"], cwd=Path.cwd(), env={})
        self.assertNotIn("PRIVATE_SOURCE_TREE", str(error.exception))

    def test_versions_are_actual_dates_with_optional_positive_suffix(self):
        for version in ["2026.11.29", "2024.02.29", "2026.11.29.1"]:
            build.validate_version(version)
        for version in ["v2026.11.29", "2026.02.30", "2025.02.29", "2026.13.01", "2026.11.29.0", "2026.11.29.01", "2026.11.29\n", "2026.11.29;echo secret"]:
            with self.subTest(version=version), self.assertRaises(ValueError):
                build.validate_version(version)

    def test_pin_requires_exact_clean_checkout(self):
        revision = "a" * 40
        for head, status in [("b" * 40, ""), (revision, " M src/private.rs\n"), (revision, "?? src/new.rs\n")]:
            with self.subTest(head=head, status=status), patch.object(build, "capture_private", side_effect=[head, status]):
                with self.assertRaises(ValueError):
                    build.verify_checkout(Path("private"), revision)
        with patch.object(build, "capture_private", side_effect=[revision, ""]):
            build.verify_checkout(Path("private"), revision)

    def test_git_error_suppresses_diagnostics(self):
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaises(RuntimeError) as error:
                build.capture_private([sys.executable, "-c", "import sys; print('PRIVATE_DIAGNOSTIC', file=sys.stderr); sys.exit(3)"], cwd=directory)
        self.assertNotIn("PRIVATE_DIAGNOSTIC", str(error.exception))

    def test_private_failure_has_no_os_level_output_leak(self):
        # Capture the entire helper process, including inherited child file
        # descriptors (redirect_stdout alone cannot detect those leaks).
        script = ("import importlib.util, os, sys; "
                  "s=importlib.util.spec_from_file_location('b', sys.argv[1]); "
                  "b=importlib.util.module_from_spec(s); s.loader.exec_module(b)\n"
                  "try:\n b.run_private_stage('Build', [sys.executable, '-c', "
                  "\"import sys; print('PRIVATE_SOURCE'); print('PRIVATE_SOURCE',file=sys.stderr); sys.exit(7)\"], "
                  "cwd=os.getcwd(), env=os.environ.copy())\n"
                  "except RuntimeError as error:\n print(error, file=sys.stderr); sys.exit(1)")
        result = subprocess.run([sys.executable, "-c", script, str(Path(build.__file__))],
                                capture_output=True, text=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("exit 7", result.stderr)
        self.assertNotIn("PRIVATE_SOURCE", result.stdout + result.stderr)

    def test_real_git_checkout_pin_and_dirty_state(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            def git(*arguments):
                return subprocess.run(["git", *arguments], cwd=root, capture_output=True,
                                      text=True, check=True).stdout.strip()
            git("init")
            (root / "source.txt").write_text("dummy source")
            git("add", "source.txt")
            git("-c", "user.name=Test", "-c", "user.email=test@example.invalid",
                "-c", "commit.gpgsign=false", "commit", "-m", "fixture")
            revision = git("rev-parse", "HEAD")
            build.verify_checkout(root, revision)
            with self.assertRaises(ValueError):
                build.verify_checkout(root, "0" * 40)
            (root / "source.txt").write_text("changed")
            with self.assertRaises(ValueError):
                build.verify_checkout(root, revision)

    def test_vcpkg_error_is_actionable(self):
        with self.assertRaisesRegex(ValueError, "VCPKG_ROOT"):
            build.vcpkg_toolchain({})
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, "vcpkg.cmake"):
                build.vcpkg_toolchain({"VCPKG_ROOT": directory})
            expected = Path(directory) / "scripts/buildsystems/vcpkg.cmake"
            expected.parent.mkdir(parents=True)
            expected.write_text("# test")
            self.assertEqual(build.vcpkg_toolchain({"VCPKG_ROOT": directory}), expected)


if __name__ == "__main__":
    unittest.main()
