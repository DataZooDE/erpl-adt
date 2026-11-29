"""Real CLI capability classification; controlled peer, not SAP permissions."""
import json
import threading
import time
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
REPOS_EMPTY = '<r:repositories xmlns:r="http://www.sap.com/adt/abapgit/repositories"/>'
SESSION_FAILURE = '<html><title>Session not found</title><body><p>400 Session not found</p></body></html>'


@pytest.mark.parametrize('target,capability', [(SEARCH, 'adt_search'), (BW, 'bw_discovery'), (ABAPGIT, 'abapgit')])
@pytest.mark.parametrize('status,body,expected', [
    (200, SEARCH_EMPTY, 'usable'), (200, '', 'unknown'),
    (200, '<html>' + SECRET + '</html>', 'unknown'),
    (200, '<unrelated/>', 'unknown'), (403, SECRET, 'forbidden'),
    (404, SECRET, 'unavailable'), (405, SECRET, 'unsupported'),
    (503, SECRET, 'unavailable'),
    (401, SECRET, 'unknown'), (302, SECRET, 'unknown'),
    (200, '<service xmlns="urn:wrong"/>', 'unknown'),
    (0, '', 'unknown'),
    (429, SECRET, 'unavailable'),
    (400, SESSION_FAILURE, 'unknown'),
    (400, SECRET, 'unknown'),
])
def test_capability_probe_distinguishes_advertisement_from_read_evidence(
        tmp_path, target, capability, status, body, expected):
    if body == SEARCH_EMPTY:
        body = {SEARCH: SEARCH_EMPTY, BW: DISCOVERY, ABAPGIT: REPOS_EMPTY}[target]
    requests = []
    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):
            requests.append(('GET', self.path, dict(self.headers)))
            path = urlsplit(self.path).path
            if path == '/sap/bc/adt/discovery':
                code, payload = 200, DISCOVERY
            elif path == target:
                code, payload = status, body
                if not status:
                    time.sleep(2)
                    code = 200
            elif path == SEARCH:
                code, payload = 200, SEARCH_EMPTY
            elif path == BW:
                code, payload = 200, DISCOVERY
            else:
                code, payload = 404, SECRET
            data = payload.encode()
            self.send_response(code)
            self.send_header('Content-Type', 'application/xml')
            self.send_header('Content-Length', str(len(data)))
            if path == '/sap/bc/adt/discovery':
                self.send_header('Set-Cookie', 'capability_session=existing; Path=/; HttpOnly')
            self.end_headers()
            try:
                self.wfile.write(data)
            except (BrokenPipeError, ConnectionResetError):
                pass  # The timeout case deliberately closes the client first.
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
            '--client', '001', '--timeout', '1'])
    finally:
        server.shutdown()
        server.server_close()
        thread.join()
    report = json.loads(result.stdout)
    assert 'capabilities' in report, 'Doctor does not report capability evidence'
    capabilities = {entry['id']: entry for entry in report['capabilities']}
    assert capabilities['adt_search']['advertised'] is True
    assert capabilities[capability]['status'] == expected
    assert capabilities[capability]['http_status'] == (status if status else None)
    assert capabilities['abapgit']['advertised'] is False
    probe_order = [SEARCH, BW, ABAPGIT]
    session_failed = status == 429 or body == SESSION_FAILURE
    completed_probes = probe_order[:probe_order.index(target) + 1] if session_failed else probe_order
    if target != ABAPGIT:
        assert capabilities['abapgit']['status'] == ('unknown' if session_failed else 'unavailable')
    if session_failed:
        for path, name in [(SEARCH, 'adt_search'), (BW, 'bw_discovery'), (ABAPGIT, 'abapgit')]:
            if path not in completed_probes:
                assert capabilities[name]['status'] == 'unknown'
                assert capabilities[name]['http_status'] is None
                assert 'no probe was sent' in capabilities[name]['detail']
    if target == ABAPGIT and status == 404:
        assert 'optional abapGit ADT backend' in capabilities['abapgit']['detail']
    assert report['ok'] and result.returncode == 0  # Optional capabilities are advisory.
    assert any(check['stage'] == 'write_authorization' and check['status'] == 'unknown'
               for check in report['checks'])
    assert SECRET not in result.stdout + result.stderr
    # One bounded probe per surface; no token fetch or mutation.
    assert len(requests) == 1 + len(completed_probes)
    assert {urlsplit(path).path for _, path, _ in requests} == set(completed_probes) | {'/sap/bc/adt/discovery'}
    for method, path, headers in requests:
        assert method == 'GET'
        lower = {key.lower(): value for key, value in headers.items()}
        assert 'x-csrf-token' not in lower
        assert lower.get('x-sap-adt-sessiontype') != 'stateful'
        if urlsplit(path).path != '/sap/bc/adt/discovery':
            assert 'capability_session=existing' in lower.get('cookie', '')
    if BW in completed_probes:
        bw_headers = next(headers for _, path, headers in requests if urlsplit(path).path == BW)
        assert any(key.lower() == 'accept' and value != '*/*'
                   for key, value in bw_headers.items())
    assert not (tmp_path / '.adt.creds').exists()


