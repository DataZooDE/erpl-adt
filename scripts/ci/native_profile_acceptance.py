"""Real CLI/MCP credential resolution against an isolated native store and HTTP peer."""
import base64
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
import re
from pathlib import Path
import subprocess
import threading
import uuid


def _cleanup_native_entries(peer, environment, profile_path, identifier, diagnostic):
    identifiers = {identifier} if isinstance(identifier, str) else set()
    failures = []
    paths = [profile_path, *profile_path.parent.glob('.profiles-*.tmp')]
    for path in paths:
        try:
            if path.exists():
                contents = path.read_text(encoding='utf-8', errors='replace')
                identifiers.update(re.findall(r'"id"\s*:\s*"([0-9a-f]{32})"', contents))
        except OSError:
            failures.append('cannot inspect fixture profile file')
    identifiers.update(re.findall(
        r'[Nn]ative credential (?:cleanup failed|retained); entry ID: ([0-9a-f]{32})(?![0-9a-f])',
        diagnostic))
    for owned_id in sorted(identifiers):
        if not re.fullmatch(r'[0-9a-f]{32}', owned_id):
            failures.append('invalid fixture credential ID')
            continue
        try:
            result = subprocess.run([peer, 'remove', owned_id], env=environment,
                                    capture_output=True, text=True, timeout=30)
            if result.stdout.strip() not in ('ok', 'missing'):
                failures.append(owned_id)
        except (OSError, subprocess.SubprocessError):
            failures.append(owned_id)
    assert not failures, 'Native fixture cleanup failed: ' + ', '.join(failures)


def verify_native_profile(peer, environment, directory):
    binary = Path(peer).parent.parent / 'erpl-adt'
    identifier = uuid.uuid4().hex
    password = 'PLANTED_NATIVE_PROFILE_114'
    received = []
    discovery = ('<app:service xmlns:app="http://www.w3.org/2007/app" '
                 'xmlns:atom="http://www.w3.org/2005/Atom"><app:workspace>'
                 '<atom:title>Sources</atom:title><app:collection href="/sap/bc/adt/oo/classes">'
                 '<atom:title>Classes</atom:title></app:collection></app:workspace></app:service>').encode()

    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):
            received.append(self.headers.get('Authorization'))
            self.send_response(200)
            self.send_header('Content-Type', 'application/atomsvc+xml')
            self.send_header('Content-Length', str(len(discovery)))
            self.end_headers()
            self.wfile.write(discovery)

        def log_message(self, *_):
            pass

    server = ThreadingHTTPServer(('127.0.0.1', 0), Handler)
    thread = threading.Thread(target=server.serve_forever, daemon=True)
    thread.start()
    env = {key: value for key, value in environment.items()
           if not key.startswith(('SAP_', 'ERPL_ADT_', 'SAPRFC_TRACE_'))}
    profile_path = directory / 'native-profiles.json'
    env.update(ERPL_ADT_PROFILE_STORE=str(profile_path), DATAZOO_DISABLE_TELEMETRY='1')
    identity = dict(host='127.0.0.1', port=server.server_port, https=False,
                    user='TEST', client='040', auth='basic', ca_certificate=None)
    connection = {key: value for key, value in identity.items() if value is not None}
    profile_path.write_text(json.dumps(dict(schema_version=1, profiles={
        'NATIVE': dict(id=identifier, connection=connection, credential='native')})))
    payload = json.dumps(dict(schema_version=1, id=identifier, identity=identity, password=password))
    expected = 'Basic ' + base64.b64encode(f'TEST:{password}'.encode()).decode()

    def invoke(*args, input_text=None):
        result = subprocess.run([str(binary), '--profile', 'NATIVE', *args], env=env,
                                cwd=directory, input=input_text, capture_output=True,
                                text=True, timeout=30)
        assert password not in result.stdout + result.stderr, 'CLI disclosed native secret'
        return result

    created = True
    try:
        result = subprocess.run([peer, 'create', identifier], input=payload, env=env,
                                capture_output=True, text=True, timeout=30)
        assert result.returncode == 0, 'Cannot enroll isolated native test credential'
        created = True
        result = invoke('doctor', '--json')
        assert result.returncode == 0 and json.loads(result.stdout)['ok'], result.stdout
        assert received and all(value == expected for value in received)
        received.clear()
        messages = [
            dict(jsonrpc='2.0', id=1, method='initialize', params=dict(
                protocolVersion='2025-06-18', capabilities={}, clientInfo=dict(name='native-test', version='1'))),
            dict(jsonrpc='2.0', method='notifications/initialized'),
            dict(jsonrpc='2.0', id=2, method='tools/call', params=dict(name='adt_discover', arguments={})),
        ]
        result = invoke('mcp', input_text=''.join(json.dumps(item) + '\n' for item in messages))
        assert result.returncode == 0
        response = next(json.loads(line) for line in result.stdout.splitlines() if json.loads(line).get('id') == 2)
        assert 'result' in response and not response['result'].get('isError', False), response
        assert received and all(value == expected for value in received)
        received.clear()
        result = invoke('--user', 'OTHER', 'discover', 'services', '--json')
        assert result.returncode != 0 and 'cannot be reused' in result.stdout + result.stderr
        assert not received, 'Changed identity contacted the server with native credentials'
        assert password not in profile_path.read_text()
        print('Native credential CLI/MCP resolution and identity binding passed.', flush=True)
    finally:
        try:
            if created:
                result = subprocess.run([peer, 'remove', identifier], env=env,
                                        capture_output=True, text=True, timeout=30)
                assert result.stdout.strip() in ('ok', 'missing'), 'Native test credential cleanup failed'
        finally:
            server.shutdown()
            server.server_close()
            thread.join(timeout=5)


