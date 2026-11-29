import importlib.util
from pathlib import Path
import unittest


spec = importlib.util.spec_from_file_location(
    "audit", Path(__file__).resolve().parents[2] / "scripts/ci/release_binary_check.py")
audit = importlib.util.module_from_spec(spec)
spec.loader.exec_module(audit)


class DependencyTests(unittest.TestCase):
    def test_architecture_requires_matching_binary_header(self):
        import tempfile
        headers = [(b'\x7fELF\x02\x01' + bytes(12) + b'\x3e\x00', 'x86_64'),
                   (b'\xcf\xfa\xed\xfe\x07\x00\x00\x01', 'x86_64'),
                   (b'\xcf\xfa\xed\xfe\x0c\x00\x00\x01', 'arm64'),
                   (b'MZ' + bytes(58) + b'\x40\x00\x00\x00PE\x00\x00\x64\x86', 'x86_64')]
        with tempfile.TemporaryDirectory() as directory:
            binary = Path(directory) / 'app'
            for header, expected in headers:
                binary.write_bytes(header)
                audit.check_architecture(binary, expected)
                with self.assertRaises(ValueError):
                    audit.check_architecture(binary, 'arm64' if expected == 'x86_64' else 'x86_64')
            for invalid in [b'', b'MZ', b'\x7fELF\x01\x01' + bytes(30), b'unknown']:
                binary.write_bytes(invalid)
                with self.assertRaises(ValueError):
                    audit.check_architecture(binary, 'x86_64')

    def test_linux_system_dependencies(self):
        output = "linux-vdso.so.1 (0x123)\nlibc.so.6 => /lib/x86_64-linux-gnu/libc.so.6 (0x456)\n/lib64/ld-linux-x86-64.so.2 (0x789)\n"
        self.assertEqual(len(audit.check_dependencies("linux", output)), 3)

    def test_linux_rejects_unresolved_and_unexpected(self):
        for output in ["libssl.so.3 => /lib/libssl.so.3 (0x123)",
                       "libstdc++.so.6 => /lib/libstdc++.so.6 (0x123)",
                       "libsapnwrfc.so => not found", "libc.so.6 => not found",
                       "libc.so.6 => /tmp/libc.so.6 (0x123)", "garbage", ""]:
            with self.subTest(output=output), self.assertRaises(ValueError):
                audit.check_dependencies("linux", output)

    def test_macos_system_only(self):
        self.assertEqual(audit.check_dependencies("darwin", "build/erpl-adt:\n\t/usr/lib/libSystem.B.dylib (compatibility version 1.0.0, current version 1351.0.0)\n"), ["/usr/lib/libSystem.B.dylib"])
        for library in ["@rpath/libssl.dylib", "/usr/local/lib/libcrypto.dylib", "garbage"]:
            with self.subTest(library=library), self.assertRaises(ValueError):
                audit.check_dependencies("darwin", "app:\n\t" + library)

    def test_windows_casefold_and_system_api_sets(self):
        self.assertEqual(audit.check_dependencies("win32", "DLL Name: RstrtMgr.DLL", "objdump"), ["RstrtMgr.DLL"])
        output = "Image has the following dependencies:\n\n    KERNEL32.dll\n    api-ms-win-core-file-l1-1-0.dll\n    ADVAPI32.DLL\n\n  Summary\n        1000 .text\n"
        self.assertEqual(len(audit.check_dependencies("win32", output, "dumpbin")), 3)
        self.assertEqual(audit.check_dependencies("win32", "DLL Name: USER32.dll\nDLL Name: WS2_32.dll", "objdump"), ["USER32.dll", "WS2_32.dll"])

    def test_macos_rejects_vendor_libraries_even_in_system_paths(self):
        for library in ["libsapnwrfc.dylib", "libsapcrypto.dylib", "libssl.3.dylib", "libcrypto.3.dylib", "libstdc++.6.dylib"]:
            with self.subTest(library=library), self.assertRaises(ValueError):
                audit.check_dependencies("darwin", "app:\n\t/usr/lib/" + library + " (compatibility version 1.0.0, current version 1.0.0)")

    def test_windows_rejects_non_system_and_malformed(self):
        for dll in ["libsapcrypto.dll", "sapnwrfc.dll", "VCRUNTIME140.dll", "MSVCP140.dll", "libssl-3-x64.dll", "unknown.dll"]:
            with self.subTest(dll=dll), self.assertRaises(ValueError):
                audit.check_dependencies("win32", "DLL Name: " + dll, "objdump")
        for output in ["", "DLL Name:", "DLL Name: KERNEL32.dll extra"]:
            with self.subTest(output=output), self.assertRaises(ValueError):
                audit.check_dependencies("win32", output, "objdump")

    def test_rfc_probe_requires_actual_protocol_and_specific_error(self):
        error = '{"error":{"category":"connection","operation":"OpenRfcConnection","endpoint":"SADT_REST_RFC_ENDPOINT","message":"failed to fill whole buffer","exit_code":1}}'
        audit.check_rfc_result(1, error, b"\x00\x00\x00\x04test")
        for code, stderr, wire in [(0, error, b"\x00\x00\x00\x04test"), (1, error, b""),
                                  (1, error, b"GET / HTTP/1.1"), (1, "generic failure", b"test"),
                                  (99, '{"error":{"message":"RFC tunnel support is not enabled"}}', b"")]:
            with self.subTest(stderr=stderr), self.assertRaises(ValueError):
                audit.check_rfc_result(code, stderr, wire)


if __name__ == "__main__":
    unittest.main()
