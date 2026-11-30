"""Temporary native WinHTTP routing probe; no trust-store/global setting changes."""
import base64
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
api.WinHttpQueryOption.argtypes = [ctypes.c_void_p, wintypes.DWORD, ctypes.c_void_p, ctypes.POINTER(wintypes.DWORD)]
api.WinHttpSetCredentials.argtypes = [ctypes.c_void_p, wintypes.DWORD, wintypes.DWORD, wintypes.LPCWSTR, wintypes.LPCWSTR, ctypes.c_void_p]
api.WinHttpQueryHeaders.argtypes = [ctypes.c_void_p, wintypes.DWORD, wintypes.LPCWSTR, ctypes.c_void_p, ctypes.POINTER(wintypes.DWORD), ctypes.c_void_p]

class ProxyInfo(ctypes.Structure):
    _fields_ = [('access', wintypes.DWORD), ('proxy', wintypes.LPWSTR), ('bypass', wintypes.LPWSTR)]

with tempfile.TemporaryDirectory() as directory, ExitStack() as stack:
    root = Path(directory)
    key = rsa.generate_private_key(public_exponent=65537, key_size=2048)
    name = x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, 'localhost')])
    cert = certificate(name, name, key.public_key(), key)
    (root/'cert.pem').write_bytes(cert.public_bytes(serialization.Encoding.PEM))
    (root/'key.pem').write_bytes(key.private_bytes(serialization.Encoding.PEM, serialization.PrivateFormat.PKCS8, serialization.NoEncryption()))
    counts = {'origin': 0, 'proxy': 0, 'origin_auth': 0, 'origin_proxy_auth': 0, 'proxy_integrated': 0}
    class Origin(http.server.BaseHTTPRequestHandler):
        def log_message(self, *_): pass
        def do_GET(self):
            counts['origin'] += 1
            if self.headers.get('Authorization'): counts['origin_auth'] += 1
            if self.headers.get('Proxy-Authorization'): counts['origin_proxy_auth'] += 1
            if state['origin_challenge']:
                self.send_response(407 if state['origin_challenge'] == 'origin407' else 401)
                self.send_header('Proxy-Authenticate' if state['origin_challenge'] == 'origin407' else 'WWW-Authenticate', 'Basic realm=origin')
                self.send_header('Content-Length', '0')
                self.end_headers()
                return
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
    state = {'status': 0, 'auth': False, 'origin_challenge': False, 'proxy_challenge': False}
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
            authorization = self.headers.get('Proxy-Authorization', '')
            if authorization.startswith(('NTLM ', 'Negotiate ')): counts['proxy_integrated'] += 1
            if state['proxy_challenge']:
                self.send_response(407)
                self.send_header('Proxy-Authenticate', 'Negotiate')
                self.send_header('Proxy-Authenticate', 'NTLM')
                self.send_header('Content-Length', '0')
                self.end_headers()
                return
            if state['status']:
                self.send_error(state['status'])
                return
            if state['auth'] and self.headers.get('Proxy-Authorization') != 'Basic ' + base64.b64encode(b'proxy-user:proxy-secret').decode():
                self.send_response(407)
                self.send_header('Proxy-Authenticate', 'Basic realm=probe')
                self.send_header('Content-Length', '0')
                self.end_headers()
                return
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
    variants = [(host, challenge, wrong) for host in (local_ip, 'proxy-test.invalid') for challenge, wrong in (('origin401', False), ('origin407', False))]
    for hostname, challenge, wrong in variants:
        secure, model, bypass = True, 'request', None
        status, authenticate, credentials, response_option = 0, True, True, True
        state.update(status=0, auth=True, origin_challenge=challenge, proxy_challenge=challenge == 'proxy')
        if True:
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
                for option, value in ((63, 3 if response_option else 7), (77, 2), (31, 0x3300)):
                    number = wintypes.DWORD(value)
                    if option != 31 or secure:
                        options.append([option, bool(api.WinHttpSetOption(request, option, ctypes.byref(number), ctypes.sizeof(number))), ctypes.get_last_error()])
                api.WinHttpSetTimeouts(request, 5000, 5000, 5000, 5000)
                info = ProxyInfo(3, f'127.0.0.1:{proxy_port}', bypass)
                configured = bool(api.WinHttpSetOption(request, 38, ctypes.byref(info), ctypes.sizeof(info)))
                if response_option:
                    enabled = wintypes.BOOL(True)
                    assert api.WinHttpSetOption(request, 103, ctypes.byref(enabled), ctypes.sizeof(enabled))
                credentials_set = bool(api.WinHttpSetCredentials(request, 1, 1, 'proxy-user', 'wrong-secret' if wrong else 'proxy-secret', None)) if credentials else None
                sent = bool(api.WinHttpSendRequest(request, None, 0, None, 0, 0, 0))
                send_error = ctypes.get_last_error()
                received = bool(api.WinHttpReceiveResponse(request, None)) if sent else False
                error = ctypes.get_last_error()
                http_status = wintypes.DWORD()
                status_size = wintypes.DWORD(ctypes.sizeof(http_status))
                status_ok = bool(api.WinHttpQueryHeaders(request, 19 | 0x20000000, None, ctypes.byref(http_status), ctypes.byref(status_size), None))
                is_connect = wintypes.BOOL()
                connect_size = wintypes.DWORD(ctypes.sizeof(is_connect))
                connect_ok = bool(api.WinHttpQueryOption(request, 104, ctypes.byref(is_connect), ctypes.byref(connect_size)))
                retry = None
                if credentials and http_status.value == 407:
                    if response_option:
                        disabled = wintypes.DWORD(3)
                        assert api.WinHttpSetOption(request, 63, ctypes.byref(disabled), ctypes.sizeof(disabled))
                    assert api.WinHttpSetCredentials(request, 1, 1, 'proxy-user', 'wrong-secret' if wrong else 'proxy-secret', None)
                    resent = bool(api.WinHttpSendRequest(request, None, 0, None, 0, 0, 0))
                    rereceived = bool(api.WinHttpReceiveResponse(request, None)) if resent else False
                    restatus = wintypes.DWORD()
                    retry_status_ok = bool(api.WinHttpQueryHeaders(request, 19 | 0x20000000, None, ctypes.byref(restatus), ctypes.byref(status_size), None))
                    retry = {'auth_enabled': response_option, 'sent': resent, 'received': rereceived, 'status': restatus.value if retry_status_ok else None, 'error': ctypes.get_last_error()}
                print(json.dumps({'challenge': challenge, 'wrong_credentials': wrong, 'origin_auth_delta': counts['origin_auth']-before['origin_auth'], 'origin_proxy_auth_delta': counts['origin_proxy_auth']-before['origin_proxy_auth'], 'proxy_integrated_delta': counts['proxy_integrated']-before['proxy_integrated'], 'is_connect': bool(is_connect.value) if connect_ok else None, 'retry': retry, 'proxy_status': status, 'auth': authenticate, 'credentials_set': credentials_set, 'response_option': response_option, 'http_status': http_status.value if status_ok else None, 'https': secure, 'hostname': hostname, 'model': model, 'bypass': bypass, 'options': options, 'configured': configured, 'sent': sent, 'send_error': send_error, 'received': received, 'error': error, 'proxy_delta': counts['proxy']-before['proxy'], 'origin_delta': counts['origin']-before['origin']}), flush=True)
