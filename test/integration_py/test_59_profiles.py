"""Profile persistence failure checks through native, isolated child processes."""
import json
import os
from pathlib import Path
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

import pytest


@pytest.fixture
def profiles_context(tmp_path):
    home = tmp_path / 'home'
    home.mkdir()
    unrelated = tmp_path / 'other directory'
    unrelated.mkdir()
    env = {key: value for key, value in os.environ.items()
           if not key.startswith(('SAP_', 'ERPL_ADT_', 'SAPRFC_TRACE_'))}
    env.update(HOME=str(home), USERPROFILE=str(home), DATAZOO_DISABLE_TELEMETRY='1',
               ERPL_ADT_PROFILE_STORE=str(home / 'profiles.json'),
               PROFILE_TEST_PASSWORD='PRIVATE114_DO_NOT_PRINT')
    binary = Path(__file__).parents[2] / 'build/erpl-adt'
    if os.name == 'nt':
        binary = binary.with_suffix('.exe')
    def invoke(*args, extra_env=None, input_text=None):
        process_env = dict(env)
        process_env.update(extra_env or {})
        return subprocess.run([str(binary), *map(str, args)], cwd=unrelated, env=process_env,
                              input=input_text, capture_output=True, text=True, encoding='utf-8', timeout=15)
    return invoke, home, unrelated


@pytest.fixture
def profile_http_peer():
    from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
    import threading
    from test_56_doctor import DISCOVERY
    received = []
    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):
            received.append((self.path, self.headers.get('Authorization'), self.headers.get('sap-client')))
            data = DISCOVERY.encode()
            self.send_response(200)
            self.send_header('Content-Type', 'application/atomsvc+xml')
            self.send_header('Content-Length', str(len(data)))
            self.end_headers()
            self.wfile.write(data)
        def log_message(self, *_):
            pass
    server = ThreadingHTTPServer(('127.0.0.1', 0), Handler)
    thread = threading.Thread(target=server.serve_forever, daemon=True)
    thread.start()
    try:
        yield server.server_port, received
    finally:
        server.shutdown()
        server.server_close()
        thread.join(timeout=5)


@pytest.mark.parametrize('selection', ['flag', 'environment', 'default'])
def test_named_destination_drives_real_cli_session(profiles_context, profile_http_peer, tmp_path, selection):
    import base64
    invoke, _, _ = profiles_context
    port, received = profile_http_peer
    source = tmp_path / 'dev.yaml'
    source.write_text(f'connection:\n  host: 127.0.0.1\n  port: {port}\n  client: "040"\n'
                      '  user: TEST\n  password_env: PROFILE_TEST_PASSWORD\n')
    assert invoke('profile', 'import', source, '--name', 'DEV').returncode == 0
    args, env = [], {}
    if selection == 'flag':
        args = ['--profile', 'DEV']
    elif selection == 'environment':
        env = {'ERPL_ADT_PROFILE': 'DEV'}
    else:
        assert invoke('profile', 'select', 'DEV').returncode == 0
    checked = invoke(*args, 'doctor', '--json', extra_env=env)
    assert checked.returncode == 0, checked.stdout + checked.stderr
    assert json.loads(checked.stdout)['ok']
    assert received
    expected = 'Basic ' + base64.b64encode(b'TEST:PRIVATE114_DO_NOT_PRINT').decode()
    assert all(path.startswith('/sap/bc/adt/discovery') and auth == expected and client == '040'
               for path, auth, client in received)
    assert 'PRIVATE114' not in checked.stdout + checked.stderr
    requests = [
        {'jsonrpc': '2.0', 'id': 1, 'method': 'initialize', 'params': {
            'protocolVersion': '2025-06-18', 'capabilities': {},
            'clientInfo': {'name': 'profile-acceptance', 'version': '1'}}},
        {'jsonrpc': '2.0', 'method': 'notifications/initialized'},
        {'jsonrpc': '2.0', 'id': 2, 'method': 'tools/call',
         'params': {'name': 'adt_discover', 'arguments': {}}},
    ]
    received.clear()
    mcp = invoke(*args, 'mcp', extra_env=env,
                 input_text=''.join(json.dumps(request) + '\n' for request in requests))
    assert mcp.returncode == 0, mcp.stdout + mcp.stderr
    responses = [json.loads(line) for line in mcp.stdout.splitlines() if line.strip()]
    discovery = next(response for response in responses if response.get('id') == 2)
    assert 'result' in discovery and not discovery['result'].get('isError', False)
    assert received and all(auth == expected and client == '040' for _, auth, client in received)
    assert 'PRIVATE114' not in mcp.stdout + mcp.stderr


