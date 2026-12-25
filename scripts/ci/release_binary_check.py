#!/usr/bin/env python3
"""Audit a trusted, locally built release executable without contacting SAP.

Checks version, system-only dynamic dependencies, and actual RFC dispatch to a
loopback peer. This does not prove SNC authentication: loading the separately
installed SNC provider requires completing the gateway handshake first.
"""

import argparse
import json
import os
from pathlib import Path
import re
import shutil
import socket
import subprocess
import sys
import tempfile
import threading


WINDOWS_SYSTEM = set("kernel32 kernelbase advapi32 bcrypt bcryptprimitives crypt32 cryptbase "
                     "cryptnet ncrypt secur32 sspicli ws2_32 mswsock iphlpapi dnsapi user32 "
                     "userenv shell32 shlwapi ole32 oleaut32 rpcrt4 version winhttp wininet "
                     "normaliz ntdll gdi32 gdi32full comdlg32 comctl32 setupapi cfgmgr32 "
                     "netapi32 wldap32 psapi winmm imm32 usp10 uxtheme dwmapi powrprof "
                     "msvcrt ucrtbase synchronization runtimeobject rstrtmgr".split())


def check_architecture(binary, expected):
    """Read executable headers directly, without depending on platform tools."""
    actual = None
    with binary.open('rb') as stream:
        header = stream.read(64)
        if header.startswith(b'\x7fELF\x02\x01') and len(header) >= 20:
            actual = {62: 'x86_64', 183: 'arm64'}.get(int.from_bytes(header[18:20], 'little'))
        elif header.startswith(b'\xcf\xfa\xed\xfe') and len(header) >= 8:
            actual = {0x1000007: 'x86_64', 0x100000c: 'arm64'}.get(int.from_bytes(header[4:8], 'little'))
        elif header.startswith(b'MZ') and len(header) == 64:
            stream.seek(int.from_bytes(header[60:64], 'little'))
            pe = stream.read(6)
            if pe.startswith(b'PE\0\0') and len(pe) == 6:
                actual = {0x8664: 'x86_64', 0xaa64: 'arm64'}.get(int.from_bytes(pe[4:6], 'little'))
    if actual is None or actual != expected:
        raise ValueError(f'Binary architecture mismatch: expected {expected}, found {actual or "unknown"}')


def check_dependencies(platform, output, tool=None):
    """Parse tool output strictly and reject any non-system dependency."""
    dependencies = []
    if platform == "linux":
        for line in output.splitlines():
            if not line.strip():
                continue
            match = re.fullmatch(r"\s*(\S+)(?:\s+=>\s+(\S+))?\s+\(0x[0-9a-fA-F]+\)\s*", line)
            if not match:
                raise ValueError("Unresolved or malformed ldd dependency: " + line)
            name, resolved = match.groups()
            base = Path(name).name
            if not re.fullmatch(r"(?:linux-vdso\.so\.\d+|lib(?:c|m|pthread|dl|rt|resolv|util)\.so\.\d+|libgcc_s\.so\.1|ld-linux[^/]*\.so\.\d+)", base):
                raise ValueError("Non-system Linux dependency: " + name)
            location = resolved or name
            if not base.startswith("linux-vdso") and not location.startswith(("/lib/", "/lib64/", "/usr/lib/", "/usr/lib64/")):
                raise ValueError("Non-system Linux library location: " + location)
            dependencies.append(location)
    elif platform == "darwin":
        lines = output.splitlines()
        if not lines or not lines[0].endswith(":"):
            raise ValueError("Malformed otool header")
        for line in lines[1:]:
            if not line.strip():
                continue
            match = re.fullmatch(r"\s*(\S+) \(compatibility version [\d.]+, current version [\d.]+\)\s*", line)
            if not match or not match[1].startswith(("/usr/lib/", "/System/Library/")):
                raise ValueError("Non-system or malformed macOS dependency: " + line)
            dependencies.append(match[1])
    elif platform == "win32":
        if tool == "dumpbin":
            in_dependencies = False
            for line in output.splitlines():
                stripped = line.strip()
                if "following dependencies:" in stripped or "following delay load dependencies:" in stripped:
                    in_dependencies = True
                elif stripped == "Summary":
                    in_dependencies = False
                elif in_dependencies and stripped:
                    if not re.fullmatch(r"[\w.-]+\.dll", stripped, re.IGNORECASE):
                        raise ValueError("Malformed dumpbin dependency: " + line)
                    dependencies.append(stripped)
        elif tool == "objdump":
            for line in output.splitlines():
                if "DLL Name:" in line:
                    match = re.fullmatch(r"\s*DLL Name:\s*([\w.-]+\.dll)\s*", line, re.IGNORECASE)
                    if not match:
                        raise ValueError("Malformed objdump dependency: " + line)
                    dependencies.append(match[1])
        else:
            raise ValueError("Unknown Windows dependency tool")
        for name in dependencies:
            lower = name.casefold()
            if lower[:-4] not in WINDOWS_SYSTEM and not lower.startswith(("api-ms-win-", "ext-ms-win-")):
                raise ValueError("Non-system Windows dependency: " + name)
    else:
        raise ValueError("Unsupported platform: " + platform)
    if not dependencies:
        raise ValueError("Dependency tool returned no parsed dependencies")
    for dependency in dependencies:
        name = Path(dependency).name.casefold()
        if any(marker in name for marker in ("sapnwrfc", "sapcrypto", "libssl", "libcrypto", "libstdc++", "vcruntime", "msvcp")):
            raise ValueError("Forbidden release dependency: " + dependency)
    return dependencies


