"""Offline behavioral tests for the release wheel notice injection CLI."""

import base64
import csv
import hashlib
import io
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
import zipfile
from email.parser import BytesParser
from email import policy


HELPER = Path(__file__).resolve().parents[2] / "scripts/ci/wheel_licenses.py"
DIST_INFO = "erpl_adt-2026.11.29.dist-info"
LICENSES = ("LICENSE", "ERPL-PROTO-LICENSE", "ERPL-PROTO-NOTICE", "REPROC-LICENSE")


class WheelLicensesTest(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.directory = Path(self.temporary.name)
        self.wheel = self.directory / "erpl_adt-2026.11.29-py3-none-linux_x86_64.whl"
        self.notices = self.directory / "notices"
        self.notices.mkdir()
        for name in LICENSES:
            (self.notices / name).write_bytes((name + "\nApproved public notice.\n").encode())

    def make_wheel(self, *, missing=None, extra=None):
        files = {
            "erpl_adt/bin/erpl-adt": b"\x7fELF\x00binary fixture\xff",
            f"{DIST_INFO}/METADATA": (
                b"Metadata-Version: 2.1\nName: erpl-adt\nVersion: 2026.11.29\n"
                b"License: Apache-2.0 AND BUSL-1.1\n"
                b"Summary: Unicode CLI \xc3\xa4\n\nDescription body.\n"
            ),
            f"{DIST_INFO}/WHEEL": b"Wheel-Version: 1.0\nTag: py3-none-linux_x86_64\n",
            f"{DIST_INFO}/RECORD": b"old-record\n",
        }
        if missing:
            del files[f"{DIST_INFO}/{missing}"]
        if extra:
            files.update(extra)
        with zipfile.ZipFile(self.wheel, "w") as archive:
            archive.comment = b"release artifact"
            for name, content in files.items():
                info = zipfile.ZipInfo(name, (2026, 11, 29, 1, 2, 4))
                info.create_system = 3
                info.external_attr = (0o100755 if name.endswith("/erpl-adt") else 0o100644) << 16
                info.compress_type = zipfile.ZIP_DEFLATED
                info.comment = b"preserved entry"
                archive.writestr(info, content)

    def test_macos_requires_and_embeds_mit_notice(self):
        self.make_wheel(extra={f"{DIST_INFO}/WHEEL":
            b"Wheel-Version: 1.0\nTag: py3-none-macosx_11_0_arm64\n"})
        original = self.wheel.read_bytes()
        rejected = self.run_helper()
        self.assertNotEqual(rejected.returncode, 0, 'Missing macOS MIT notice was accepted')
        self.assertEqual(self.wheel.read_bytes(), original)
        notice = b"MIT Kerberos distribution notice\n"
        (self.notices / 'MIT-KRB5-NOTICE').write_bytes(notice)
        accepted = self.run_helper()
        self.assertEqual(accepted.returncode, 0, accepted.stderr)
        with zipfile.ZipFile(self.wheel) as archive:
            self.assertEqual(archive.read(f"{DIST_INFO}/licenses/MIT-KRB5-NOTICE"), notice)
            self.assertIn(b'License-File: MIT-KRB5-NOTICE', archive.read(f"{DIST_INFO}/METADATA"))
            self.assertIn(b'MIT-KRB5-NOTICE', archive.read(f"{DIST_INFO}/RECORD"))

    def run_helper(self):
        return subprocess.run(
            [sys.executable, str(HELPER), str(self.wheel), str(self.notices)],
            capture_output=True, text=True, check=False,
        )

    def test_round_trip_preserves_binary_zip_metadata_and_records_every_file(self):
        self.make_wheel()
        binary_path = "erpl_adt/bin/erpl-adt"
        with zipfile.ZipFile(self.wheel) as original:
            binary = original.read(binary_path)
            original_info = original.getinfo(binary_path)
        # A second run must replace notices/headers, not create duplicate entries.
        for _ in range(2):
            result = self.run_helper()
            self.assertEqual(result.returncode, 0, result.stderr)
            with zipfile.ZipFile(self.wheel) as archive:
                self.assertEqual(archive.comment, b"release artifact")
                self.assertEqual(archive.read(binary_path), binary)
                info = archive.getinfo(binary_path)
                for attr in ("external_attr", "create_system", "date_time", "compress_type", "comment"):
                    self.assertEqual(getattr(info, attr), getattr(original_info, attr))
                metadata = BytesParser(policy=policy.default).parsebytes(archive.read(f"{DIST_INFO}/METADATA"))
                self.assertEqual(metadata["Metadata-Version"], "2.4")
                self.assertEqual(metadata["License-Expression"], "Apache-2.0 AND BUSL-1.1")
                self.assertIsNone(metadata["License"])
                self.assertEqual(metadata["Summary"], "Unicode CLI ä")
                self.assertEqual(metadata.get_all("License-File"), list(LICENSES))
                self.assertEqual(metadata.get_payload(), "Description body.\n")
                for name in LICENSES:
                    self.assertEqual(archive.read(f"{DIST_INFO}/licenses/{name}"),
                                     (self.notices / name).read_bytes())
                names = archive.namelist()
                self.assertEqual(len(names), len(set(names)))
                rows = list(csv.reader(io.StringIO(archive.read(f"{DIST_INFO}/RECORD").decode())))
                self.assertEqual(len(rows), len(names))
                self.assertEqual({row[0] for row in rows}, set(names))
                for name, digest, size in rows:
                    if name == f"{DIST_INFO}/RECORD":
                        self.assertEqual((digest, size), ("", ""))
                    else:
                        data = archive.read(name)
                        expected = base64.urlsafe_b64encode(hashlib.sha256(data).digest()).rstrip(b"=").decode()
                        self.assertEqual(digest, "sha256=" + expected)
                        self.assertEqual(size, str(len(data)))

    def test_invalid_structure_is_rejected_without_modifying_wheel(self):
        cases = [
            {"missing": "METADATA"}, {"missing": "WHEEL"}, {"missing": "RECORD"},
            {"extra": {"other-1.dist-info/METADATA": b"Name: other\n"}},
            {"extra": {"../outside": b"unsafe"}},
            {"extra": {f"{DIST_INFO}/RECORD.jws": b"signature"}},
            {"extra": {f"{DIST_INFO}/METADATA": b"not metadata"}},
        ]
        for case in cases:
            with self.subTest(case=case):
                self.make_wheel(**case)
                before = self.wheel.read_bytes()
                result = self.run_helper()
                self.assertNotEqual(result.returncode, 0)
                self.assertIn("error:", result.stderr)
                self.assertEqual(self.wheel.read_bytes(), before)

    def test_missing_approved_notice_leaves_wheel_unchanged(self):
        self.make_wheel()
        (self.notices / "ERPL-PROTO-NOTICE").unlink()
        before = self.wheel.read_bytes()
        result = self.run_helper()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("ERPL-PROTO-NOTICE", result.stderr)
        self.assertEqual(self.wheel.read_bytes(), before)


if __name__ == "__main__":
    unittest.main()