@pytest.mark.parametrize('override', [['--user', 'OTHER'], ['--client', '100'], ['--host', '127.0.0.1']])
def test_profile_password_reference_is_not_sent_to_an_overridden_identity(profiles_context, profile_http_peer, tmp_path, override):
    import base64
    invoke, _, _ = profiles_context
    port, received = profile_http_peer
    source = tmp_path / 'bound.yaml'
    # The explicit replacement must reach the IPv4 peer on every OS. Using
    # localhost here depends on whether the resolver prefers ::1 (Windows).
    source_host = 'original.invalid' if override[0] == '--host' else '127.0.0.1'
    source.write_text(f'connection:\n  host: {source_host}\n  port: {port}\n  client: "040"\n'
                      '  user: TEST\n  password_env: PROFILE_TEST_PASSWORD\n')
    assert invoke('profile', 'import', source, '--name', 'DEV').returncode == 0
    checked = invoke('--profile', 'DEV', *override, 'doctor', '--json')
    assert checked.returncode == 1, checked.stdout + checked.stderr
    assert not received
    assert 'PRIVATE114' not in checked.stdout + checked.stderr
    assert 'credential' in checked.stdout.lower()
    precise = invoke('--profile', 'DEV', *override, 'discover', 'services', '--json')
    assert precise.returncode != 0
    assert 'Named profile credentials cannot be reused' in precise.stdout + precise.stderr
    assert not received
    explicit = invoke('--profile', 'DEV', *override, '--password-env', 'OVERRIDE_PASSWORD',
                      'doctor', '--json', extra_env={'OVERRIDE_PASSWORD': 'PRIVATE114_OVERRIDE'})
    assert explicit.returncode == 0, explicit.stdout + explicit.stderr
    user = override[1] if override[0] == '--user' else 'TEST'
    expected = 'Basic ' + base64.b64encode(f'{user}:PRIVATE114_OVERRIDE'.encode()).decode()
    assert received and all(auth == expected for _, auth, _ in received)
    assert 'PRIVATE114' not in explicit.stdout + explicit.stderr


@pytest.mark.parametrize('override,environment', [
    (['--port', '1'], {}), (['--https'], {}), (['--insecure'], {}),
    ([], {'ERPL_ADT_HOST': 'localhost'}),
    (['--ca-certificate', 'replacement-ca.pem'], {}),
    ([], {'ERPL_ADT_CA_CERTIFICATE': 'replacement-ca.pem'}),
])
def test_profile_credential_guard_checks_transport_and_environment_overrides(profiles_context, profile_http_peer, tmp_path, override, environment):
    invoke, _, _ = profiles_context
    port, received = profile_http_peer
    source = tmp_path / 'bound.yaml'
    source.write_text(f'connection:\n  host: 127.0.0.1\n  port: {port}\n  client: "040"\n'
                      '  user: TEST\n  password_env: PROFILE_TEST_PASSWORD\n')
    if '--ca-certificate' in override or 'ERPL_ADT_CA_CERTIFICATE' in environment:
        source.write_text(source.read_text() + '  https: true\n')
    assert invoke('profile', 'import', source, '--name', 'DEV').returncode == 0
    precise = invoke('--profile', 'DEV', *override, 'discover', 'services', '--json', extra_env=environment)
    assert precise.returncode != 0
    assert 'Named profile credentials cannot be reused' in precise.stdout + precise.stderr
    assert not received


def test_deliberately_selected_default_replaces_legacy_project_credentials(profiles_context, profile_http_peer, tmp_path):
    invoke, _, working = profiles_context
    port, received = profile_http_peer
    source = tmp_path / 'default.yaml'
    source.write_text(f'connection:\n  host: 127.0.0.1\n  port: {port}\n  client: "040"\n'
                      '  user: TEST\n  password_env: PROFILE_TEST_PASSWORD\n')
    assert invoke('profile', 'import', source, '--name', 'DEV').returncode == 0
    assert invoke('profile', 'select', 'DEV').returncode == 0
    legacy = working / '.adt.creds'
    legacy.write_text(json.dumps({'host': 'legacy.invalid', 'client': '100',
                                 'user': 'LEGACY', 'password': 'PRIVATE114_LEGACY'}))
    before = legacy.read_bytes()
    checked = invoke('doctor', '--json')
    assert checked.returncode == 0, checked.stdout + checked.stderr
    assert received and all(client == '040' for _, _, client in received)
    assert legacy.read_bytes() == before
    assert 'PRIVATE114' not in checked.stdout + checked.stderr