def test_live_capabilities_match_a4h_reads(tmp_path, sap_config):
    """Opt-in disposable A4H comparison; no activation or write commands."""
    import base64
    import http.client
    import os
    from pathlib import Path
    import subprocess

    if os.getenv('SAP_CAPABILITIES_ACCEPTANCE') != '1':
        pytest.skip('Set SAP_CAPABILITIES_ACCEPTANCE=1 for local A4H acceptance')
    assert os.getenv('SAP_BW_AUTOACTIVATE') == 'never', 'Capability acceptance must not activate services'
    assert sap_config['host'] in ('localhost', '127.0.0.1', '::1'), 'This acceptance expects the disposable local A4H'
    binary = str(Path(os.environ.get('ERPL_ADT_BINARY', Path(__file__).parents[2] / 'build/erpl-adt')).resolve())
    env = {key: value for key, value in os.environ.items()
           if not key.startswith(('SAP_', 'ERPL_ADT_', 'SAPRFC_TRACE_'))}
    env.update(CAPABILITY_TEST_PASSWORD=sap_config['password'], DATAZOO_DISABLE_TELEMETRY='1')
    connection = {key: value for key, value in sap_config.items() if key != 'password'}
    connection['password_env'] = 'CAPABILITY_TEST_PASSWORD'
    profile = tmp_path / 'connection.yaml'
    profile.write_text(json.dumps({'connection': connection}), encoding='utf-8')
    before = profile.read_bytes()

    def invoke(*args):
        result = subprocess.run([binary, '--config', str(profile), *args, '--json'],
                                cwd=tmp_path, env=env, text=True, encoding='utf-8',
                                capture_output=True, timeout=60)
        assert sap_config['password'] not in result.stdout + result.stderr
        assert result.returncode == 0, 'Live capability comparison command failed: ' + ' '.join(args[:2])
        return json.loads(result.stdout)

    report = invoke('doctor', '--capabilities')
    evidence = {item['id']: item for item in report['capabilities']}
    discovery = invoke('discover', 'services')
    advertised_paths = {urlsplit(service['href']).path
                        for workspace in discovery['workspaces'] for service in workspace['services']}
    for path, name in [(SEARCH, 'adt_search'), (BW, 'bw_discovery'), (ABAPGIT, 'abapgit')]:
        assert evidence[name]['advertised'] == (path in advertised_paths)
    search = invoke('search', 'CL_ABAP_RANDOM', '--max', '5')
    assert any(item['name'] == 'CL_ABAP_RANDOM' for item in search)
    assert evidence['adt_search']['status'] == 'usable'
    bw = invoke('bw', 'discover')
    assert isinstance(bw, list) and bw, 'The local A4H BW service must already be available'
    assert evidence['bw_discovery']['status'] == 'usable'

    # Independent HTTP oracle: the local A4H fixture lacks the optional ADT backend.
    # This does not test abapGit's separate classrun-based deployment commands.
    client = http.client.HTTPConnection(sap_config['host'], sap_config['port'], timeout=10)
    try:
        credentials = base64.b64encode((sap_config['user'] + ':' + sap_config['password']).encode()).decode()
        client.request('GET', ABAPGIT + '?sap-client=' + sap_config['client'], headers={
            'Authorization': 'Basic ' + credentials, 'Accept': 'application/abapgit.adt.repos.v2+xml'})
        response = client.getresponse()
        assert response.status == 404, 'The expected A4H optional-backend absence changed'
        response.read()
    finally:
        client.close()
    assert not evidence['abapgit']['advertised']
    assert evidence['abapgit']['status'] == 'unavailable'
    assert evidence['abapgit']['http_status'] == 404
    assert 'optional abapGit ADT backend' in evidence['abapgit']['detail']
    assert report['ok']
    assert any(item['stage'] == 'write_authorization' and item['status'] == 'unknown'
               for item in report['checks'])
    assert profile.read_bytes() == before
    assert not (tmp_path / '.adt.creds').exists()
