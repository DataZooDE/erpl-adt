"""The MCP apps for the browser layer: built from today's sources, outside dist/, and served by
devserve with the scripted host of test/e2e/host.html."""

import contextlib
import json
import re
import shutil
import subprocess
import urllib.parse
from pathlib import Path

import pytest

import devserve
import export_fixtures

KIT = export_fixtures.REPO / "packages" / "erpl-adt-ui"
BUILD = """
import { pathToFileURL } from 'node:url';
const [kit, root] = process.argv.slice(1);
const { build } = await import(pathToFileURL(kit + '/build.mjs'));
await build({ root });
"""


BADGE = re.compile(r" (?:ADSO|HCPR|IOBJ|ELEM|REP|RKF|CKF|RSDS|TRFN|DTPA|CUBE|MPRO)(?: [A-Z]{3})?$")


def build(out: Path) -> Path:
    """`npm run build` into out/dist; returns out."""
    if not shutil.which("node") or not (KIT / "node_modules" / "esbuild").is_dir():
        pytest.skip("needs node and `npm ci` in packages/erpl-adt-ui")
    for name in ("src", "node_modules", "tsconfig.json"):
        (out / name).symlink_to(KIT / name)
    built = subprocess.run(["node", "--input-type=module", "-e", BUILD, "--", str(KIT), str(out)],
                           capture_output=True, text=True, timeout=180)
    assert built.returncode == 0, built.stderr[-3000:]
    return out


@contextlib.contextmanager
def hosting(server, built: Path):
    """`url(app, tool, arguments)` of the scripted host in front of `server`."""
    with devserve.serving(server.base_url, web_dir=built / "dist" / "web",
                          apps_dir=built / "dist" / "mcp-apps") as base:
        def url(app: str, tool: str, arguments: dict) -> str:
            query = urllib.parse.urlencode(
                {"app": app, "tool": tool, "args": json.dumps(arguments)})
            return f"{base}/e2e/host.html?{query}"
        yield url


def unbadged(lines: list[str]) -> list[str]:
    """The lines without the type badge behind an object's name."""
    return [BADGE.sub("", line) for line in lines]


def section(lines: list[str], start: str, end: str | None = None) -> list[str]:
    """The lines under the heading `start`, up to the heading `end`."""
    rest = lines[lines.index(start) + 1:]
    return rest[:rest.index(end)] if end and end in rest else rest