def test_explicit_yaml_bypasses_named_selection_but_conflicting_flags_fail(profiles_context, profile_http_peer, tmp_path):
    invoke, home, _ = profiles_context
    port, received = profile_http_peer
    source = tmp_path / 'explicit.yaml'
    source.write_text(f'connection:\n  host: 127.0.0.1\n  port: {port}\n  client: "040"\n'
                      '  user: TEST\n  password_env: PROFILE_TEST_PASSWORD\n')
    # Even a corrupt ambient store and invalid ambient selection must not
    # interfere with a deliberate --config connection.
    (home / 'profiles.json').write_text('INVALID')
    checked = invoke('--config', source, 'doctor', '--json',
                     extra_env={'ERPL_ADT_PROFILE': '../invalid'})
    assert checked.returncode == 0, checked.stdout + checked.stderr
    assert received
    received.clear()
    rejected = invoke('--config', source, '--profile', 'DEV', 'doctor', '--json')
    assert rejected.returncode == 1
    assert not received


@pytest.mark.parametrize('credential', ['environment', 'flag_environment', 'flag_password'])
def test_explicit_credentials_override_profile_references(profiles_context, profile_http_peer, tmp_path, credential):
    import base64
    invoke, _, _ = profiles_context
    port, received = profile_http_peer
    source = tmp_path / 'credentials.yaml'
    source.write_text(f'connection:\n  host: 127.0.0.1\n  port: {port}\n  client: "040"\n'
                      '  user: TEST\n  password_env: PROFILE_TEST_PASSWORD\n')
    assert invoke('profile', 'import', source, '--name', 'DEV').returncode == 0
    flags = []
    env = {'ERPL_ADT_PASSWORD': 'PRIVATE114_ENV'}
    expected_secret = 'PRIVATE114_ENV'
    if credential == 'flag_environment':
        flags = ['--password-env', 'EXPLICIT_PASSWORD']
        env['EXPLICIT_PASSWORD'] = 'PRIVATE114_FLAG_ENV'
        expected_secret = 'PRIVATE114_FLAG_ENV'
    elif credential == 'flag_password':
        flags = ['--password', 'PRIVATE114_FLAG']
        expected_secret = 'PRIVATE114_FLAG'
    checked = invoke('--profile', 'DEV', *flags, 'doctor', '--json', extra_env=env)
    assert checked.returncode == 0, checked.stdout + checked.stderr
    expected = 'Basic ' + base64.b64encode(f'TEST:{expected_secret}'.encode()).decode()
    assert received and all(auth == expected for _, auth, _ in received)
    assert 'PRIVATE114' not in checked.stdout + checked.stderr


def test_effective_config_reports_sources_without_resolving_secrets(profiles_context, tmp_path):
    invoke, _, _ = profiles_context
    source = tmp_path / 'effective.yaml'
    source.write_text('connection:\n  host: stored.example.invalid\n  port: 44300\n'
                      '  https: true\n  client: "040"\n  user: TEST\n'
                      '  password_env: UNSET_PROFILE114_PASSWORD\n')
    assert invoke('profile', 'import', source, '--name', 'DEV').returncode == 0
    inspected = invoke('profile', 'effective', '--profile', 'DEV', '--host', 'flag.example.invalid',
                       '--json', extra_env={'ERPL_ADT_CLIENT': '100'})
    assert inspected.returncode == 0, inspected.stdout + inspected.stderr
    document = json.loads(inspected.stdout)
    assert document['profile'] == {'name': 'DEV', 'source': 'command_line'}
    assert document['connection']['host'] == 'flag.example.invalid'
    assert document['connection']['client'] == '100'
    assert document['connection']['port'] == 44300
    assert 'password_env' not in document['connection']
    assert document['connection']['password'] is None
    assert document['connection']['language'] == 'EN'
    assert document['sources']['language'] == 'default'
    assert document['sources']['host'] == 'flag:host'
    assert document['sources']['client'] == 'environment:ERPL_ADT_CLIENT'
    assert document['sources']['port'] == 'profile:DEV'
    assert document['sources']['password'] == 'blocked:profile:DEV:password_env'
    assert document['credential_reuse_allowed'] is False


