"""A stand-in BW system for CI: answers GETs from test/testdata/bw, 404 otherwise.

Only what `catalog sync --infoarea` reads. No SAP system is involved.
"""

import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

FIXTURES = Path(__file__).resolve().parents[2] / "test" / "testdata" / "bw"
INFOAREA = "ZFIXTURES"

# (type, name, fixture) listed in the InfoArea.
OBJECTS = (
    ("IOBJ", "0D_FC_PRICE", "live_iobj_0D_FC_PRICE.xml"),
    ("IOBJ", "0D_FC_N_STK", "live_iobj_0D_FC_N_STK.xml"),
    ("IOBJ", "0D_FC_CUST", "live_iobj_0D_FC_CUST.xml"),
    ("ADSO", "ZT133E1", "live_adso_ZT133E1.xml"),
    ("HCPR", "ZSDC01", "live_hcpr_ZSDC01.xml"),
    ("TRFN", "ZTRFN_COMPLEX", "bw_object_trfn_complex.xml"),
)


def _listing(objects) -> bytes:
    entries = "".join(
        '<atom:entry><atom:content type="application/xml">'
        f'<bwModel:object objectName="{name}" objectType="{kind}" objectVersion="A" '
        'objectStatus="ACT"/></atom:content>'
        f"<atom:id>/sap/bw/x/{name}/a</atom:id><atom:title>{name}</atom:title></atom:entry>"
        for kind, name in objects
    )
    return (
        '<atom:feed xmlns:atom="http://www.w3.org/2005/Atom" '
        f'xmlns:bwModel="http://www.sap.com/bw/modeling">{entries}</atom:feed>'
    ).encode()


def _routes():
    routes = [("infoproviderstructure/area/" + INFOAREA.lower(),
               _listing((kind, name) for kind, name, _ in OBJECTS))]
    for kind, name, fixture in OBJECTS:
        routes.append((f"/modeling/{kind.lower()}/{name.lower()}/", (FIXTURES / fixture).read_bytes()))
    for path in FIXTURES.glob("live_iobj_*.xml"):
        name = path.stem[len("live_iobj_"):].lower()
        routes.append((f"/modeling/iobj/{name}/", path.read_bytes()))
    routes.append(("is/xref", _listing(())))
    return routes


def serve(overrides: dict[str, bytes | None] | None = None) -> ThreadingHTTPServer:
    """Start on a free loopback port in the background; call shutdown() when done.

    `overrides` maps a route path fragment (e.g. "/modeling/iobj/0currency/") to
    the body served for it instead; None answers 404.
    """
    routes = list((overrides or {}).items()) + _routes()

    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):
            path = self.path.lower()
            body = next((b for part, b in routes if part in path), None)
            self.send_response(200 if body is not None else 404)
            self.send_header("Content-Type", "application/xml")
            self.send_header("Content-Length", str(len(body or b"")))
            self.end_headers()
            self.wfile.write(body or b"")

        def log_message(self, *args):
            pass

    server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    return server
