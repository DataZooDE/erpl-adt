"""Read and screenshot a page in the system chromium, via the kit's test/e2e/driver.mjs.

A browser test is decorated with `browser_test`; it runs only under `make ui-dod-browser`.

Actions run in order before the text is read:
  {"wait": "text"}     until the text is on the page
  {"click": "text"}    click the element that shows the text ("exact": false for a part)
  {"type": "text"}     type into the focused element
  {"route": "/entity/x"}  navigate inside the app, as a link does
  {"press": "Enter"}   press a key
  {"scroll": 600}      mouse wheel, in pixels
  {"drag": "css", "by": [dx, dy]}  press the mouse on the element, move and let go
  {"dblclick": "css"}
  {"tap": "css"}       click the first element matching the selector (pierces shadow roots)
  {"focus": "css"}     focus it
  {"hover": "css"}     move the mouse over it
  {"tabThrough": 40}   press Tab up to that often; the stops are in the answer
  {"colorScheme": "dark"}  switch the preferred colour scheme
"""

import contextlib
import json
import os
import subprocess
import warnings
from pathlib import Path

import pytest

DRIVER = (Path(__file__).resolve().parents[3]
          / "packages" / "erpl-adt-ui" / "test" / "e2e" / "driver.mjs")
DESKTOP = (1440, 900)

warnings.filterwarnings("ignore", category=pytest.PytestUnknownMarkWarning)


def browser_test(test):
    """Mark `test` as `-m browser`, and skip it in the runs that have no browser setup."""
    skip = pytest.mark.skipif(not os.environ.get("UI_DOD_BROWSER"),
                              reason="browser test: run `make ui-dod-browser`")
    return pytest.mark.browser(skip(test))


def app_url(base_url: str, location: str = "/") -> str:
    """The web UI at a route."""
    return base_url.rstrip("/") + location


def _drive(request: dict) -> dict:
    result = subprocess.run(["node", str(DRIVER)], input=json.dumps(request),
                            capture_output=True, text=True, timeout=180, env=os.environ)
    if result.returncode != 0:
        raise RuntimeError(f"browser driver failed: {result.stderr[-3000:]}")
    return json.loads(result.stdout)


def text(url: str, selector: str | None = None, actions: list | None = None,
         viewport=DESKTOP) -> list[str]:
    """The lines of text on the page, through shadow roots and frames.

    With a selector (CSS, pierces open shadow roots), the lines of the elements it matches."""
    return _drive({"url": url, "selector": selector, "actions": actions or [],
                   "viewport": list(viewport)})["texts"]


def screenshot(url: str, path: Path, viewport=DESKTOP, actions: list | None = None,
               color_scheme: str = "light") -> None:
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    _drive({"url": url, "screenshot": str(path), "actions": actions or [],
            "viewport": list(viewport), "colorScheme": color_scheme})


def read(url: str, attribute: tuple[str, str] | None = None, actions: list | None = None,
         viewport=DESKTOP, color_scheme: str = "light", tauri: dict | None = None,
         screenshot_to: Path | None = None) -> dict:
    """After the actions: {"texts", "attributes" of the elements matching attribute[0],
    "url", "requests" the page made, "calls" to the mock host, CSP "violations"}.

    `tauri` installs the desktop app's mock host, see mockTauri in the driver."""
    if screenshot_to:
        Path(screenshot_to).parent.mkdir(parents=True, exist_ok=True)
    return _drive({"url": url, "attribute": list(attribute) if attribute else None,
                   "actions": actions or [], "viewport": list(viewport),
                   "colorScheme": color_scheme, "tauri": tauri,
                   "screenshot": str(screenshot_to) if screenshot_to else None})


class Session:
    """One browser and one page for many reads. A read without a url goes on where the
    last one stopped."""

    def __init__(self, timezone: str):
        self.timezone = timezone
        self._process = subprocess.Popen(["node", str(DRIVER), "--session"], text=True,
                                         stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                         env=os.environ)

    def read(self, url: str | None = None, actions: list | None = None, selector: str | None = None,
             attribute: tuple[str, str] | None = None, viewport=DESKTOP, color_scheme="light",
             screenshot: Path | None = None) -> dict:
        """As `read`, with "errors" (of the page since the last read), "focused", "stops" and
        "backgrounds" (of the body of every frame). An attribute "style:x" reads a computed
        style, "rect" the box on screen."""
        if screenshot:
            Path(screenshot).parent.mkdir(parents=True, exist_ok=True)
        request = {"url": url, "actions": actions or [], "selector": selector,
                   "attribute": list(attribute) if attribute else None, "viewport": list(viewport),
                   "colorScheme": color_scheme, "timezone": self.timezone,
                   "screenshot": str(screenshot) if screenshot else None}
        self._process.stdin.write(json.dumps(request) + "\n")
        self._process.stdin.flush()
        line = self._process.stdout.readline()
        if not line:
            raise RuntimeError("the browser driver stopped")
        answer = json.loads(line)
        if "failure" in answer:
            raise RuntimeError(f"browser driver failed: {answer['failure'][-3000:]}")
        return answer

    def close(self) -> None:
        self._process.stdin.close()
        self._process.wait(timeout=30)


@contextlib.contextmanager
def session(timezone: str = "UTC"):
    open_session = Session(timezone)
    try:
        yield open_session
    finally:
        open_session.close()
