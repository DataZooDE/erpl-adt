"""`catalog webui` on a catalog file, and a JSON-RPC client for its /mcp."""

import contextlib
import json
import os
import shutil
import socket
import subprocess
import tempfile
import time
import urllib.error
import urllib.request
from pathlib import Path

START_TIMEOUT_SECONDS = 20
_OPENER = urllib.request.build_opener(urllib.request.ProxyHandler({}))  # loopback only


class McpError(RuntimeError):
    """A JSON-RPC error answer."""

    def __init__(self, error: dict):
        super().__init__(f"{error.get('code')}: {error.get('message')}")
        self.code = error.get("code")
        self.data = error.get("data")


class McpToolError(RuntimeError):
    """A tools/call answer with isError."""


def free_port() -> int:
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


class McpServer:
    def __init__(self, base_url: str, db: Path, process: subprocess.Popen):
        self.base_url = base_url
        self.db = db
        self._process = process

    def raw(self, method: str, params: dict | None = None) -> dict:
        """The whole JSON-RPC response."""
        body = {"jsonrpc": "2.0", "id": 1, "method": method, "params": params or {}}
        request = urllib.request.Request(
            f"{self.base_url}/mcp", data=json.dumps(body).encode(),
            headers={"Content-Type": "application/json"}, method="POST")
        with _OPENER.open(request, timeout=30) as response:
            return json.loads(response.read())

    def rpc(self, method: str, params: dict | None = None) -> dict:
        answer = self.raw(method, params)
        if "error" in answer:
            raise McpError(answer["error"])
        return answer["result"]

    def call(self, name: str, arguments: dict) -> dict:
        """The tools/call result object (content, structuredContent, isError)."""
        return self.rpc("tools/call", {"name": name, "arguments": arguments})

    def tool(self, name: str, arguments: dict) -> dict:
        """The tool's structuredContent."""
        result = self.call(name, arguments)
        if result.get("isError"):
            raise McpToolError(result["content"][0]["text"])
        return result["structuredContent"]

    def stop(self) -> None:
        """Releases the database file, so that SQL can read what was written."""
        if self._process.poll() is None:
            self._process.terminate()
            try:
                self._process.wait(timeout=10)
            except subprocess.TimeoutExpired:
                self._process.kill()
                self._process.wait(timeout=10)


@contextlib.contextmanager
def serve_copy(binary: Path, db: Path):
    """Serve a throw-away copy of db (the server holds its file locked)."""
    with tempfile.TemporaryDirectory(prefix="ui-dod-mcp-") as scratch:
        copy = Path(scratch) / db.name
        shutil.copy(db, copy)
        port = free_port()
        log = open(Path(scratch) / "webui.log", "w+")
        process = subprocess.Popen(
            [str(binary), "catalog", "webui", str(copy), "--port", str(port),
             "--host", "127.0.0.1"],
            stdout=log, stderr=subprocess.STDOUT, cwd=scratch,
            env=dict(os.environ, DATAZOO_DISABLE_TELEMETRY="1"))
        server = McpServer(f"http://127.0.0.1:{port}", copy, process)
        try:
            deadline = time.monotonic() + START_TIMEOUT_SECONDS
            while True:
                if process.poll() is not None or time.monotonic() > deadline:
                    log.seek(0)
                    raise RuntimeError(f"catalog webui did not start: {log.read()[-2000:]}")
                try:
                    _OPENER.open(f"{server.base_url}/healthz", timeout=2).close()
                    break
                except (urllib.error.URLError, ConnectionError):
                    time.sleep(0.1)
            yield server
        finally:
            server.stop()
            log.close()
