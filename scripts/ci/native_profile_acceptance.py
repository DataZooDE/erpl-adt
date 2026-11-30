"""Real CLI/MCP credential resolution against an isolated native store and HTTP peer."""
import base64
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
import os
import re
from pathlib import Path
import subprocess
import threading


def _assert_native_entry_missing(peer, environment, identifier):
    result = subprocess.run([peer, 'read', identifier], env=environment,
                            capture_output=True, text=True, encoding='utf-8',
                            errors='replace', timeout=30)
    assert result.returncode == 1 and result.stdout.strip() == 'missing', \
        'CLI removal did not remove the native credential'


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


def verify_native_profile(peer, environment, directory, verify_entry_location=None, migrate=False):
    binary = Path(peer).parent.parent / 'erpl-adt'
    identifier = None
    diagnostic = ''
    password = 'PLANTED_NATIVE_PROFILE_114_ä_漢'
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
    env.pop('NATIVE_TEST_PASSWORD', None)
    for key in list(env):
        if key.lower() in ('http_proxy', 'https_proxy', 'all_proxy'):
            del env[key]
    env['NO_PROXY'] = '127.0.0.1,localhost'
    identity = dict(host='127.0.0.1', port=server.server_port, https=False,
                    user='TEST', client='040', auth='basic', ca_certificate=None)
    connection = {key: value for key, value in identity.items() if value is not None}
    source = directory / 'native-profile.yaml'
    source_content = json.dumps(dict(connection=connection))
    expected = 'Basic ' + base64.b64encode(f'TEST:{password}'.encode()).decode()

    def invoke(*args, input_text=None, legacy_reference=False):
        selector = [] if legacy_reference else ['--profile', 'NATIVE']
        result = subprocess.run([str(binary), *selector, *args], env=env,
                                cwd=directory, input=input_text, capture_output=True,
                                text=True, encoding='utf-8', errors='replace', timeout=30)
        assert 'PLANTED_NATIVE_PROFILE_114' not in result.stdout + result.stderr, 'CLI disclosed native secret'
        return result

    try:
        source.write_text(source_content)
        legacy_path = directory / '.adt.creds'
        if migrate:
            legacy = dict(connection)
            legacy['use_https'] = legacy.pop('https')
            legacy['password'] = password
            legacy_path.write_text(json.dumps(legacy), encoding='utf-8')
            command = [str(binary), 'profile', 'migrate', '--apply', str(legacy_path), '--name', 'NATIVE', '--json']
            enrollment_environment = env
        else:
            command = [str(binary), 'profile', 'enroll', str(source), '--name', 'NATIVE',
                       '--password-env', 'NATIVE_TEST_PASSWORD', '--json']
            enrollment_environment = dict(env, NATIVE_TEST_PASSWORD=password)
        result = subprocess.run(command, cwd=directory, env=enrollment_environment,
                                capture_output=True, text=True, encoding='utf-8', errors='replace', timeout=30)
        diagnostic = result.stdout + result.stderr
        assert 'PLANTED_NATIVE_PROFILE_114' not in diagnostic, 'Enrollment disclosed native secret'
        assert result.returncode == 0, 'Cannot enroll isolated native test credential through CLI'
        document = json.loads(profile_path.read_text(encoding='utf-8'))
        identifier = document['profiles']['NATIVE']['id']
        if verify_entry_location is not None:
            verify_entry_location(identifier)
        assert 'selected' not in document
        assert source.read_text() == source_content
        # Every later child uses env, which has no enrollment password variable.
        effective = invoke('profile', 'effective', '--json')
        assert effective.returncode == 0
        assert json.loads(effective.stdout)['sources']['password'] == 'profile:NATIVE:native'
        reference = {'schema_version': 1, 'profile_reference': {'name': 'NATIVE', 'id': identifier}}
        if migrate:
            assert json.loads(legacy_path.read_text(encoding='utf-8')) == reference
        else:
            legacy_path.write_text(json.dumps(reference), encoding='utf-8')
        referenced = invoke('profile', 'effective', '--json', legacy_reference=True)
        assert referenced.returncode == 0
        assert json.loads(referenced.stdout)['profile']['source'] == 'legacy_reference'
        assert json.loads(referenced.stdout)['sources']['password'] == 'profile:NATIVE:native'
        result = invoke('doctor', '--json', legacy_reference=True)
        assert result.returncode == 0 and json.loads(result.stdout)['ok'], result.stdout
        assert received and all(value == expected for value in received)
        received.clear()
        messages = [
            dict(jsonrpc='2.0', id=1, method='initialize', params=dict(
                protocolVersion='2025-06-18', capabilities={}, clientInfo=dict(name='native-test', version='1'))),
            dict(jsonrpc='2.0', method='notifications/initialized'),
            dict(jsonrpc='2.0', id=2, method='tools/call', params=dict(name='adt_discover', arguments={})),
        ]
        result = invoke('mcp', input_text=''.join(json.dumps(item) + '\n' for item in messages),
                        legacy_reference=True)
        assert result.returncode == 0
        response = next((json.loads(line) for line in result.stdout.splitlines()
                         if json.loads(line).get('id') == 2), None)
        assert response is not None, 'MCP discovery response missing'
        assert 'result' in response and not response['result'].get('isError', False), response
        assert '/sap/bc/adt/oo/classes' in json.dumps(response) or 'Classes' in json.dumps(response)
        assert received and all(value == expected for value in received)
        received.clear()
        # A second listening destination catches credentials sent before an
        # identity check. Its handler records into the same request list.
        alternate = ThreadingHTTPServer(('127.0.0.1', 0), Handler)
        alternate_thread = threading.Thread(target=alternate.serve_forever, daemon=True)
        alternate_thread.start()
        try:
            for flag, value in (('--user', 'OTHER'), ('--client', '041'),
                                ('--host', 'localhost'), ('--port', str(alternate.server_port))):
                result = invoke(flag, value, 'discover', 'services', '--json')
                assert result.returncode != 0 and 'cannot be reused' in result.stdout + result.stderr
                assert not received, 'Changed identity contacted a server with native credentials'
        finally:
            alternate.shutdown()
            alternate.server_close()
            alternate_thread.join(timeout=5)
        assert 'selected' not in json.loads(profile_path.read_text(encoding='utf-8'))
        for stored in [profile_path, *directory.glob('.profiles-*.tmp')]:
            assert 'PLANTED_NATIVE_PROFILE_114' not in stored.read_text(encoding='utf-8')
        print('Native CLI ' + ('migration' if migrate else 'enrollment') +
              ', CLI/MCP authentication and identity binding passed.', flush=True)
    except subprocess.TimeoutExpired as error:
        for part in (error.stdout, error.stderr):
            if part:
                diagnostic += part.decode('utf-8', errors='replace') if isinstance(part, bytes) else part
        raise
    finally:
        try:
            # The creating executable owns the macOS item ACL. Remove through
            # that same CLI, rather than weakening trust for a different helper.
            cleanup_failed = False
            try:
                if profile_path.exists():
                    deselected = subprocess.run([str(binary), 'profile', 'deselect', '--json'],
                        cwd=directory, env=env, capture_output=True, text=True, encoding='utf-8', errors='replace', timeout=30)
                    removed = subprocess.run([str(binary), 'profile', 'remove', 'NATIVE', '--json'],
                        cwd=directory, env=env, capture_output=True, text=True, encoding='utf-8', errors='replace', timeout=30)
                    diagnostic += deselected.stdout + deselected.stderr + removed.stdout + removed.stderr
                    cleanup_failed = deselected.returncode != 0 or removed.returncode != 0
                    if not cleanup_failed and identifier is not None:
                        _assert_native_entry_missing(peer, env, identifier)
            finally:
                _cleanup_native_entries(peer, env, profile_path, identifier, diagnostic)
            assert not cleanup_failed, 'Native CLI credential cleanup failed'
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