def test_effective_snc_defaults_do_not_load_the_provider(profiles_context, tmp_path):
    invoke, _, _ = profiles_context
    source = tmp_path / 'snc.yaml'
    import yaml
    source.write_text(yaml.safe_dump({'connection': {
        'host': 'snc.example.invalid', 'client': '040', 'auth': 'snc',
        'snc_partner': 'p:CN=TEST', 'snc_library': str(tmp_path / 'not-installed-provider')
    }}))
    assert invoke('profile', 'import', source, '--name', 'SNC').returncode == 0
    result = invoke('profile', 'effective', '--profile', 'SNC', '--json')
    assert result.returncode == 0, result.stdout + result.stderr
    document = json.loads(result.stdout)
    assert document['connection']['sysnr'] == '00'
    assert document['connection']['snc_qop'] == '9'
    assert document['connection']['language'] == 'EN'
    assert document['connection']['password'] is None
    assert document['sources']['password'] == 'not_applicable'


@pytest.mark.parametrize('credential', ['flag', 'environment', 'legacy'])
def test_effective_config_never_prints_password_values(profiles_context, credential):
    invoke, _, working = profiles_context
    flags, env = [], {}
    expected_source = 'legacy'
    if credential == 'flag':
        flags = ['--password', 'PRIVATE114_FLAG_SECRET']
        expected_source = 'flag:password'
    elif credential == 'environment':
        env = {'ERPL_ADT_PASSWORD': 'PRIVATE114_ENV_SECRET'}
        expected_source = 'environment:ERPL_ADT_PASSWORD'
    else:
        (working / '.adt.creds').write_text(json.dumps({'password': 'PRIVATE114_LEGACY_SECRET'}))
    inspected = invoke('profile', 'effective', *flags, '--json', extra_env=env)
    assert inspected.returncode == 0, inspected.stdout + inspected.stderr
    document = json.loads(inspected.stdout)
    assert document['connection']['password'] == '[redacted]'
    assert document['sources']['password'] == expected_source
    assert 'PRIVATE114' not in inspected.stdout + inspected.stderr


def test_named_profile_workflow_preserves_destinations_and_never_resolves_passwords(profiles_context, tmp_path):
    invoke, home, unrelated = profiles_context
    for name in ['DEV', 'QAS']:
        source = tmp_path / f'{name}.yaml'
        source.write_text(f'connection:\n  host: {name.lower()}.example.invalid\n'
                          '  port: 44300\n  https: true\n  client: "040"\n'
                          '  auth: basic\n  user: TEST\n  password_env: PROFILE_TEST_PASSWORD\n')
        result = invoke('profile', 'import', source, '--name', name, '--json')
        assert result.returncode == 0, result.stdout + result.stderr
        assert 'PRIVATE114' not in result.stdout + result.stderr
    listed = invoke('profile', 'list', '--json')
    assert listed.returncode == 0, listed.stdout + listed.stderr
    entries = json.loads(listed.stdout)['profiles']
    assert {entry['name'] for entry in entries} == {'DEV', 'QAS'}
    assert len({entry['id'] for entry in entries}) == 2
    assert not any(entry['selected'] for entry in entries)
    assert invoke('profile', 'select', 'DEV').returncode == 0
    assert invoke('profile', 'select', 'MISSING').returncode == 1
    assert invoke('profile', 'remove', 'DEV').returncode == 1
    shown = invoke('profile', 'show', 'DEV', '--json')
    assert shown.returncode == 0, shown.stdout + shown.stderr
    document = json.loads(shown.stdout)
    assert document['selected'] is True
    assert document['connection']['client'] == '040'
    assert document['connection']['password_env'] == 'PROFILE_TEST_PASSWORD'
    assert 'PRIVATE114' not in shown.stdout + shown.stderr
    assert invoke('profile', 'remove', 'QAS').returncode == 0
    assert set(json.loads((home / 'profiles.json').read_bytes())['profiles']) == {'DEV'}
    assert 'PRIVATE114' not in (home / 'profiles.json').read_text()
    assert not (unrelated / '.adt.creds').exists()


