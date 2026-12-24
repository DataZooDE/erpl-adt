#!/usr/bin/env python3
"""Serve packages/erpl-adt-ui/dist/web and proxy /mcp and /healthz to a running
`catalog webui`, so a change of the kit needs no C++ rebuild.

Also serves the built MCP apps as /mcp-apps/<name>.html and the scripted app host
as /e2e/host.html?app=<name>&tool=<tool>&args=<json>.

Usage: devserve.py --backend http://127.0.0.1:8383 [--port 8390] [--web-dir …]
"""

import argparse
import contextlib
import mimetypes
import threading
import urllib.error
import urllib.request
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

KIT = Path(__file__).resolve().parents[3] / "packages" / "erpl-adt-ui"
WEB_DIR = KIT / "dist" / "web"
APPS_DIR = KIT / "dist" / "mcp-apps"
HOST_PAGE = KIT / "test" / "e2e" / "host.html"
TYPES = {".js": "application/javascript", ".mjs": "application/javascript",
         ".css": "text/css", ".svg": "image/svg+xml",
         ".json": "application/json"}
_OPENER = urllib.request.build_opener(urllib.request.ProxyHandler({}))


def _handler(backend: str, web_dir: Path, apps_dir: Path):
    class Handler(BaseHTTPRequestHandler):
        def _send(self, status: int, content_type: str, body: bytes) -> None:
            self.send_response(status)
            self.send_header("Content-Type", content_type)
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(body)

        def _proxy(self, data: bytes | None) -> None:
            request = urllib.request.Request(
                backend + self.path, data=data,
                headers={"Content-Type": "application/json"} if data is not None else {})
            try:
                with _OPENER.open(request, timeout=30) as resp:
                    self._send(resp.status, resp.headers.get("Content-Type", ""), resp.read())
            except urllib.error.HTTPError as e:
                self._send(e.code, e.headers.get("Content-Type", ""), e.read())

        def do_GET(self):
            path = self.path.split("?")[0]
            if path == "/healthz":
                return self._proxy(None)
            if path == "/e2e/host.html":
                file = HOST_PAGE
            elif path.startswith("/mcp-apps/"):
                file = (apps_dir / path.removeprefix("/mcp-apps/")).resolve()
                if not file.is_relative_to(apps_dir) or not file.is_file():
                    return self._send(404, "text/plain", b"no such app")
            else:
                file = (web_dir / path.lstrip("/")).resolve()
                if not file.is_relative_to(web_dir) or not file.is_file():
                    file = web_dir / "index.html"  # client-side routes
            content_type = (TYPES.get(file.suffix) or mimetypes.guess_type(file.name)[0]
                            or "application/octet-stream")
            self._send(200, content_type, file.read_bytes())

        def do_POST(self):
            if self.path.split("?")[0] != "/mcp":
                return self._send(404, "text/plain", b"not found")
            self._proxy(self.rfile.read(int(self.headers.get("Content-Length", 0))))

        def log_message(self, *args):
            pass

    return Handler


def server(backend: str, port: int = 0, web_dir: Path = WEB_DIR,
           apps_dir: Path = APPS_DIR) -> ThreadingHTTPServer:
    web_dir = Path(web_dir).resolve()
    if not (web_dir / "index.html").is_file():
        raise FileNotFoundError(f"{web_dir}/index.html: run `npm run build` in {KIT} first")
    handler = _handler(backend.rstrip("/"), web_dir, Path(apps_dir).resolve())
    return ThreadingHTTPServer(("127.0.0.1", port), handler)


@contextlib.contextmanager
def serving(backend: str, web_dir: Path = WEB_DIR, apps_dir: Path = APPS_DIR):
    """The base URL of a devserve running in the background."""
    httpd = server(backend, 0, web_dir, apps_dir)
    threading.Thread(target=httpd.serve_forever, daemon=True).start()
    try:
        yield f"http://127.0.0.1:{httpd.server_port}"
    finally:
        httpd.shutdown()
        httpd.server_close()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--backend", required=True)
    parser.add_argument("--port", type=int, default=8390)
    parser.add_argument("--web-dir", type=Path, default=WEB_DIR)
    args = parser.parse_args()
    httpd = server(args.backend, args.port, args.web_dir)
    print(f"http://127.0.0.1:{httpd.server_port}/", flush=True)
    httpd.serve_forever()
