"""Temporary native WinHTTP routing probe; no trust-store/global setting changes."""
import ctypes
from ctypes import wintypes
from contextlib import ExitStack
import http.server
import json
from pathlib import Path
import select
import socket
import ssl
import tempfile

from cryptography import x509
from cryptography.hazmat.primitives import serialization
from cryptography.hazmat.primitives.asymmetric import rsa
from cryptography.x509.oid import NameOID
from windows_proxy_acceptance import certificate, Server, serve

api = ctypes.WinDLL('winhttp', use_last_error=True)
api.WinHttpOpen.argtypes = [wintypes.LPCWSTR, wintypes.DWORD, wintypes.LPCWSTR, wintypes.LPCWSTR, wintypes.DWORD]
api.WinHttpOpen.restype = ctypes.c_void_p
api.WinHttpConnect.argtypes = [ctypes.c_void_p, wintypes.LPCWSTR, wintypes.WORD, wintypes.DWORD]
api.WinHttpConnect.restype = ctypes.c_void_p
api.WinHttpOpenRequest.argtypes = [ctypes.c_void_p, wintypes.LPCWSTR, wintypes.LPCWSTR, wintypes.LPCWSTR, wintypes.LPCWSTR, ctypes.c_void_p, wintypes.DWORD]
api.WinHttpOpenRequest.restype = ctypes.c_void_p
api.WinHttpSetOption.argtypes = [ctypes.c_void_p, wintypes.DWORD, ctypes.c_void_p, wintypes.DWORD]
api.WinHttpSetTimeouts.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int]
api.WinHttpSendRequest.argtypes = [ctypes.c_void_p, wintypes.LPCWSTR, wintypes.DWORD, ctypes.c_void_p, wintypes.DWORD, wintypes.DWORD, ctypes.c_size_t]
api.WinHttpReceiveResponse.argtypes = [ctypes.c_void_p, ctypes.c_void_p]
api.WinHttpCloseHandle.argtypes = [ctypes.c_void_p]

class ProxyInfo(ctypes.Structure):
    _fields_ = [('access', wintypes.DWORD), ('proxy', wintypes.LPWSTR), ('bypass', wintypes.LPWSTR)]

with tempfile.TemporaryDirectory() as directory, ExitStack() as stack:
    root = Path(directory)
    key = rsa.generate_private_key(public_exponent=65537, key_size=2048)
    name = x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, 'localhost')])
    cert = certificate(name, name, key.public_key(), key)
    (root/'cert.pem').write_bytes(cert.public_bytes(serialization.Encoding.PEM))
    (root/'key.pem').write_bytes(key.private_bytes(serialization.Encoding.PEM, serialization.PrivateFormat.PKCS8, serialization.NoEncryption()))
    counts = {'origin': 0, 'proxy': 0}
    class Origin(http.server.BaseHTTPRequestHandler):
        def log_message(self, *_): pass
        def do_GET(self):
            counts['origin'] += 1
            self.send_response(200)
            self.send_header('Content-Length', '2')
            self.end_headers()
            self.wfile.write(b'ok')
    plain_port = serve(stack, Server(('127.0.0.1', 0), Origin))
    tls = Server(('0.0.0.0', 0), Origin)
    context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    context.load_cert_chain(str(root/'cert.pem'), str(root/'key.pem'))
    tls.socket = context.wrap_socket(tls.socket, server_side=True)
    tls_port = serve(stack, tls)
    class Proxy(http.server.BaseHTTPRequestHandler):
        def log_message(self, *_): pass
        def do_GET(self):
            counts['proxy'] += 1
            self.send_response(200)
            self.send_header('Content-Length', '2')
            self.end_headers()
            self.wfile.write(b'ok')
        def do_CONNECT(self):
            counts['proxy'] += 1
            with socket.create_connection(('127.0.0.1', tls_port), timeout=5) as upstream:
                self.send_response(200)
                self.end_headers()
                peers = [self.connection, upstream]
                while True:
                    readable, _, _ = select.select(peers, [], [], 5)
                    if not readable: return
                    for source in readable:
                        data = source.recv(65536)
                        if not data: return
                        (upstream if source is self.connection else self.connection).sendall(data)
    proxy_port = serve(stack, Server(('127.0.0.1', 0), Proxy))
    local_ip = socket.gethostbyname(socket.gethostname())
    variants = [(True, host, model) for host in ('localhost', local_ip, 'proxy-test.invalid') for model in ('request', 'session-open', 'session-option')]
    for secure, hostname, model in variants:
        for bypass in (None, '<-loopback>'):
            before = counts.copy()
            with ExitStack() as handles:
                session = api.WinHttpOpen('erpl-adt native probe', 3 if model == 'session-open' else 1, f'127.0.0.1:{proxy_port}' if model == 'session-open' else None, bypass if model == 'session-open' else None, 0)
                handles.callback(api.WinHttpCloseHandle, session)
                if model == 'session-option':
                    session_info = ProxyInfo(3, f'127.0.0.1:{proxy_port}', bypass)
                    assert api.WinHttpSetOption(session, 38, ctypes.byref(session_info), ctypes.sizeof(session_info))
                connection = api.WinHttpConnect(session, hostname, tls_port if secure else plain_port, 0)
                handles.callback(api.WinHttpCloseHandle, connection)
                request = api.WinHttpOpenRequest(connection, 'GET', '/', None, None, None, 0x800000 if secure else 0)
                handles.callback(api.WinHttpCloseHandle, request)
                options = []
                for option, value in ((63, 7), (77, 2), (31, 0x3300)):
                    number = wintypes.DWORD(value)
                    if option != 31 or secure:
                        options.append([option, bool(api.WinHttpSetOption(request, option, ctypes.byref(number), ctypes.sizeof(number))), ctypes.get_last_error()])
                api.WinHttpSetTimeouts(request, 5000, 5000, 5000, 5000)
                info = ProxyInfo(3, f'127.0.0.1:{proxy_port}', bypass)
                configured = bool(api.WinHttpSetOption(request, 38, ctypes.byref(info), ctypes.sizeof(info)))
                sent = bool(api.WinHttpSendRequest(request, None, 0, None, 0, 0, 0))
                send_error = ctypes.get_last_error()
                received = bool(api.WinHttpReceiveResponse(request, None)) if sent else False
                error = ctypes.get_last_error()
                print(json.dumps({'https': secure, 'hostname': hostname, 'model': model, 'bypass': bypass, 'options': options, 'configured': configured, 'sent': sent, 'send_error': send_error, 'received': received, 'error': error, 'proxy_delta': counts['proxy']-before['proxy'], 'origin_delta': counts['origin']-before['origin']}), flush=True)