def test_profile_import_refuses_plaintext_password_without_saving_it(profiles_context, tmp_path):
    invoke, home, _ = profiles_context
    source = tmp_path / 'unsafe.yaml'
    source.write_text('connection:\n  host: localhost\n  user: TEST\n'
                      '  client: "001"\n  password: PRIVATE114_INLINE\n')
    result = invoke('profile', 'import', source, '--name', 'DEV', '--json')
    assert result.returncode == 1, result.stdout + result.stderr
    assert 'PRIVATE114_INLINE' not in result.stdout + result.stderr
    assert not (home / 'profiles.json').exists()


@pytest.mark.parametrize('field', ['client_certificate', 'client_key', 'ca_certificate', 'snc_library'])
def test_profile_import_refuses_paths_that_change_meaning_in_another_directory(profiles_context, tmp_path, field):
    invoke, home, _ = profiles_context
    source = tmp_path / 'relative.yaml'
    source.write_text('connection:\n  host: localhost\n  user: TEST\n  client: "001"\n'
                      f'  {field}: relative-file\n')
    result = invoke('profile', 'import', source, '--name', 'DEV', '--json')
    assert result.returncode == 1, result.stdout + result.stderr
    assert 'absolute' in result.stdout + result.stderr
    assert not (home / 'profiles.json').exists()


def peer(store, name, fail_sync=None, action=None):
    executable = Path(__file__).parents[2] / 'build/test/erpl_adt_profile_peer'
    if os.name == 'nt':
        executable = executable.with_suffix('.exe')
    env = dict(os.environ)
    env.pop('ERPL_ADT_TEST_FAIL_SYNC', None)
    if fail_sync:
        env['ERPL_ADT_TEST_FAIL_SYNC'] = fail_sync
    return subprocess.run([str(executable), str(store), name, *([action] if action else [])], env=env,
                          capture_output=True, text=True, timeout=10)


@pytest.mark.skipif(sys.platform != 'linux', reason='Linux linker fault injection')
def test_disk_sync_failure_preserves_existing_profiles(tmp_path):
    store = tmp_path / 'profiles.json'
    assert peer(store, 'DEV').returncode == 0
    before = store.read_bytes()
    failed = peer(store, 'QAS', 'file')
    assert failed.returncode == 1, failed.stdout + failed.stderr
    assert 'sync' in failed.stderr.lower()
    assert store.read_bytes() == before
    assert not list(tmp_path.glob('.profiles-*.tmp'))
    assert peer(store, 'QAS').returncode == 0
    assert set(json.loads(store.read_bytes())['profiles']) == {'DEV', 'QAS'}


@pytest.mark.skipif(sys.platform != 'linux', reason='Linux linker fault injection')
def test_directory_sync_failure_reports_commit_uncertainty(tmp_path):
    store = tmp_path / 'profiles.json'
    assert peer(store, 'DEV').returncode == 0
    failed = peer(store, 'QAS', 'directory')
    assert failed.returncode == 1, failed.stdout + failed.stderr
    assert 'replaced' in failed.stderr.lower()
    assert 'synchronization' in failed.stderr.lower()
    assert set(json.loads(store.read_bytes())['profiles']) == {'DEV', 'QAS'}
    assert not list(tmp_path.glob('.profiles-*.tmp'))


def test_competing_native_processes_preserve_all_successful_imports(tmp_path):
    store = tmp_path / 'profiles.json'
    assert peer(store, 'BASE').returncode == 0
    names = [f'DEV{index}' for index in range(12)]
    with ThreadPoolExecutor(max_workers=12) as pool:
        results = list(pool.map(lambda name: peer(store, name), names))
    accepted = {'BASE'}
    for name, result in zip(names, results):
        if result.returncode == 0:
            accepted.add(name)
        else:
            assert result.returncode == 1
            assert 'busy' in result.stderr.lower()
    assert set(json.loads(store.read_bytes())['profiles']) == accepted
    # OS locks must be released when each child exits; the remaining lock file
    # is expected and must not prevent a subsequent independent command.
    assert peer(store, 'AFTER').returncode == 0


