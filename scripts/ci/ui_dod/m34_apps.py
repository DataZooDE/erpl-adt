"""The lineage and sync MCP apps, built from the sources into a scratch directory (the committed
dist/ is rebuilt by the coordinator), and the test host's address of one."""

import json
import shutil
import subprocess
from pathlib import Path
from urllib.parse import urlencode

import pytest

import export_fixtures

KIT = export_fixtures.REPO / "packages" / "erpl-adt-ui"
LIMIT = 250 * 1024


def build(out: Path) -> Path:
    """Runs build.mjs on a copy of the sources; returns its dist/mcp-apps."""
    if not shutil.which("node") or not (KIT / "node_modules" / "esbuild").is_dir():
        pytest.skip("needs node and `npm ci` in packages/erpl-adt-ui")
    shutil.copytree(KIT / "src", out / "src")
    shutil.copy(KIT / "build.mjs", out)
    shutil.copy(KIT / "package.json", out)
    shutil.copy(KIT / "tsconfig.json", out)  # says how decorators compile
    (out / "node_modules").symlink_to(KIT / "node_modules")
    subprocess.run(["node", "build.mjs"], cwd=out, check=True, capture_output=True, timeout=120)
    return out / "dist" / "mcp-apps"


def check_single_file(app: Path) -> None:
    html = app.read_text(encoding="utf-8")
    assert len(app.read_bytes()) < LIMIT
    assert "erpl-" in html and "<script>" in html, "the built app, not the stub"
    assert "<script src" not in html and "<link" not in html
    assert "https://" not in html
    assert html.replace("http://www.w3.org/", "").count("http://") == 0


def host_url(base: str, app: str, tool: str, args: dict) -> str:
    return f"{base}/e2e/host.html?" + urlencode({"app": app, "tool": tool, "args": json.dumps(args)})
