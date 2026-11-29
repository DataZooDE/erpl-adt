"""Real CLI capability classification; controlled peer, not SAP permissions."""
import json
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlsplit

import pytest
from test_56_doctor import run_doctor, SECRET

SEARCH = '/sap/bc/adt/repository/informationsystem/search'
BW = '/sap/bw/modeling/discovery'
ABAPGIT = '/sap/bc/adt/abapgit/repos'
DISCOVERY = '''<app:service xmlns:app="http://www.w3.org/2007/app"
 xmlns:atom="http://www.w3.org/2005/Atom"><app:workspace>
 <app:collection href="/sap/bc/adt/repository/informationsystem/search">
 <atom:title>Search</atom:title></app:collection>
 <app:collection href="/sap/bw/modeling/discovery">
 <atom:title>BW</atom:title></app:collection>
 </app:workspace></app:service>'''
SEARCH_EMPTY = '<adtcore:objectReferences xmlns:adtcore="http://www.sap.com/adt/core"/>'


@pytest.mark.parametrize('status,body,expected', [
    (200, SEARCH_EMPTY, 'usable'), (200, '', 'unknown'),
    (200, '<html>' + SECRET + '</html>', 'unknown'),
    (200, '<unrelated/>', 'unknown'), (403, SECRET, 'forbidden'),
    (404, SECRET, 'unavailable'), (405, SECRET, 'unsupported'),
    (503, SECRET, 'unavailable'),
])
def test_capability_probe_distinguishes_advertisement_from_read_evidence(
        tmp_path, status, body, expected):
    requests = []
    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):
            requests.append(('GET', self.path, dict(self.headers)))
            path = urlsplit(self.path).path
            if path == '/sap/bc/adt/discovery':
                code, payload = 200, DISCOVERY
            elif path == SEARCH:
                code, payload = status, body
            elif path == BW:
                code, payload = 200, DISCOVERY
            else:
                code, payload = 404, SECRET
            data = payload.encode()
            self.send_response(code)
            self.send_header('Content-Type', 'application/xml')
            self.send_header('Content-Length', str(len(data)))
            self.end_headers()
            self.wfile.write(data)
        def do_POST(self):
            requests.append(('POST', self.path, dict(self.headers)))
            self.send_error(405)
        do_PUT = do_POST
        do_DELETE = do_POST
        def log_message(self, *_):
            pass
    server = ThreadingHTTPServer(('127.0.0.1', 0), Handler)
    thread = threading.Thread(target=server.serve_forever, daemon=True)
    thread.start()
    try:
        result = run_doctor(tmp_path, ['--capabilities', '--host', '127.0.0.1',
            '--port', str(server.server_port), '--user', 'TEST', '--password', SECRET,
            '--client', '001'])
    finally:
        server.shutdown()
        server.server_close()
        thread.join()
    report = json.loads(result.stdout)
    assert 'capabilities' in report, 'Doctor does not report capability evidence'
    capabilities = {entry['id']: entry for entry in report['capabilities']}
    assert capabilities['adt_search']['advertised'] is True
    assert capabilities['adt_search']['status'] == expected
    assert capabilities['abapgit']['advertised'] is False
    assert capabilities['abapgit']['status'] == 'unavailable'
    assert any(check['stage'] == 'write_authorization' and check['status'] == 'unknown'
               for check in report['checks'])
    assert SECRET not in result.stdout + result.stderr
    # One bounded probe per surface; no token fetch or mutation.
    assert len(requests) == 4
    assert {urlsplit(path).path for _, path, _ in requests} == {
        '/sap/bc/adt/discovery', SEARCH, BW, ABAPGIT}
    for method, _, headers in requests:
        assert method == 'GET'
        lower = {key.lower(): value for key, value in headers.items()}
        assert 'x-csrf-token' not in lower
        assert lower.get('x-sap-adt-sessiontype') != 'stateful'
    bw_headers = next(headers for _, path, headers in requests if urlsplit(path).path == BW)
    assert any(key.lower() == 'accept' and value != '*/*'
               for key, value in bw_headers.items())
    assert not (tmp_path / '.adt.creds').exists()