def test_named_profile_live_doctor_discovery_and_object_read(tmp_path):
    """Opt-in real SAP acceptance; fixture HTTP success is not this evidence."""
    source_name = os.getenv('SAP_PROFILE_TEST_CONFIG')
    if not source_name:
        pytest.skip('Set SAP_PROFILE_TEST_CONFIG for live named-destination acceptance')
    import yaml
    source = Path(source_name)
    original = source.read_bytes()
    config = yaml.safe_load(original)
    assert 'password' not in config['connection'], 'Use password_env or SSO for live profile acceptance'
    binary = Path(__file__).parents[2] / 'build/erpl-adt'
    if os.name == 'nt':
        binary = binary.with_suffix('.exe')
    env = {key: value for key, value in os.environ.items()
           if not key.startswith(('SAP_', 'ERPL_ADT_', 'SAPRFC_TRACE_'))}
    env.update(DATAZOO_DISABLE_TELEMETRY='1', ERPL_ADT_PROFILE_STORE=str(tmp_path / 'profiles.json'))
    if variable := config['connection'].get('password_env'):
        env[variable] = os.environ[variable]
    def invoke(*args):
        return subprocess.run([str(binary), *map(str, args)], cwd=tmp_path, env=env,
                              capture_output=True, text=True, encoding='utf-8', timeout=60)
    imported = invoke('profile', 'import', source, '--name', 'LIVE')
    assert imported.returncode == 0, imported.stdout + imported.stderr
    assert invoke('profile', 'select', 'LIVE').returncode == 0
    before = (tmp_path / 'profiles.json').read_bytes()
    for command in [('doctor',), ('discover', 'services'),
                    ('object', 'read', '/sap/bc/adt/oo/classes/cl_abap_random')]:
        result = invoke(*command, '--json')
        assert result.returncode == 0, result.stdout + result.stderr
        if command == ('doctor',):
            assert json.loads(result.stdout)['ok']
        if command[0] == 'object':
            assert 'CL_ABAP_RANDOM' in result.stdout.upper()
    assert source.read_bytes() == original
    assert (tmp_path / 'profiles.json').read_bytes() == before
    assert not (tmp_path / '.adt.creds').exists()


@pytest.mark.parametrize('command', [('profile', 'effective'), ('discover', 'services')])
def test_empty_password_reference_never_falls_back_to_saved_password(
        profiles_context, profile_http_peer, command):
    invoke, _, working = profiles_context
    port, received = profile_http_peer
    (working / '.adt.creds').write_text(json.dumps({
        'host': '127.0.0.1', 'port': port, 'user': 'TEST',
        'password': 'PRIVATE114_LEGACY_SECRET'}))
    result = invoke(*command, '--password-env', '', '--json')
    assert result.returncode != 0
    assert received == []
    assert 'PRIVATE114' not in result.stdout + result.stderr


@pytest.mark.parametrize('clear_ca', [False, True])
def test_saved_ca_reference_is_reused_only_while_trust_is_unchanged(profiles_context, tmp_path, clear_ca):
    import yaml
    invoke, _, _ = profiles_context
    ca = str(tmp_path / 'trusted-ca.pem')
    source = tmp_path / 'trusted.yaml'
    source.write_text(yaml.safe_dump({'connection': {
        'host': 'sap.example.invalid', 'port': 443, 'https': True, 'user': 'TEST',
        'ca_certificate': ca, 'password_env': 'UNSET_PROFILE114_PASSWORD'}}))
    assert invoke('profile', 'import', source, '--name', 'TRUSTED').returncode == 0
    flags = ['--ca-certificate', ''] if clear_ca else []
    result = invoke('profile', 'effective', '--profile', 'TRUSTED', *flags, '--json')
    assert result.returncode == 0, result.stdout + result.stderr
    document = json.loads(result.stdout)
    assert document['credential_reuse_allowed'] is (not clear_ca)
    if clear_ca:
        assert document['connection']['password'] is None
        assert 'ca_certificate' not in document['connection']
        assert document['sources']['password'] == 'blocked:profile:TRUSTED:password_env'
    else:
        assert document['connection']['ca_certificate'] == ca
        assert document['connection']['password_env'] == 'UNSET_PROFILE114_PASSWORD'
        assert document['sources']['password'] == 'profile:TRUSTED:password_env'


