"""Transparent ADT proxy that emulates release/activation differences.

Background (GitHub issue #35): on SAP_BASIS 7.40 the ADT discovery document
exposes only ``/sap/bc/adt/packages/settings`` — there is no per-package object
resource, so ``GET /sap/bc/adt/packages/<name>`` answers 404 for *every*
package, existing or not. On 7.5x / ABAP Cloud (the Docker trial we test
against) that resource exists and answers 200, so the 7.40 failure mode cannot
arise there.

This proxy sits in front of the real SAP system and reproduces exactly that one
difference: it returns 404 for ``GET /sap/bc/adt/packages/<name>`` and, when
``strip_packages_collection`` is set, drops the bare ``/sap/bc/adt/packages``
collection from the discovery document. Every other request — search,
nodestructure, CSRF, object CRUD — is forwarded to the live system untouched
and answered with real SAP data.

`bw_status` additionally short-circuits `/sap/bw/*` with a fixed status,
emulating a system whose BW ICF nodes were never activated (SAP answers 403
there, including on the CSRF fetch).

`hidden_routes` (GitHub issue #133) answers 404 for every path below the given
prefixes, emulating a release whose ADT framework does not serve them. Old ECC
systems have no ``/sap/bc/adt/ddic/tables``, for example. The body is the one a
live S/4 system sends for an unknown ADT route (`hidden_body="sap"`), or a bare
"Not Found" (`hidden_body="plain"`), because the body of a real ECC system is
not known: behaviour must not depend on it. The proxy records what was asked in
`requests`.

`fixed_answers` is a list of `(method, path_prefix, status, body)`: the first
match is answered without asking SAP. It stands for what a gateway or a failing
resource in front of SAP sends, such as an HTML page with HTTP 200.

`other_media_versions` rewrites the version of every `application/vnd...vN+xml`
in `Accept` to one SAP does not have. SAP itself then answers as a release does
that serves another version: HTTP 406 unless the client also accepts others.

`failing` (GitHub issue #133) is a list of texts; a request whose decoded "METHOD path"
contains one of them is answered with HTTP 500, emulating a temporary failure
for one object. The list can be changed while the proxy runs.

`answers` maps a path prefix to a fixed (status, content type, body), for an
answer the trial does not give: a captured ICF error page, or a BW route that
its release does not serve. Say in the test where the body comes from.

It is deliberately *not* a mock: no SAP response is synthesised except the
statuses an ICF tree would produce by itself for a route it does not serve, and
what a test passes in `answers`.
"""

import http.client
import re
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import unquote
from xml.sax.saxutils import escape

# Sub-resources that exist on 7.40 as well and must keep working. Everything
# else under /sap/bc/adt/packages/ is treated as a per-package object resource.
_PACKAGE_SUBRESOURCES = ("settings", "validation", "valuehelps")

_PACKAGE_OBJECT_RE = re.compile(r"^/sap/bc/adt/packages/([^/?]+)")

# Hop-by-hop headers that must not be relayed (RFC 7230 6.1).
_HOP_BY_HOP = {
    "connection", "keep-alive", "proxy-authenticate", "proxy-authorization",
    "te", "trailers", "transfer-encoding", "upgrade",
}


def _missing_route_body(path):
    """What ADT answers for a route it does not serve (captured from S/4 2025)."""
    route = escape(path.split("?")[0])
    return (
        '<?xml version="1.0" encoding="utf-8"?><exc:exception '
        'xmlns:exc="http://www.sap.com/abapxml/types/communicationframework">'
        '<namespace id="com.sap.adt"/><type id="ExceptionResourceNotFound"/>'
        f'<message lang="EN">Resource  {route} does not exist.</message>'
        f'<localizedMessage lang="EN">Resource  {route} does not exist.</localizedMessage>'
        '<properties><entry key="T100KEY-ID">SADT_RESOURCE</entry>'
        '<entry key="T100KEY-NO">002</entry>'
        f'<entry key="T100KEY-V2">{route}</entry></properties></exc:exception>'
    ).encode()


def _is_package_object_resource(path):
    """True if `path` addresses a per-package object resource."""
    match = _PACKAGE_OBJECT_RE.match(path)
    if not match:
        return False
    first_segment = match.group(1).lower()
    return not first_segment.startswith(_PACKAGE_SUBRESOURCES)


