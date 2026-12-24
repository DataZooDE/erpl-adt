#!/usr/bin/env python3
"""A stand-in for the server tool `catalog_lineage_diagram`, for a binary that does not have it
yet: the walk is SQL, the picture is drawn by the anofox_visualization extension through the
`duckdb` CLI. Also writes the kit's sample payloads (x_graph_*) with it.

Usage: diagram_sample.py [--binary build/erpl-adt]
"""

import argparse
import contextlib
import json
import sys
import tempfile
import threading
import urllib.request
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import export_fixtures  # noqa: E402
import fixture_catalog  # noqa: E402
import sqlq  # noqa: E402

LANES = {"RSDS": "Source", "TRFN": "Transformation", "DTPA": "Transformation",
         "ADSO": "Storage", "HCPR": "Virtual", "ELEM": "Query"}

# (case, entity, direction, max_depth): what the kit's screens ask for.
SAMPLES = [
    ("x_graph_down_zsdr01", "ZSDR01", "down", 5),
    ("x_graph_both_zsdr01", "ZSDR01", "both", 5),
    ("x_graph_up_zsdc01", "ZSDC01", "up", 5),
    ("x_graph_thumb_zsdr01", "ZSDR01", "both", 2),
]


def _draw(db: Path, nodes: list, edges: list, variant: str) -> str:
    def q(value):
        return sqlq._literal(value)

    rows = ", ".join(
        f"({q(n['id'])}, {q(n['technical_name'])}, {q(n['lane'])})" for n in nodes)
    links = ", ".join(
        f"{{'source': {q(e['from_id'])}, 'target': {q(e['to_id'])}, 'style': 'flow'}}"
        for e in edges)
    links = f"[{links}]" if links else "NULL"
    theme = ", theme := 'dark'" if variant == "dark" else ""
    return sqlq.run(
        db,
        "LOAD anofox_visualization; "
        f"SELECT anofox_plot_diagram(n, edges := {links}, direction := 'LR'{theme}) AS svg "
        f"FROM (VALUES {rows}) n(id, title, lane)")[0]["svg"]


def diagram(sql: sqlq.Sql, arguments: dict) -> dict:
    """The structuredContent of the tool, from the catalog `sql` reads."""
    direction = arguments.get("direction", "both")
    depth = arguments.get("max_depth", 3)
    nodes = [dict(row, lane=LANES.get(row["object_type"], "Storage")) for row in sql(
        "x_graph_walk", id=arguments["id"], direction=direction, max_depth=depth)]
    edges = sql("x_graph_edges", ids=[n["id"] for n in nodes])
    deeper = sql("x_graph_walk", id=arguments["id"], direction=direction, max_depth=depth + 1)
    return {
        "svg": _draw(sql.db, nodes, edges, arguments.get("variant", "light")),
        "renderer": "anofox",
        "nodes": nodes,
        "edges": edges,
        "truncated": len(deeper) > len(nodes),
    }


TOOL = "catalog_lineage_diagram"


@contextlib.contextmanager
def standing_in(backend: str, sql: sqlq.Sql, renderer: str = "anofox"):
    """The base URL of a proxy in front of `backend` that answers the diagram tool itself;
    renderer "none" answers as a server without the extension does."""
    opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))

    class Handler(BaseHTTPRequestHandler):
        def _send(self, body: bytes) -> None:
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def _forward(self, data: bytes | None) -> None:
            request = urllib.request.Request(
                backend + self.path, data=data,
                headers={"Content-Type": "application/json"} if data is not None else {})
            with opener.open(request, timeout=30) as response:
                self._send(response.read())

        def do_GET(self):
            self._forward(None)

        def do_POST(self):
            data = self.rfile.read(int(self.headers.get("Content-Length", 0)))
            request = json.loads(data)
            params = request.get("params", {})
            if request.get("method") != "tools/call" or params.get("name") != TOOL:
                return self._forward(data)
            if renderer == "none":
                answer = {"svg": None, "renderer": "none", "reason": "extension not available",
                          "nodes": [], "edges": [], "truncated": False}
            else:
                answer = diagram(sql, params["arguments"])
            self._send(json.dumps({"jsonrpc": "2.0", "id": request["id"],
                                   "result": {"structuredContent": answer}}).encode())

        def log_message(self, *args):
            pass

    httpd = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
    threading.Thread(target=httpd.serve_forever, daemon=True).start()
    try:
        yield f"http://127.0.0.1:{httpd.server_port}"
    finally:
        httpd.shutdown()
        httpd.server_close()


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, default=export_fixtures.default_binary())
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="ui-dod-graph-") as scratch:
        db = fixture_catalog.build(args.binary.resolve(), Path(scratch))
        sql = sqlq.Sql(export_fixtures.pin(db, Path(scratch)))
        for case, name, direction, depth in SAMPLES:
            entity = sql.id_of(name)
            calls = []
            for variant in ("light", "dark"):
                arguments = {"id": entity, "direction": direction, "max_depth": depth,
                             "variant": variant}
                calls.append({"tool": "catalog_lineage_diagram", "arguments": arguments,
                              "structuredContent": diagram(sql, arguments)})
            walk = sql("x_graph_walk", id=entity, direction=direction, max_depth=depth)
            export_fixtures._write(export_fixtures.FIXTURES_DIR / f"{case}.payload.json",
                                   {"case": case, "calls": calls})
            export_fixtures._write(export_fixtures.FIXTURES_DIR / f"{case}.expected.json",
                                   {"id": entity, "nodes": walk})
    return 0


if __name__ == "__main__":
    sys.exit(main())