def test_native_profile_reports_reference_without_opening_store(profiles_context, tmp_path):
    invoke, home, _ = profiles_context
    source = tmp_path / 'native.yaml'
    source.write_text('connection:\n  host: original.invalid\n  port: 443\n  https: true\n  user: TEST\n')
    assert invoke('profile', 'import', source, '--name', 'NATIVE').returncode == 0
    path = home / 'profiles.json'
    document = json.loads(path.read_text())
    document['profiles']['NATIVE']['credential'] = 'native'
    path.write_text(json.dumps(document))
    result = invoke('--profile', 'NATIVE', 'profile', 'effective', '--json',
                    extra_env={'DBUS_SESSION_BUS_ADDRESS': 'invalid:'})
    assert result.returncode == 0, result.stdout + result.stderr
    assert 'profile:NATIVE:native' in result.stdout
    assert 'PRIVATE114' not in result.stdout + result.stderr
    # A retarget must fail before attempting to open the OS store or network.
    changed = invoke('--profile', 'NATIVE', '--host', '127.0.0.1', 'discover', 'services', '--json',
                     extra_env={'DBUS_SESSION_BUS_ADDRESS': 'invalid:'})
    assert changed.returncode != 0
    assert 'Named profile credentials cannot be reused' in changed.stdout + changed.stderr


@pytest.mark.parametrize('missing', ['host', 'port', 'https', 'user', 'client'])
def test_native_enrollment_requires_an_explicit_destination(profiles_context, tmp_path, missing):
    invoke, home, _ = profiles_context
    connection = dict(host='sap.example.test', port=443, https=True, user='TEST', client='040')
    del connection[missing]
    source = tmp_path / 'incomplete.yaml'
    source.write_text(json.dumps(dict(connection=connection)))
    result = invoke('profile', 'enroll', source, '--name', 'DEV',
                    '--password-env', 'PROFILE_TEST_PASSWORD', '--json',
                    extra_env={'DBUS_SESSION_BUS_ADDRESS': 'invalid:'})
    assert result.returncode != 0
    assert 'explicit' in result.stdout.lower() and missing in result.stdout.lower(), result.stdout
    assert not (home / 'profiles.json').exists()
    assert 'PRIVATE114' not in result.stdout + result.stderr


def test_native_enrollment_refuses_mistyped_connection_flags(profiles_context, tmp_path):
    invoke, home, _ = profiles_context
    source = tmp_path / 'complete.yaml'
    source.write_text(json.dumps(dict(connection=dict(host='sap.example.test', port=443,
                                                     https=True, user='TEST', client='040'))))
    result = invoke('profile', 'enroll', source, '--name', 'DEV', '--clinet', '100',
                    '--password-env', 'PROFILE_TEST_PASSWORD', '--json',
                    extra_env={'DBUS_SESSION_BUS_ADDRESS': 'invalid:'})
    assert result.returncode == 99, result.stdout + result.stderr
    assert 'Unknown flag --clinet' in result.stdout + result.stderr
    assert not (home / 'profiles.json').exists()


def test_only_selected_profile_can_be_deselected_then_removed(profiles_context, tmp_path):
    invoke, home, _ = profiles_context
    source = tmp_path / 'broken.yaml'
    source.write_text('connection:\n  host: sap.example.test\n  port: 443\n  https: true\n'
                      '  user: TEST\n  client: "040"\n  password_env: NEVER_SET_114\n')
    assert invoke('profile', 'import', source, '--name', 'ONLY').returncode == 0
    assert invoke('profile', 'select', 'ONLY').returncode == 0
    assert invoke('profile', 'remove', 'ONLY').returncode != 0
    before = json.loads((home / 'profiles.json').read_text())['profiles']
    deselected = invoke('profile', 'deselect', '--json')
    assert deselected.returncode == 0, deselected.stdout + deselected.stderr
    assert json.loads(deselected.stdout)['ok']
    document = json.loads((home / 'profiles.json').read_text())
    assert 'selected' not in document
    assert document['profiles'] == before
    assert invoke('profile', 'deselect').returncode == 0
    assert invoke('profile', 'deselect', 'ONLY').returncode != 0
    assert invoke('profile', 'deselect', '--typo').returncode != 0
    assert invoke('profile', 'remove', 'ONLY').returncode == 0


@pytest.mark.skipif(sys.platform != 'linux', reason='Linux linker fault injection')
@pytest.mark.parametrize('failure', ['file', 'directory'])
def test_failed_native_profile_removal_preserves_credential_and_reports_id(tmp_path, failure):
    store = tmp_path / 'profiles.json'
    assert peer(store, 'DEV').returncode == 0
    document = json.loads(store.read_text())
    profile = document['profiles']['DEV']
    identifier = profile['id']
    profile['credential'] = 'native'
    profile['connection'].pop('password_env')
    store.write_text(json.dumps(document))
    removed = peer(store, 'DEV', failure, action='remove')
    assert removed.returncode == 1
    assert 'native-remove-called' not in removed.stdout
    if failure == 'directory':
        assert 'DEV' not in json.loads(store.read_text())['profiles']
        assert identifier in removed.stderr, 'Committed deletion must identify its retained native entry'
    else:
        assert 'DEV' in json.loads(store.read_text())['profiles']
    assert not list(tmp_path.glob('.profiles-*.tmp'))