class _Handler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    # Injected by Sap740Proxy.
    upstream_host = ""
    upstream_port = 0
    strip_packages_collection = False
    # When set, every /sap/bw/ request is answered with this status instead of
    # being forwarded — emulating a system whose BW ICF nodes were never
    # activated. SAP answers 403 there, including on the CSRF fetch.
    bw_status = None
    hidden_routes = ()
    hidden_body = "sap"
    answers = {}
    requests = None
    fixed_answers = ()
    other_media_versions = False
    failing = ()

    def _answer_404(self, body, content_type):
        self._answer(404, content_type, body)

    def _answer(self, status, content_type, body):
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def _is_hidden(self):
        path = self.path.split("?")[0].lower()
        return any(path == route or path.startswith(route + "/")
                   for route in self.hidden_routes)

    def log_message(self, format, *args):  # noqa: A002 — silence stderr spam
        pass

    def _handle(self):
        self.requests.append((self.command, self.path))
        if self._is_hidden():
            if self.hidden_body == "plain":
                self._answer_404(b"Not Found", "text/plain")
            else:
                self._answer_404(_missing_route_body(self.path), "application/xml")
            return

        for method, prefix, status, body in self.fixed_answers:
            if self.command == method and self.path.startswith(prefix):
                self.rfile.read(int(self.headers.get("Content-Length") or 0))
                data = body.encode()
                self.send_response(status)
                self.send_header("Content-Type", "text/html")
                self.send_header("Content-Length", str(len(data)))
                self.end_headers()
                self.wfile.write(data)
                return

        if any(text in f"{self.command} {unquote(self.path)}" for text in self.failing):
            length = int(self.headers.get("Content-Length") or 0)
            self.rfile.read(length)
            self.send_response(500)
            self.send_header("Content-Length", "0")
            self.end_headers()
            return

        for prefix, (status, content_type, body) in self.answers.items():
            if self.path.startswith(prefix):
                # Read the request body, or the connection cannot be reused.
                self.rfile.read(int(self.headers.get("Content-Length") or 0))
                self._answer(status, content_type, body.encode())
                return

        if self.bw_status is not None and self.path.startswith("/sap/bw/"):
            body = b"Forbidden"
            self.send_response(self.bw_status)
            self.send_header("Content-Type", "text/plain")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
            return

        if self.command == "GET" and _is_package_object_resource(self.path):
            body = b"Not Found"
            self.send_response(404)
            self.send_header("Content-Type", "text/plain")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
            return

        length = int(self.headers.get("Content-Length") or 0)
        payload = self.rfile.read(length) if length else None

        headers = {
            k: v for k, v in self.headers.items()
            if k.lower() not in _HOP_BY_HOP and k.lower() != "accept-encoding"
        }
        # Ask upstream for identity encoding so response bodies stay
        # inspectable (the discovery rewrite below operates on raw bytes).
        headers["Accept-Encoding"] = "identity"
        headers["Host"] = f"{self.upstream_host}:{self.upstream_port}"
        if self.other_media_versions:
            for key in [k for k in headers if k.lower() == "accept"]:
                headers[key] = re.sub(r"\.v\d+\+xml", ".v99+xml", headers[key])

        conn = http.client.HTTPConnection(
            self.upstream_host, self.upstream_port, timeout=300,
        )
        try:
            conn.request(self.command, self.path, body=payload, headers=headers)
            response = conn.getresponse()
            body = response.read()

            if (self.strip_packages_collection
                    and self.path.startswith("/sap/bc/adt/discovery")):
                body = _strip_packages_collection(body)

            self.send_response(response.status)
            for key, value in response.getheaders():
                if key.lower() in _HOP_BY_HOP or key.lower() == "content-length":
                    continue
                self.send_header(key, value)
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
        finally:
            conn.close()

    do_GET = _handle
    do_POST = _handle
    do_PUT = _handle
    do_DELETE = _handle
    do_HEAD = _handle


def _strip_packages_collection(body):
    """Drop the bare `/sap/bc/adt/packages` collection from a discovery doc.

    7.40 lists only the `settings` service under the Packages workspace.
    """
    return re.sub(
        rb'<app:collection[^>]*href="/sap/bc/adt/packages"[^>]*>.*?</app:collection>',
        b"",
        body,
        flags=re.DOTALL,
    )


class Sap740Proxy:
    """Context manager exposing a local port that emulates 7.40 package routing."""

    def __init__(self, upstream_host, upstream_port,
                 strip_packages_collection=False, bw_status=None,
                 hidden_routes=(), hidden_body="sap",
                 fixed_answers=(), other_media_versions=False, failing=(),
                 answers=None):
        self.requests = []
        handler = type(
            "BoundHandler", (_Handler,),
            {
                "upstream_host": upstream_host,
                "upstream_port": upstream_port,
                "strip_packages_collection": strip_packages_collection,
                "bw_status": bw_status,
                "hidden_routes": tuple(route.lower() for route in hidden_routes),
                "hidden_body": hidden_body,
                "answers": answers or {},
                "requests": self.requests,
                "fixed_answers": tuple(fixed_answers),
                "other_media_versions": other_media_versions,
                "failing": failing,
            },
        )
        self._server = ThreadingHTTPServer(("127.0.0.1", 0), handler)
        self._thread = None

    @property
    def port(self):
        return self._server.server_address[1]

    def __enter__(self):
        self._thread = threading.Thread(
            target=self._server.serve_forever, daemon=True,
        )
        self._thread.start()
        return self

    def __exit__(self, *exc):
        self._server.shutdown()
        self._server.server_close()
        if self._thread is not None:
            self._thread.join(timeout=10)
        return False