def _assert_live_sap_results(discovery, metadata):
    services = [service for workspace in discovery.get('workspaces', [])
                for service in workspace.get('services', [])]
    assert any(service.get('href', '').rstrip('/').endswith('/sap/bc/adt/oo/classes')
               for service in services), 'SAP discovery did not contain the class collection'
    assert metadata.get('name') == 'CL_ABAP_RANDOM', 'SAP did not return the requested object name'
    assert metadata.get('type') == 'CLAS/OC', 'SAP did not return ABAP class metadata'


def verify_native_sap_profile(peer, environment, directory, config, password_variable, *, migrate=False):
    """Opt-in read-only SAP acceptance; the password stays in the inherited environment."""
    binary = Path(peer).parent.parent / 'erpl-adt'
    env = {key: value for key, value in environment.items()
           if not key.startswith(('SAP_', 'ERPL_ADT_', 'SAPRFC_TRACE_'))}
    password = environment.get(password_variable)
    assert password, 'Set the explicit SAP password environment variable'
    password_forms = {password, json.dumps(password, ensure_ascii=False)[1:-1], json.dumps(password)[1:-1]}
    env[password_variable] = password
    path = directory / 'live-native-profiles.json'
    env.update(ERPL_ADT_PROFILE_STORE=str(path), DATAZOO_DISABLE_TELEMETRY='1')
    original = Path(config).read_bytes()

    diagnostic = ''
    def invoke(*args):
        nonlocal diagnostic
        try:
            result = subprocess.run([str(binary), *args], env=env, cwd=directory,
                                    capture_output=True, text=True, encoding='utf-8', errors='replace', timeout=60)
        except subprocess.TimeoutExpired as error:
            for part in (error.stdout, error.stderr):
                if part:
                    diagnostic += part.decode('utf-8', errors='replace') if isinstance(part, bytes) else part
            raise
        if args[:2] in (('profile', 'enroll'), ('profile', 'migrate')):
            diagnostic += result.stdout + result.stderr
        assert all(value not in result.stdout + result.stderr for value in password_forms), 'SAP password disclosed'
        assert result.returncode == 0, 'Live native profile command failed: ' + ' '.join(args[:3])
        return result

    identifier = None
    legacy = directory / '.adt.creds'
    owns_legacy = False
    try:
        if migrate:
            effective = json.loads(invoke('--config', str(config), 'profile', 'effective', '--json').stdout)
            connection = effective['connection']
            assert connection['auth'] == 'basic', 'Live migration requires Basic authentication'
            source = {key: connection[key] for key in ('host', 'port', 'user', 'client')}
            source.update(use_https=connection['https'], password=password, auth='basic')
            for key in ('ca_certificate', 'language', 'insecure'):
                if connection.get(key) is not None:
                    source[key] = connection[key]
            descriptor = os.open(legacy, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
            owns_legacy = True
            with os.fdopen(descriptor, 'w') as stream:
                json.dump(source, stream)
            invoke('profile', 'migrate', str(legacy), '--name', 'LIVE', '--apply', '--json')
        else:
            invoke('profile', 'enroll', str(config), '--name', 'LIVE', '--password-env', password_variable, '--json')
        document = json.loads(path.read_text())
        identifier = document['profiles']['LIVE']['id']
        env.pop(password_variable)
        selector = [] if migrate else ['--profile', 'LIVE']
        if migrate:
            reference = json.loads(legacy.read_text())
            assert reference == {'schema_version': 1, 'profile_reference': {'name': 'LIVE', 'id': identifier}}
        effective = json.loads(invoke(*selector, 'profile', 'effective', '--json').stdout)
        if migrate:
            assert effective['profile']['source'] == 'legacy_reference'
            for key in ('host', 'port', 'https', 'auth', 'user', 'client', 'language', 'ca_certificate', 'insecure'):
                assert effective['connection'].get(key) == connection.get(key), 'Migrated identity changed'
        assert effective['sources']['password'] == 'profile:LIVE:native', 'Live test bypassed native storage'

        assert all(value not in path.read_text() for value in password_forms), 'SAP password disclosed in profile storage'
        assert 'selected' not in document
        report = json.loads(invoke(*selector, 'doctor', '--json').stdout)
        assert report['ok']
        discovery = json.loads(invoke(*selector, 'discover', 'services', '--json').stdout)
        result = invoke(*selector, 'object', 'read', '/sap/bc/adt/oo/classes/cl_abap_random', '--json')
        _assert_live_sap_results(discovery, json.loads(result.stdout))
        invoke('profile', 'remove', 'LIVE', '--json')
        _assert_native_entry_missing(peer, env, identifier)
        assert Path(config).read_bytes() == original
        for artifact in directory.rglob('*'):
            if artifact.is_file() and not artifact.is_symlink():
                contents = artifact.read_bytes()
                assert all(value.encode('utf-8') not in contents for value in password_forms), \
                    'SAP password disclosed in live acceptance files'
        action = 'migration' if migrate else 'enrollment'
        print(f'Live SAP native {action}, doctor, discovery, object read and removal passed.', flush=True)
    finally:
        try:
            _cleanup_native_entries(peer, env, path, identifier, diagnostic)
        finally:
            if owns_legacy:
                legacy.unlink(missing_ok=True)
