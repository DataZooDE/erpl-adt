"""Bounded CONNECT tunnel for acceptance tests; records headers, never TLS bytes."""
from contextlib import contextmanager
import select
import socket
import socketserver
import threading
import time


class RecordedHeaders(dict):
    """Dictionary access plus original duplicate-preserving wire fields."""
    def __init__(self, pairs=()):
        self.pairs = list(pairs)
        super().__init__(self.pairs)

    def count(self, name):
        return sum(key.lower() == name.lower() for key, _ in self.pairs)


@contextmanager
def connect_proxy(*, status=200, expected_authorization=None, challenge="Basic realm=\"test\"", allowed_authority=None, upstream=None):
    received = []

    class Handler(socketserver.StreamRequestHandler):
        def handle(self):
            self.connection.settimeout(5)
            try:
                line = self.rfile.readline(8192).decode('ascii')
                pairs = []
                for _ in range(100):
                    header = self.rfile.readline(8192)
                    if header == b'\r\n':
                        break
                    if not header:
                        return
                    name, value = header.decode('ascii').split(':', 1)
                    pairs.append((name.lower(), value.strip()))
                else:
                    return
                headers = RecordedHeaders(pairs)
                method, authority, _ = line.strip().split(' ')
                received.append((method, authority, headers))
                if allowed_authority is not None and authority != allowed_authority:
                    self.wfile.write(b'HTTP/1.1 403 Forbidden\r\nContent-Length: 0\r\nConnection: close\r\n\r\n')
                    self.wfile.flush()
                    return
                if status == 'close':
                    return
                if status == 'hang':
                    time.sleep(4)
                    return
                code = status
                if expected_authorization and headers.get('proxy-authorization') != expected_authorization:
                    code = 407
                if code != 200:
                    self.wfile.write(f'HTTP/1.1 {code} Proxy rejected\r\nProxy-Authenticate: {challenge}\r\nContent-Length: 0\r\nConnection: close\r\n\r\n'.encode())
                    self.wfile.flush()
                    return
                if method != 'CONNECT':
                    return
                host, port = authority.rsplit(':', 1)
                with socket.create_connection(upstream or (host.strip('[]'), int(port)), timeout=5) as origin:
                    self.wfile.write(b'HTTP/1.1 200 Connection established\r\n\r\n')
                    self.wfile.flush()
                    while True:
                        ready, _, _ = select.select([self.connection, origin], [], [], 5)
                        if not ready:
                            return
                        for source in ready:
                            data = source.recv(65536)
                            if not data:
                                return
                            (origin if source is self.connection else self.connection).sendall(data)
            except (OSError, ValueError, UnicodeError):
                return

    class Server(socketserver.ThreadingTCPServer):
        daemon_threads = True
        allow_reuse_address = True

    with Server(('127.0.0.1', 0), Handler) as server:
        worker = threading.Thread(target=server.serve_forever, daemon=True)
        worker.start()
        try:
            yield server.server_address[1], received
        finally:
            server.shutdown()
            worker.join(timeout=6)