def verify_native_enrollment(peer, environment, directory, corrupt_credential=None):
    binary = Path(peer).parent.parent / 'erpl-adt'
    source = directory / 'enroll.yaml'
    source.write_text(json.dumps(dict(connection=dict(host='sap.example.test', port=443,
        https=True, user='TEST', client='040'))))
    profile_path = directory / 'enrolled-profiles.json'
    env = {key: value for key, value in environment.items()
           if not key.startswith(('SAP_', 'ERPL_ADT_', 'SAPRFC_TRACE_'))}
    password = 'PLANTED_NATIVE_ENROLLMENT_114'
    env.update(ERPL_ADT_PROFILE_STORE=str(profile_path), DATAZOO_DISABLE_TELEMETRY='1',
               ENROLL_TEST_PASSWORD=password)
    result = None
    identifier = None
    diagnostic = ''
    try:
        result = subprocess.run([str(binary), 'profile', 'enroll', str(source), '--name', 'ENROLLED',
                                 '--password-env', 'ENROLL_TEST_PASSWORD', '--json'],
                                cwd=directory, env=env, capture_output=True, text=True, timeout=30)
        assert password not in result.stdout + result.stderr
        assert result.returncode == 0, result.stdout + result.stderr
        document = json.loads(profile_path.read_text())
        identifier = document['profiles']['ENROLLED']['id']
        assert 'selected' not in document
        assert password not in profile_path.read_text()
        identity = dict(host='sap.example.test', port=443, https=True, user='TEST',
                        client='040', auth='basic', ca_certificate=None)
        payload = json.dumps(dict(schema_version=1, id=identifier, identity=identity,
                                  password=password), sort_keys=True, separators=(',', ':'))
        verified = subprocess.run([peer, 'verify', identifier], input=payload, env=env,
                                  capture_output=True, text=True, timeout=30)
        assert verified.returncode == 0, 'Stored native credential differs from enrolled identity/password'
        result = subprocess.run([str(binary), '--profile', 'ENROLLED', 'profile', 'effective', '--json'],
                                cwd=directory, env=env, capture_output=True, text=True, timeout=30)
        assert result.returncode == 0 and 'profile:ENROLLED:native' in result.stdout
        assert password not in result.stdout + result.stderr
        if corrupt_credential is not None:
            corrupt_credential(identifier)
        selected = subprocess.run([str(binary), 'profile', 'select', 'ENROLLED', '--json'],
                                  cwd=directory, env=env, capture_output=True, text=True, timeout=30)
        assert selected.returncode == 0
        refused = subprocess.run([str(binary), 'profile', 'remove', 'ENROLLED', '--json'],
                                 cwd=directory, env=env, capture_output=True, text=True, timeout=30)
        assert refused.returncode != 0, 'Selected-profile removal bypassed explicit deselection'
        deselected = subprocess.run([str(binary), 'profile', 'deselect', '--json'],
                                    cwd=directory, env=env, capture_output=True, text=True, timeout=30)
        assert deselected.returncode == 0, deselected.stdout + deselected.stderr
        if corrupt_credential is None:
            preserved = subprocess.run([peer, 'verify', identifier], input=payload, env=env,
                                       capture_output=True, text=True, timeout=30)
            assert preserved.returncode == 0, 'Deselect changed the native credential'
        result = subprocess.run([str(binary), 'profile', 'remove', 'ENROLLED', '--json'],
                                cwd=directory, env=env, capture_output=True, text=True, timeout=30)
        assert result.returncode == 0, result.stdout + result.stderr
        result = subprocess.run([peer, 'read', identifier], env=env, capture_output=True, text=True, timeout=30)
        assert result.returncode == 1 and result.stdout.strip() == 'missing'
        print('Native profile CLI enrollment and removal passed.', flush=True)
    except subprocess.TimeoutExpired as error:
        for part in (error.stdout, error.stderr):
            if part:
                diagnostic += part.decode('utf-8', errors='replace') if isinstance(part, bytes) else part
        raise
    finally:
        if result is not None:
            diagnostic += result.stdout + result.stderr
        _cleanup_native_entries(peer, env, profile_path, identifier, diagnostic)


