"""T1: the Dart and CSS token files are exactly what design/tokens.json generates.

No SQL: tokens are presentation only. Needs no binary and no conftest fixture.
"""
import copy
import importlib.util
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SCRIPT = ROOT / "scripts" / "gen_ui_tokens.py"
DART = ROOT / "flutter/erpl_catalog_kit/lib/theme/escurel_tokens.g.dart"
CSS = ROOT / "mcp-apps/src/styles/tokens.css"


def _generator():
    spec = importlib.util.spec_from_file_location("gen_ui_tokens", SCRIPT)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def test_checked_in_outputs_match_the_source():
    gen = _generator()
    tokens = gen.load()
    assert DART.read_text(encoding="utf-8") == gen.render_dart(tokens)
    assert CSS.read_text(encoding="utf-8") == gen.render_css(tokens)


def test_check_mode_passes_on_a_clean_tree():
    done = subprocess.run([sys.executable, str(SCRIPT), "--check"],
                          capture_output=True, text=True)
    assert done.returncode == 0, done.stdout + done.stderr


def test_a_changed_token_reaches_both_outputs():
    gen = _generator()
    tokens = copy.deepcopy(gen.load())
    tokens["color"]["canvas"] = "#FEDCBA"
    assert "0xFFFEDCBA" in gen.render_dart(tokens)
    assert "--canvas-bg: #FEDCBA;" in gen.render_css(tokens)


def test_css_uses_the_escurel_names_and_has_a_dark_variant():
    css = CSS.read_text(encoding="utf-8")
    for name in ("--canvas-bg", "--sidebar-bg", "--inset-bg", "--ink", "--line",
                 "--primary-soft", "--radius-md", "--font-mono"):
        assert f"{name}:" in css
    assert "prefers-color-scheme: dark" in css
    assert ':root[data-theme="dark"]' in css
    # The apps are single-file and offline: nothing may be fetched.
    assert "http:" not in css and "https:" not in css and "@import" not in css
