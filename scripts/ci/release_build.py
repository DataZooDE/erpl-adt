#!/usr/bin/env python3
"""Build the RFC-enabled release without exposing private compiler output."""
import argparse
from datetime import date
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile


def dependency_settings(root):
    text = (root / "cmake/ErplProto.cmake").read_text()
    revision = re.search(r'set\(ERPL_PROTO_REVISION "([0-9a-f]{40})"\)', text)
    toolchain = re.search(r'set\(ERPL_ADT_RUST_TOOLCHAIN "([0-9.]+)"', text)
    if not revision or not toolchain:
        raise ValueError("Missing pinned RFC dependency revision or Rust toolchain")
    return revision[1], toolchain[1]


def run_private_stage(label, command, *, cwd, env):
    # Never upload this log or echo compiler diagnostics: they can contain
    # private Rust source snippets. Release artifacts are explicitly listed.
    try:
        with tempfile.TemporaryFile(mode="w+b") as log:
            result = subprocess.run(command, cwd=cwd, env=env, stdout=log,
                                    stderr=subprocess.STDOUT, check=False)
    except OSError:
        raise RuntimeError(f"{label} could not start; verify the build tools and working directory") from None
    if result.returncode:
        raise RuntimeError(f"{label} failed (exit {result.returncode}); "
                           "reproduce in the private dependency validation workflow")
    print(f"{label} passed", flush=True)


def capture_private(command, *, cwd):
    """Read machine metadata without printing git diagnostics or command paths."""
    try:
        result = subprocess.run(command, cwd=cwd, capture_output=True, text=True, check=False)
    except OSError:
        raise RuntimeError("Private checkout verification could not start; verify Git and the checkout directory") from None
    if result.returncode:
        raise RuntimeError("Private checkout verification failed; verify the Git checkout")
    return result.stdout.strip()


def validate_version(version):
    if not re.fullmatch(r"[0-9]{4}\.[0-9]{2}\.[0-9]{2}(?:\.[1-9][0-9]*)?", version):
        raise ValueError("Release version must be YYYY.MM.DD or YYYY.MM.DD.N with a positive suffix")
    try:
        date(*map(int, version.split(".")[:3]))
    except ValueError:
        raise ValueError("Release version must contain a valid calendar date") from None


def verify_checkout(proto, revision):
    actual = capture_private(["git", "rev-parse", "HEAD"], cwd=proto)
    if actual != revision:
        raise ValueError("Private dependency checkout does not match the public pin")
    if capture_private(["git", "status", "--porcelain", "--untracked-files=normal"], cwd=proto):
        raise ValueError("Private dependency checkout must be clean at the public pin")


def vcpkg_toolchain(env):
    if not env.get("VCPKG_ROOT"):
        raise ValueError("Set VCPKG_ROOT to the installed vcpkg checkout")
    toolchain = Path(env["VCPKG_ROOT"]) / "scripts/buildsystems/vcpkg.cmake"
    if not toolchain.is_file():
        raise ValueError("VCPKG_ROOT must contain scripts/buildsystems/vcpkg.cmake")
    return toolchain


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--version", required=True)
    parser.add_argument("--triplet", required=True,
                        choices=["x64-linux", "arm64-osx", "x64-osx", "x64-windows-static"])
    parser.add_argument("--proto-source", type=Path, required=True)
    args = parser.parse_args()
    validate_version(args.version)
    root = Path(__file__).resolve().parents[2]
    proto = args.proto_source.resolve(strict=True)
    revision, _ = dependency_settings(root)
    env = os.environ.copy()
    env["CARGO_TERM_COLOR"] = "never"
    toolchain = vcpkg_toolchain(env)
    verify_checkout(proto, revision)
    configure = ["cmake", "-S", str(root), "-B", str(root / "build"), "-G", "Ninja",
                 "-DCMAKE_BUILD_TYPE=Release", f"-DERPL_ADT_VERSION={args.version}",
                 f"-DVCPKG_TARGET_TRIPLET={args.triplet}",
                 f"-DCMAKE_TOOLCHAIN_FILE={toolchain}", "-DERPL_ADT_WITH_RFC=ON",
                 f"-DFETCHCONTENT_SOURCE_DIR_ERPL_PROTO={proto}"]
    if args.triplet.endswith("-osx"):
        configure.append("-DCMAKE_OSX_ARCHITECTURES=" +
                         ("arm64" if args.triplet == "arm64-osx" else "x86_64"))
    run_private_stage("RFC release configure", configure, cwd=root, env=env)
    run_private_stage("RFC release build",
                      ["cmake", "--build", "build", "--parallel", "3"], cwd=root, env=env)


if __name__ == "__main__":
    try:
        main()
    except (ValueError, RuntimeError, OSError, subprocess.CalledProcessError) as error:
        print(f"Release build refused: {error}", file=sys.stderr)
        sys.exit(1)