def check_rfc_result(returncode, stderr, wire):
    try:
        error = json.loads(stderr)["error"]
    except (ValueError, KeyError, TypeError) as exc:
        raise ValueError("RFC probe did not return structured error JSON") from exc
    if (returncode != 1 or error.get("exit_code") != 1
            or error.get("operation") != "OpenRfcConnection"
            or error.get("endpoint") != "SADT_REST_RFC_ENDPOINT"
            or error.get("category") != "connection"
            or "not enabled" in error.get("message", "").lower()):
        raise ValueError("RFC probe did not reach the compiled RFC connection implementation: " + stderr)
    if len(wire) < 5 or int.from_bytes(wire[:4], "big") != len(wire) - 4:
        raise ValueError("RFC probe did not send a complete length-prefixed NI frame")


def rfc_probe(binary, cwd, env):
    # CLI exposes a two-digit system number, whose secure gateway is port 48NN.
    with socket.socket() as listener:
        for sysnr in range(90, 100):
            try:
                listener.bind(("127.0.0.1", 4800 + sysnr))
                break
            except OSError:
                if sysnr == 99:
                    raise ValueError("No loopback gateway probe port available (4890-4899)")
        listener.listen(1)
        listener.settimeout(10)
        observed = []
        failures = []

        def peer():
            try:
                with listener.accept()[0] as connection:
                    connection.settimeout(5)
                    wire = bytearray()
                    while len(wire) < 4 or len(wire) < 4 + int.from_bytes(wire[:4], "big"):
                        chunk = connection.recv(4096)
                        if not chunk:
                            break
                        wire.extend(chunk)
                        if len(wire) >= 4 and int.from_bytes(wire[:4], "big") > 65536:
                            raise ValueError("Unexpected probe frame size")
                    observed.append(bytes(wire))
                    # EOF deliberately stops before any logon or authentication.
            except (OSError, ValueError) as exc:
                failures.append(str(exc))

        thread = threading.Thread(target=peer, daemon=True)
        thread.start()
        try:
            result = subprocess.run([str(binary), "--auth", "snc", "--host", "127.0.0.1",
                "--port", "1", "--client", "001", "--sysnr", str(sysnr),
                "--snc-library", str(cwd / "absent-snc-provider"),
                "--snc-partner", "p:CN=ReleaseProbe", "--json", "discover", "services"],
                cwd=cwd, env=env, capture_output=True, text=True, timeout=15)
        finally:
            thread.join(timeout=11)
        if failures or thread.is_alive():
            raise ValueError("Loopback RFC peer failed: " + "; ".join(failures))
        check_rfc_result(result.returncode, result.stderr, observed[0] if observed else b"")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, required=True)
    parser.add_argument("--expected-version", required=True, help="Exact version without the erpl-adt prefix")
    parser.add_argument("--expected-arch", choices=['x86_64', 'arm64'], required=True)
    args = parser.parse_args()
    binary = args.binary.resolve(strict=True)
    check_architecture(binary, args.expected_arch)
    env = {key: value for key, value in os.environ.items()
           if not key.startswith(("SAP_", "ERPL_ADT_", "SNC_")) and key != "SECUDIR"}
    env["DATAZOO_DISABLE_TELEMETRY"] = "1"
    with tempfile.TemporaryDirectory(prefix="erpl-release-audit-") as directory:
        cwd = Path(directory)
        version = subprocess.run([str(binary), "--version"], cwd=cwd, env=env,
                                 capture_output=True, text=True, timeout=15)
        if version.returncode or version.stdout.strip() != "erpl-adt " + args.expected_version:
            raise ValueError("Release version mismatch: " + version.stdout.strip())
        if sys.platform == "linux":
            tool, command = "ldd", ["ldd", str(binary)]
        elif sys.platform == "darwin":
            tool, command = "otool", ["otool", "-L", str(binary)]
        elif sys.platform == "win32":
            tool = "dumpbin" if shutil.which("dumpbin") else "objdump"
            command = [tool, "/DEPENDENTS" if tool == "dumpbin" else "-p", str(binary)]
        else:
            raise ValueError("Unsupported platform: " + sys.platform)
        inspected = subprocess.run(command, capture_output=True, text=True, timeout=30, check=True)
        dependencies = check_dependencies(sys.platform, inspected.stdout, tool)
        rfc_probe(binary, cwd, env)
        print(json.dumps({"version": args.expected_version, "architecture": args.expected_arch, "dependencies": dependencies,
                          "rfc_loopback_dispatch": "passed", "snc_authentication": "not tested"}))


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        print("Release binary audit failed: " + str(error), file=sys.stderr)
        sys.exit(1)
