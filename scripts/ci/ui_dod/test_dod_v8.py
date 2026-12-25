"""V8, UC8: the Feed export view offers the scopes SQL finds, and its command works."""

import os
import shlex
import shutil
import subprocess

import browser
import devserve
import export_fixtures
import fake_bw_sap

KIT = export_fixtures.REPO / "packages" / "erpl-adt-ui"
FORMATS = (("json", "JSON feed"), ("openmetadata", "OpenMetadata"), ("mermaid", "Mermaid"))

# Bundles a page holding only the view, so the test does not depend on the shell around it.
BUILD = """
import * as esbuild from 'esbuild';
await esbuild.build({
  stdin: {
    contents: `
      import './src/components/export';
      import { HttpTransport } from './src/transport/http';
      document.querySelector('erpl-feed-export').transport = new HttpTransport();
    `,
    resolveDir: '.', loader: 'ts',
  },
  bundle: true, format: 'esm', outfile: process.argv[1] + '/view.js', logLevel: 'silent',
});
"""


def _run(binary, command, cwd):
    """The command as the view writes it, pointed at the fake BW server."""
    words = shlex.split(command)
    assert words[0] == "erpl-adt"
    server = fake_bw_sap.serve()
    try:
        result = subprocess.run(
            [str(binary), "--host", "127.0.0.1", "--port", str(server.server_port),
             "--user", "DOD", "--password", "dod", "--client", "001", *words[1:]],
            capture_output=True, text=True, timeout=120, cwd=cwd,
            env=dict(os.environ, DATAZOO_DISABLE_TELEMETRY="1"))
    finally:
        server.shutdown()
        server.server_close()
    assert result.returncode == 0, result.stderr[-2000:]
    return result.stdout


def _check_output(sql, fmt, output):
    names = [r["technical_name"] for r in sql("v8_scope_names", scope=fake_bw_sap.INFOAREA)]
    assert len(names) == 11
    if fmt == "openmetadata":
        # OpenMetadata is DDIC and CDS only; this catalog has neither.
        assert {r["domain"] for r in sql("v8_scopes")} == {"BW"}
        assert '"tables":[]' in output.replace(" ", "").replace("\n", "")
    else:
        for name in names:
            assert name in output, f"{fmt} feed lacks {name}"


def test_payload_equals_sql(sql, mcp):
    hits = mcp.tool("catalog_search", {"query": "", "max_results": 500})["hits"]
    counts = {}
    for hit in hits:
        if "package_or_infoarea" in hit:
            key = (hit["domain"], hit["package_or_infoarea"])
            counts[key] = counts.get(key, 0) + 1
    want = [((r["domain"], r["scope"]), r["n"]) for r in sql("v8_scopes")]
    assert sorted(counts.items()) == want == [(("BW", "ZFIXTURES"), 11)]


def test_build_takes_an_infoarea_in_every_format(erpl_binary, sql, tmp_path):
    for fmt, _ in FORMATS:
        command = f"erpl-adt catalog build --sid A4H --infoarea ZFIXTURES --format {fmt}"
        _check_output(sql, fmt, _run(erpl_binary, command, tmp_path))


def _page(out):
    subprocess.run(["node", "--input-type=module", "-e", BUILD, "--", str(out)],
                   cwd=KIT, check=True, timeout=60)
    theme = KIT / "src" / "theme"
    css = "".join((theme / name).read_text() for name in ("tokens.css", "base.css")
                  if (theme / name).is_file())
    (out / "view.css").write_text(css, encoding="utf-8")
    (out / "index.html").write_text(
        '<!doctype html><meta charset="utf-8"><link rel="stylesheet" href="/view.css">'
        '<erpl-feed-export></erpl-feed-export><script type="module" src="/view.js"></script>',
        encoding="utf-8")


@browser.browser_test
def test_command_in_the_browser_runs(erpl_binary, sql, mcp, tmp_path):
    assert shutil.which("node"), "needs node and `npm ci` in packages/erpl-adt-ui"
    _page(tmp_path)
    [system] = [r["system_sid"] for r in sql("v8_systems")]
    scopes = sql("v8_scopes")
    with devserve.serving(mcp.base_url, web_dir=tmp_path) as url:
        for fmt, title in FORMATS:
            actions = [{"wait": scopes[0]["scope"]}, {"click": title}]
            lines = browser.text(url, actions=actions)
            assert f"objects, {scopes[0]['n']} listed in it" in " ".join(lines)
            if "System ID" in " ".join(lines):
                actions += [{"click": "System ID"}, {"type": system}]
            [command] = [line for line in browser.text(url, actions=actions)
                         if line.startswith("erpl-adt catalog build")]
            assert command == ("erpl-adt catalog build --sid A4H --infoarea ZFIXTURES "
                               f"--format {fmt}")
            _check_output(sql, fmt, _run(erpl_binary, command, tmp_path))
        shot = os.environ.get("UI_DOD_SHOTS")
        if shot:
            # One system in the catalog: there is no System ID box to fill.
            actions = [{"wait": "ZFIXTURES"}, {"click": "OpenMetadata"}]
            browser.screenshot(url, os.path.join(shot, "export-ZFIXTURES.png"), actions=actions)
