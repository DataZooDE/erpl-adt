"""T1: the token files are exactly what design/tokens.json generates, and readable.

No SQL: tokens are presentation only. Needs no binary and no conftest fixture.
"""
import copy
import importlib.util
import re
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[3]
SCRIPT = ROOT / "scripts" / "gen_ui_tokens.py"
THEME = ROOT / "packages" / "erpl-adt-ui" / "src" / "theme"
CSS = THEME / "tokens.css"
MODULE = THEME / "tokens.css.ts"


def _generator():
    spec = importlib.util.spec_from_file_location("gen_ui_tokens", SCRIPT)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def test_checked_in_outputs_match_the_source():
    gen = _generator()
    tokens = gen.load()
    assert CSS.read_text(encoding="utf-8") == gen.render_css(tokens)
    assert MODULE.read_text(encoding="utf-8") == gen.render_module(tokens)
    assert gen.ANOFOX.read_text(encoding="utf-8") == gen.render_anofox(tokens)


def test_check_mode_passes_on_a_clean_tree():
    done = subprocess.run([sys.executable, str(SCRIPT), "--check"],
                          capture_output=True, text=True)
    assert done.returncode == 0, done.stdout + done.stderr


def test_a_changed_token_reaches_both_outputs():
    gen = _generator()
    tokens = copy.deepcopy(gen.load())
    tokens["color"]["canvas"] = "#FEDCBA"
    assert "--canvas-bg: #FEDCBA;" in gen.render_css(tokens)
    assert "--canvas-bg: #FEDCBA;" in gen.render_module(tokens)


def test_css_uses_the_escurel_names_and_has_a_dark_variant():
    css = CSS.read_text(encoding="utf-8")
    for name in ("--canvas-bg", "--sidebar-bg", "--inset-bg", "--ink", "--line",
                 "--primary-soft", "--radius-md", "--font-mono", "--ink-subtle-on-sidebar"):
        assert f"{name}:" in css
    assert "prefers-color-scheme: dark" in css
    assert ':root[data-theme="dark"]' in css
    # The apps are single-file and offline: nothing may be fetched.
    assert "http:" not in css and "https:" not in css and "@import" not in css


# Every text colour on every background it is meant for.
PAIRS = [
    ("ink", "canvas-bg"), ("ink", "sidebar-bg"),
    ("ink-muted", "canvas-bg"), ("ink-muted", "sidebar-bg"), ("ink-muted", "neutral-soft"),
    ("ink-subtle", "canvas-bg"), ("ink-subtle", "inset-bg"),
    ("ink-subtle-on-sidebar", "sidebar-bg"), ("ink-subtle-on-sidebar", "neutral-soft"),
    ("primary", "canvas-bg"), ("primary", "sidebar-bg"), ("primary", "primary-soft"),
    ("ink", "primary-soft"), ("ink-muted", "primary-soft"),
    ("on-primary", "primary"), ("success", "success-soft"),
    ("warning-ink", "warning-soft"), ("warning", "canvas-bg"), ("danger", "danger-soft"),
]


def _palette(mode):
    """The opaque colours of one palette, read from the generated CSS itself."""
    css = CSS.read_text(encoding="utf-8")
    start = css.index(":root {" if mode == "light" else ':root[data-theme="dark"] {')
    block = css[start:css.index("}", start)]
    return dict(re.findall(r"--([a-z0-9-]+): (#[0-9A-F]{6});", block))


def _contrast(a, b):
    def luminance(value):
        channels = (int(value[i:i + 2], 16) / 255 for i in (1, 3, 5))
        r, g, b_ = (c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
                    for c in channels)
        return 0.2126 * r + 0.7152 * g + 0.0722 * b_
    x, y = luminance(a), luminance(b)
    return (max(x, y) + 0.05) / (min(x, y) + 0.05)


@pytest.mark.parametrize("mode", ["light", "dark"])
def test_text_colours_meet_wcag_aa(mode):
    palette = _palette(mode)
    failures = [f"{text} on {back}: {_contrast(palette[text], palette[back]):.2f}"
                for text, back in PAIRS if _contrast(palette[text], palette[back]) < 4.5]
    assert failures == []


# Body text, secondary text and accent text are readable on every surface of the UI,
# whatever the pair list above happens to name.
SURFACES = ["canvas-bg", "sidebar-bg", "inset-bg"]


@pytest.mark.parametrize("mode", ["light", "dark"])
@pytest.mark.parametrize("text", ["ink", "ink-muted", "primary"])
def test_text_muted_and_accent_on_every_surface(mode, text):
    palette = _palette(mode)
    got = {back: round(_contrast(palette[text], palette[back]), 2) for back in SURFACES}
    assert {back: ratio for back, ratio in got.items() if ratio < 4.5} == {}


def _over(mode, name, back):
    """A translucent token as it looks on a surface."""
    css = CSS.read_text(encoding="utf-8")
    start = css.index(":root {" if mode == "light" else ':root[data-theme="dark"] {')
    r, g, b, a = re.search(rf"--{name}: rgba\((\d+), (\d+), (\d+), ([0-9.]+)\);",
                           css[start:]).groups()
    base = _palette(mode)[back]
    return "#%02X%02X%02X" % tuple(
        round(int(base[i:i + 2], 16) * (1 - float(a)) + int(c) * float(a))
        for i, c in zip((1, 3, 5), (r, g, b)))


@pytest.mark.parametrize("mode", ["light", "dark"])
def test_selected_and_hovered_rows_stay_readable(mode):
    palette = _palette(mode)
    failures = []
    for surface in ("canvas-bg", "sidebar-bg"):
        # selected: the accent tint of a sidebar link or a tree row; hover: the sidebar's line tint
        # secondary text in them is muted, not subtle, which would be too faint on a tint
        for tint, texts in (("primary-nav", ("primary", "ink", "ink-muted")),
                            ("line", ("ink", "ink-muted"))):
            back = _over(mode, tint, surface)
            failures += [f"{t} on {tint}/{surface}: {_contrast(palette[t], back):.2f}"
                         for t in texts if _contrast(palette[t], back) < 4.5]
    assert failures == []


@pytest.mark.parametrize("mode", ["light", "dark"])
def test_the_primary_button_is_readable_hovered(mode):
    palette = _palette(mode)
    assert _contrast(palette["on-primary"], palette["primary-hover"]) >= 4.5


def test_the_sidebar_needs_its_own_subtle_ink():
    light = _palette("light")
    assert _contrast(light["ink-subtle"], light["canvas-bg"]) >= 4.5
    assert _contrast(light["ink-subtle"], light["sidebar-bg"]) < 4.5
    assert light["ink-subtle-on-sidebar"] == "#606F85"
