"""The catalog UI is the Lit kit and the Tauri app: the former toolkit must not come back.

Run with `python3 -m pytest scripts/ci/test_no_*.py`.
"""

import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
# Spelled in two parts so this file does not match itself.
WORD = "flut" + "ter"
# The changelog is history; the rework plan is deleted before the pull request.
ALLOWED = {"CHANGELOG.md", "docs/ui-escurel-rework-plan.md"}


def git(*args: str) -> list[str]:
    result = subprocess.run(["git", "-C", str(ROOT), *args], capture_output=True, text=True)
    assert result.returncode in (0, 1), result.stderr  # git grep: 1 = no match
    return result.stdout.splitlines()


def present_files() -> list[str]:
    """Tracked and new files that exist in the working tree."""
    listed = git("ls-files", "--cached", "--others", "--exclude-standard")
    return [f for f in listed if (ROOT / f).exists()]


def test_no_file_mentions_it():
    hits = git("grep", "-I", "-i", "-l", "--untracked", "-e", WORD)
    assert sorted(set(hits) - ALLOWED) == []


def test_no_file_of_it_remains():
    own = Path(__file__).resolve().relative_to(ROOT).as_posix()
    left = [f for f in present_files()
            if f != own and (WORD in f.lower() or f.endswith(".dart") or f.endswith("pubspec.yaml"))]
    assert left == []