def test_deselect_native_profile_does_not_require_credential_service(profiles_context, tmp_path):
    invoke, home, _ = profiles_context
    source = tmp_path / 'native.yaml'
    source.write_text('connection:\n  host: sap.example.test\n  port: 443\n  https: true\n'
                      '  user: TEST\n  client: "040"\n')
    assert invoke('profile', 'import', source, '--name', 'NATIVE').returncode == 0
    assert invoke('profile', 'select', 'NATIVE').returncode == 0
    path = home / 'profiles.json'
    document = json.loads(path.read_text())
    document['profiles']['NATIVE']['credential'] = 'native'
    path.write_text(json.dumps(document))
    result = invoke('profile', 'deselect', '--json', extra_env={'DBUS_SESSION_BUS_ADDRESS': 'invalid:'})
    assert result.returncode == 0, result.stdout + result.stderr
    expected = dict(document)
    expected.pop('selected')
    assert json.loads(path.read_text()) == expected


@pytest.mark.parametrize('command,overrides,required', [
    (['doctor'], {}, True),
    (['mcp'], {}, True),
    (['mcp', '-c', '{snc_config}'], {}, False),
    (['profile', 'enroll', 'input.yaml', '--name', 'NEW'], {}, True),
    (['profile', 'remove', 'NATIVE'], {}, True),
    (['profile', 'effective'], {}, False),
    (['doctor', '--help'], {}, False),
    (['profile', 'enroll', '--help'], {}, False),
    (['profile', 'deselect'], {}, False),
    (['doctor', '--password', 'explicit'], {}, False),
    (['doctor', '--password-env', 'EXPLICIT_PASSWORD'], {}, False),
    (['doctor'], {'SAP_PASSWORD': 'explicit'}, False),
    (['doctor', '--user', 'DIFFERENT'], {}, False),
    (['doctor', '--auth', 'snc'], {}, False),
])
def test_native_startup_only_for_native_credential_consumers(profiles_context, tmp_path, command, overrides, required):
    invoke, home, unrelated = profiles_context
    source = tmp_path / 'startup.yaml'
    source.write_text('connection:\n  host: sap.example.test\n  port: 443\n  https: true\n'
                      '  user: TEST\n  client: "040"\n')
    assert invoke('profile', 'import', source, '--name', 'NATIVE').returncode == 0
    assert invoke('profile', 'select', 'NATIVE').returncode == 0
    path = home / 'profiles.json'
    document = json.loads(path.read_text())
    document['profiles']['NATIVE']['credential'] = 'native'
    path.write_text(json.dumps(document))
    if '{snc_config}' in command:
        snc_config = tmp_path / 'snc.yaml'
        snc_config.write_text('connection:\n  host: sap.example.test\n  port: 3300\n'
                             '  client: "040"\n  auth: snc\n  sysnr: "00"\n'
                             '  snc_partner: "p:CN=TEST"\n'
                             f'  snc_library: {json.dumps(str(tmp_path / "not-loaded-provider"))}\n')
        assert invoke('profile', 'effective', '--config', snc_config, '--json').returncode == 0
        command = [str(snc_config) if value == '{snc_config}' else value for value in command]
    executable = Path(__file__).parents[2] / 'build/test/erpl_adt_profile_peer'
    if os.name == 'nt':
        executable = executable.with_suffix('.exe')
    env = {key: value for key, value in os.environ.items()
           if not key.startswith(('SAP_', 'ERPL_ADT_', 'SAPRFC_TRACE_'))}
    env.update(ERPL_ADT_PROFILE_STORE=str(path), DBUS_SESSION_BUS_ADDRESS='invalid:', **overrides)
    result = subprocess.run([str(executable), '--startup-probe', *command], cwd=unrelated,
                            env=env, capture_output=True, text=True, timeout=15)
    assert result.returncode == 0, result.stderr
    assert result.stdout.strip() == ('required' if required else 'not-required')