def verify_native_sap_profile(peer, environment, directory, config, password_variable):
    """Opt-in read-only SAP acceptance; the password stays in the inherited environment."""
    binary = Path(peer).parent.parent / 'erpl-adt'
    env = {key: value for key, value in environment.items()
           if not key.startswith(('SAP_', 'ERPL_ADT_', 'SAPRFC_TRACE_'))}
    password = environment.get(password_variable)
    assert password, 'Set the explicit SAP password environment variable'
    env[password_variable] = password
    path = directory / 'live-native-profiles.json'
    env.update(ERPL_ADT_PROFILE_STORE=str(path), DATAZOO_DISABLE_TELEMETRY='1')
    original = Path(config).read_bytes()

    diagnostic = ''
    def invoke(*args):
        nonlocal diagnostic
        try:
            result = subprocess.run([str(binary), *args], env=env, cwd=directory,
                                    capture_output=True, text=True, timeout=60)
        except subprocess.TimeoutExpired as error:
            for part in (error.stdout, error.stderr):
                if part:
                    diagnostic += part.decode('utf-8', errors='replace') if isinstance(part, bytes) else part
            raise
        if args[:2] == ('profile', 'enroll'):
            diagnostic += result.stdout + result.stderr
        assert password not in result.stdout + result.stderr, 'SAP password disclosed'
        assert result.returncode == 0, 'Live native profile command failed: ' + ' '.join(args[:3])
        return result

    identifier = None
    try:
        invoke('profile', 'enroll', str(config), '--name', 'LIVE', '--password-env', password_variable, '--json')
        document = json.loads(path.read_text())
        identifier = document['profiles']['LIVE']['id']
        env.pop(password_variable)
        effective = json.loads(invoke('--profile', 'LIVE', 'profile', 'effective', '--json').stdout)
        assert effective['sources']['password'] == 'profile:LIVE:native', 'Live test bypassed native storage'

        assert password not in path.read_text() and 'selected' not in document
        report = json.loads(invoke('--profile', 'LIVE', 'doctor', '--json').stdout)
        assert report['ok']
        invoke('--profile', 'LIVE', 'discover', 'services', '--json')
        result = invoke('--profile', 'LIVE', 'object', 'read', '/sap/bc/adt/oo/classes/cl_abap_random', '--json')
        assert 'CL_ABAP_RANDOM' in result.stdout.upper()
        invoke('profile', 'remove', 'LIVE', '--json')
        assert Path(config).read_bytes() == original
        print('Live SAP native enrollment, doctor, discovery, object read and removal passed.', flush=True)
    finally:
        _cleanup_native_entries(peer, env, path, identifier, diagnostic)
