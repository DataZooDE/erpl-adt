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
    default_binary = Path(__file__).parents[2] / 'build' / ('erpl-adt.exe' if os.name == 'nt' else 'erpl-adt')
    binary = Path(os.getenv('ERPL_ADT_BINARY', str(default_binary))).resolve()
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


def test_migrated_legacy_reference_keeps_stable_profile_identity(profiles_context, tmp_path):
    invoke, home, working = profiles_context
    source = tmp_path / 'legacy-target.yaml'
    source.write_text('connection:\n  host: legacy.example.test\n  port: 443\n  https: true\n'
                      '  client: "040"\n  user: LEGACY\n  password_env: PROFILE_TEST_PASSWORD\n')
    assert invoke('profile', 'import', source, '--name', 'LEGACY').returncode == 0
    profile = json.loads(invoke('profile', 'show', 'LEGACY', '--json').stdout)
    reference = {'schema_version': 1, 'profile_reference': {'name': 'LEGACY', 'id': profile['id']}}
    legacy = working / '.adt.creds'
    legacy.write_text(json.dumps(reference))
    resolved = invoke('profile', 'effective', '--json')
    assert resolved.returncode == 0, resolved.stdout + resolved.stderr
    effective = json.loads(resolved.stdout)
    assert effective['connection']['host'] == 'legacy.example.test'
    assert effective['profile'] == {'name': 'LEGACY', 'source': 'legacy_reference'}
    assert 'selected' not in json.loads((home / 'profiles.json').read_text())
    assert invoke('profile', 'remove', 'LEGACY').returncode == 0
    assert invoke('profile', 'import', source, '--name', 'LEGACY').returncode == 0
    rejected = invoke('profile', 'effective', '--json')
    assert rejected.returncode != 0, 'A recreated name must not retarget a migrated reference'
    assert invoke('--profile', 'LEGACY', 'profile', 'effective', '--json').returncode == 0
    assert json.loads(legacy.read_text()) == reference


@pytest.mark.parametrize('change', ['extra-password', 'extra-connection', 'floating-version',
                                    'bad-name', 'bad-id', 'unknown-field', 'non-object',
                                    'missing-reference', 'future-version'])
def test_legacy_reference_rejects_mixed_or_malformed_settings(profiles_context, change):
    invoke, _, working = profiles_context
    reference = {'schema_version': 1, 'profile_reference': {
        'name': 'DEV', 'id': '0123456789abcdef0123456789abcdef'}}
    if change == 'missing-reference':
        del reference['profile_reference']
    elif change == 'future-version':
        reference = {'schema_version': 2, 'profile_ref': reference['profile_reference']}
    elif change == 'extra-password':
        reference['password'] = 'PLANTED_REFERENCE_SECRET'
    elif change == 'extra-connection':
        reference['host'] = 'untrusted.example.test'
    elif change == 'floating-version':
        reference['schema_version'] = 1.0
    elif change == 'bad-name':
        reference['profile_reference']['name'] = '../DEV'
    elif change == 'bad-id':
        reference['profile_reference']['id'] = 'invalid'
    elif change == 'unknown-field':
        reference['profile_reference']['other'] = 'value'
    else:
        reference['profile_reference'] = []
    (working / '.adt.creds').write_text(json.dumps(reference))
    result = invoke('profile', 'effective', '--json')
    assert result.returncode != 0
    assert 'PLANTED_REFERENCE_SECRET' not in result.stdout + result.stderr


@pytest.mark.parametrize('field', ['name', 'id', 'profile_reference', 'schema_version'])
def test_legacy_reference_rejects_duplicate_json_keys(profiles_context, tmp_path, field):
    invoke, _, working = profiles_context
    source = tmp_path / 'duplicate.yaml'
    source.write_text('connection:\n  host: original.example.test\n  port: 443\n  https: true\n')
    assert invoke('profile', 'import', source, '--name', 'DEV').returncode == 0
    profile = json.loads(invoke('profile', 'show', 'DEV', '--json').stdout)
    reference = json.dumps({'schema_version': 1, 'profile_reference': {'name': 'DEV', 'id': profile['id']}})
    marker = json.dumps(field) + ':'
    reference = reference.replace(marker, marker + 'null,' + marker, 1)
    (working / '.adt.creds').write_text(reference)
    result = invoke('profile', 'effective', '--json')
    assert result.returncode != 0, 'Ambiguous migrated reference was accepted'


def test_legacy_reference_does_not_authorize_loading_an_snc_library(profiles_context, tmp_path):
    invoke, _, working = profiles_context
    source = tmp_path / 'snc.yaml'
    library = str(tmp_path / 'not-loaded-provider')
    source.write_text(json.dumps({'connection': {'host': 'sap.example.test', 'port': 443,
        'https': True, 'auth': 'snc', 'client': '040', 'sysnr': '00',
        'snc_partner': 'p:CN=TEST', 'snc_library': library}}))
    assert invoke('profile', 'import', source, '--name', 'SSO').returncode == 0
    profile = json.loads(invoke('profile', 'show', 'SSO', '--json').stdout)
    (working / '.adt.creds').write_text(json.dumps({'schema_version': 1,
        'profile_reference': {'name': 'SSO', 'id': profile['id']}}))
    assert invoke('profile', 'effective', '--json').returncode != 0
    explicit = invoke('--snc-library', library, 'profile', 'effective', '--json')
    assert explicit.returncode == 0, explicit.stdout + explicit.stderr
    assert json.loads(explicit.stdout)['sources']['snc_library'] == 'flag:snc-library'


@pytest.mark.parametrize('document', [
    {'schema_version': 1, 'profile_reference': {'name': 'DEV', 'id': '0123456789abcdef0123456789abcdef'}},
    {'schema_version': 2}, {'profile_reference': None},
])
def test_login_preserves_migrated_reference(profiles_context, document):
    invoke, _, working = profiles_context
    legacy = working / '.adt.creds'
    original = json.dumps(document)
    legacy.write_text(original)
    result = invoke('login', '--host', 'replacement.example.test', '--user', 'OTHER',
                    '--password-env', 'PROFILE_TEST_PASSWORD', '--client', '041')
    assert result.returncode != 0, 'Login silently replaced the reference with a plaintext password'
    assert 'reference' in result.stderr.lower() and 'logout' in result.stderr.lower()
    assert legacy.read_text() == original
    assert 'PRIVATE114' not in result.stdout + result.stderr


@pytest.mark.parametrize('selector', ['environment', 'default', 'config'])
def test_explicit_selection_precedes_broken_legacy_reference(profiles_context, tmp_path, selector):
    invoke, _, working = profiles_context
    source = tmp_path / 'chosen.yaml'
    source.write_text('connection:\n  host: chosen.example.test\n  port: 443\n  https: true\n')
    assert invoke('profile', 'import', source, '--name', 'CHOSEN').returncode == 0
    (working / '.adt.creds').write_text(json.dumps({'schema_version': 1,
        'profile_reference': {'name': 'DELETED', 'id': '0123456789abcdef0123456789abcdef'}}))
    flags, environment = [], {}
    if selector == 'default':
        assert invoke('profile', 'select', 'CHOSEN').returncode == 0
    elif selector == 'environment':
        environment = {'ERPL_ADT_PROFILE': 'CHOSEN'}
    else:
        flags = ['--config', str(source)]
    result = invoke(*flags, 'profile', 'effective', '--json', extra_env=environment)
    assert result.returncode == 0, result.stdout + result.stderr
    assert json.loads(result.stdout)['connection']['host'] == 'chosen.example.test'


@pytest.mark.parametrize('action', ['login', 'logout'])
def test_legacy_writers_respect_migration_lock(profiles_context, action):
    invoke, _, working = profiles_context
    legacy = working / '.adt.creds'
    original = json.dumps({'host': 'original.example.test', 'user': 'ORIGINAL', 'client': '040'})
    legacy.write_text(original)
    with (working / '.adt.creds.lock').open('w+b') as lock:
        lock.write(b'0')
        lock.flush()
        lock.seek(0)
        if os.name == 'nt':
            import msvcrt
            msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
        else:
            import fcntl
            fcntl.flock(lock.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)
        flags = ['--host', 'replacement.example.test', '--user', 'OTHER',
                 '--password-env', 'PROFILE_TEST_PASSWORD'] if action == 'login' else []
        result = invoke(action, *flags)
        assert result.returncode != 0, 'Writer ignored migration lock'
        assert 'lock' in result.stderr.lower() or 'busy' in result.stderr.lower()
        assert legacy.read_text() == original
        if os.name == 'nt':
            lock.seek(0)
            msvcrt.locking(lock.fileno(), msvcrt.LK_UNLCK, 1)
    # Closing the lock restores normal behavior, without unlinking its inode.
    assert invoke('logout').returncode == 0
    assert not legacy.exists()
    assert (working / '.adt.creds.lock').exists()


@pytest.mark.parametrize("apply_value", [None, "false", "off"])
def test_migration_preview_is_redacted_and_ignores_destination_environment(profiles_context, apply_value):
    invoke, home, working = profiles_context
    legacy = working / '.adt.creds'
    original = json.dumps({'host': 'legacy.example.test', 'port': 443, 'use_https': True,
        'user': 'LEGACY', 'client': '040', 'password': 'PRIVATE_MIGRATION_114', 'auth': 'basic'})
    legacy.write_text(original)
    flags = [] if apply_value is None else ['--apply=' + apply_value]
    result = invoke('profile', 'migrate', legacy, '--name', 'DEV', '--json', *flags,
                    extra_env={'SAP_HOST': 'wrong.example.test', 'SAP_CLIENT': '999',
                               'DBUS_SESSION_BUS_ADDRESS': 'unix:path=/nonexistent'})
    assert result.returncode == 0, result.stdout + result.stderr
    preview = json.loads(result.stdout)
    assert preview['applied'] is False
    assert preview['connection']['host'] == 'legacy.example.test'
    assert preview['connection']['client'] == '040'
    assert preview['credential'] == 'native'
    assert 'PRIVATE_MIGRATION' not in result.stdout + result.stderr
    assert legacy.read_text() == original
    assert not (home / 'profiles.json').exists()
    assert not (working / '.adt.creds.lock').exists()


@pytest.mark.parametrize('mutation', ['duplicate', 'port-type', 'missing-client', 'unsafe-tls',
                                     'unknown-field', 'invalid-client', 'non-basic'])
def test_migration_rejects_ambiguous_legacy_settings_without_writes(profiles_context, mutation):
    invoke, home, working = profiles_context
    document = {'host': 'legacy.example.test', 'port': 443, 'use_https': True,
                'user': 'LEGACY', 'client': '040', 'password': 'PRIVATE_MIGRATION_114'}
    if mutation == 'port-type': document['port'] = '443'
    elif mutation == 'missing-client': del document['client']
    elif mutation == 'unsafe-tls': document['insecure'] = True
    elif mutation == 'unknown-field': document['password_env'] = 'UNEXPECTED'
    elif mutation == 'invalid-client': document['client'] = '../'
    elif mutation == 'non-basic': document['auth'] = 'snc'
    content = json.dumps(document)
    if mutation == 'duplicate': content = content.replace('"host":', '"host": "other", "host":', 1)
    legacy = working / '.adt.creds'
    legacy.write_text(content)
    result = invoke('profile', 'migrate', legacy, '--name', 'DEV', '--apply', '--json')
    assert result.returncode != 0
    assert 'PRIVATE_MIGRATION' not in result.stdout + result.stderr
    assert legacy.read_text() == content
    assert not (home / 'profiles.json').exists()


@pytest.mark.skipif(os.name == 'nt', reason='POSIX terminal fixture; Windows uses the same save transaction')
@pytest.mark.parametrize('concurrent_action', ['logout', 'migration'])
def test_idle_login_wizard_does_not_lock_other_credential_commands(profiles_context, concurrent_action):
    import fcntl
    import pty
    import select
    import struct
    import termios
    import time
    invoke, home, working = profiles_context
    env = {key: value for key, value in os.environ.items()
           if not key.startswith(('SAP_', 'ERPL_ADT_', 'SAPRFC_TRACE_'))}
    env.update(HOME=str(home), USERPROFILE=str(home), TERM='xterm-256color', DATAZOO_DISABLE_TELEMETRY='1')
    binary = Path(__file__).parents[2] / 'build/erpl-adt'
    master, slave = pty.openpty()
    fcntl.ioctl(slave, termios.TIOCSWINSZ, struct.pack('HHHH', 24, 100, 0, 0))
    process = None
    try:
        process = subprocess.Popen([str(binary), 'login'], cwd=working, env=env,
                                   stdin=slave, stdout=slave, stderr=slave, start_new_session=True)
        output = b''
        deadline = time.monotonic() + 10
        while b'Host:' not in output and time.monotonic() < deadline:
            if select.select([master], [], [], 0.2)[0]:
                output += os.read(master, 65536)
            assert process.poll() is None, 'Login wizard exited before accepting input'
        assert b'Host:' in output, 'Login wizard did not render its host prompt'
        if concurrent_action == 'logout':
            result = invoke('logout')
            assert result.returncode == 0, 'Idle login wizard blocked logout: ' + result.stderr
            assert process.poll() is None
        else:
            reference = json.dumps({'schema_version': 1, 'profile_reference': {
                'name': 'MIGRATED', 'id': '0123456789abcdef0123456789abcdef'}})
            legacy = working / '.adt.creds'
            legacy.write_text(reference)
            # Navigate from Host to Save in the real FTXUI form.
            os.write(master, b'\t' * 6 + b'\r')
            deadline = time.monotonic() + 10
            while process.poll() is None and time.monotonic() < deadline:
                if select.select([master], [], [], 0.2)[0]:
                    output += os.read(master, 65536)
            assert process.poll() == 99, 'Wizard did not reject the concurrently installed reference'
            assert legacy.read_text() == reference
    finally:
        if process is not None and process.poll() is None:
            process.terminate()
            try:
                process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait(timeout=5)
        os.close(slave)
        os.close(master)


@pytest.mark.parametrize('flag,value', [('host', 'other.example.test'), ('client', '999'),
    ('password', 'PRIVATE_FLAG_114'), ('password-env', 'PROFILE_TEST_PASSWORD'),
    ('config', 'other.yaml'), ('profile', 'OTHER'), ('auth', 'snc')])
def test_migration_rejects_connection_overrides_instead_of_ignoring_them(profiles_context, flag, value):
    invoke, home, working = profiles_context
    legacy = working / '.adt.creds'
    original = json.dumps({'host': 'original.example.test', 'port': 443, 'use_https': True,
        'user': 'ORIGINAL', 'client': '040', 'password': 'PRIVATE_MIGRATION_114'})
    legacy.write_text(original)
    result = invoke('profile', 'migrate', legacy, '--name', 'DEV', '--json', '--' + flag, value)
    assert result.returncode != 0, 'An explicit connection override was silently ignored'
    assert 'PRIVATE_' not in result.stdout + result.stderr
    assert legacy.read_text() == original
    assert not (home / 'profiles.json').exists()


def test_migration_refuses_hard_linked_plaintext_source(profiles_context):
    invoke, home, working = profiles_context
    legacy = working / '.adt.creds'
    original = json.dumps({'host': 'original.example.test', 'port': 443, 'use_https': True,
        'user': 'ORIGINAL', 'client': '040', 'password': 'PRIVATE_MIGRATION_114'})
    legacy.write_text(original)
    alias = working / 'another-credentials-file'
    os.link(legacy, alias)
    result = invoke('profile', 'migrate', legacy, '--name', 'DEV', '--json')
    assert result.returncode != 0, 'Migration would leave plaintext in another hard link'
    assert 'hard link' in result.stdout + result.stderr
    assert 'PRIVATE_' not in result.stdout + result.stderr
    assert legacy.read_text() == alias.read_text() == original
    assert not (home / 'profiles.json').exists()


@pytest.mark.skipif(os.name == 'nt', reason='POSIX permissions; Windows uses native ACL acceptance')
def test_unreadable_legacy_reference_never_falls_back_to_defaults(profiles_context):
    invoke, _, working = profiles_context
    legacy = working / '.adt.creds'
    legacy.write_text(json.dumps({'schema_version': 1, 'profile_reference':
        {'name': 'DEV', 'id': '0' * 32}}))
    legacy.chmod(0)
    try:
        result = invoke('profile', 'effective', '--json')
        assert result.returncode != 0, 'Unreadable project reference silently selected defaults'
        assert 'localhost' not in result.stdout
    finally:
        legacy.chmod(0o600)


def test_migration_apply_before_source_preserves_the_source_argument(profiles_context):
    invoke, home, working = profiles_context
    legacy = working / '.adt.creds'
    legacy.write_text('malformed legacy JSON')
    result = invoke('profile', 'migrate', '--apply', legacy, '--name', 'DEV', '--json')
    assert result.returncode != 0
    assert 'Invalid legacy credential JSON' in result.stdout + result.stderr
    assert legacy.read_text() == 'malformed legacy JSON'
    assert not (home / 'profiles.json').exists()


def test_broken_legacy_reference_explains_project_local_recovery(profiles_context):
    invoke, _, working = profiles_context
    legacy = working / '.adt.creds'
    reference = {'schema_version': 1, 'profile_reference': {'name': 'REMOVED', 'id': '0' * 32}}
    legacy.write_text(json.dumps(reference))
    result = invoke('discover', 'services', '--json')
    assert result.returncode != 0
    explanation = result.stdout + result.stderr
    assert '.adt.creds' in explanation
    assert 'logout' in explanation
    assert json.loads(legacy.read_text()) == reference


def test_negotiate_login_and_profile_roundtrip(profiles_context, tmp_path):
    invoke, _, working = profiles_context
    principal = 'HTTP/Sap.MixedCase.test@EXAMPLE.TEST'
    login = invoke('login', '--host', 'sap.example.test', '--port', '443', '--https',
                   '--auth', 'negotiate', '--kerberos-principal', principal,
                   '--password', 'PRIVATE118_MUST_NOT_SAVE')
    assert login.returncode == 0, login.stdout + login.stderr
    saved = json.loads((working / '.adt.creds').read_text())
    assert saved['auth'] == 'negotiate'
    assert saved['kerberos_principal'] == principal
    assert 'PRIVATE118' not in json.dumps(saved)
    effective = invoke('profile', 'effective', '--json')
    assert effective.returncode == 0, effective.stdout + effective.stderr
    assert json.loads(effective.stdout)['connection']['kerberos_principal'] == principal
    assert invoke('--host', 'different.test', 'profile', 'effective', '--json').returncode != 0
    source = tmp_path / 'negotiate.yaml'
    source.write_text('connection:\n  host: sap.example.test\n  port: 443\n  https: true\n'
                      '  auth: negotiate\n  kerberos_principal: ' + principal + '\n')
    imported = invoke('profile', 'import', source, '--name', 'KERBEROS')
    assert imported.returncode == 0, imported.stdout + imported.stderr
    effective = invoke('--profile', 'KERBEROS', 'profile', 'effective', '--json')
    assert effective.returncode == 0, effective.stdout + effective.stderr
    assert json.loads(effective.stdout)['connection']['kerberos_principal'] == principal


@pytest.mark.parametrize('override', [{'SAP_HOST': 'other.test'}, {'ERPL_ADT_PORT': '8443'}])
def test_negotiate_environment_destination_requires_explicit_principal(profiles_context, tmp_path, override):
    invoke, _, _ = profiles_context
    source = tmp_path / 'negotiate.yaml'
    source.write_text('connection:\n  host: sap.example.test\n  port: 443\n  https: true\n'
                      '  auth: negotiate\n  kerberos_principal: HTTP/sap.example.test@EXAMPLE.TEST\n')
    rejected = invoke('--config', source, 'profile', 'effective', '--json', extra_env=override)
    assert rejected.returncode != 0
    accepted = invoke('--config', source, 'profile', 'effective', '--json',
                      extra_env={**override, 'ERPL_ADT_KERBEROS_PRINCIPAL': 'HTTP/other.test@EXAMPLE.TEST'})
    assert accepted.returncode == 0, accepted.stdout + accepted.stderr
    # A CLI destination must not inherit even an environment principal.
    rejected = invoke('--config', source, '--host', 'third.test', 'profile', 'effective', '--json',
                      extra_env={'ERPL_ADT_KERBEROS_PRINCIPAL': 'HTTP/other.test@EXAMPLE.TEST'})
    assert rejected.returncode != 0


@pytest.mark.parametrize('fields', [
    '  auth: negotiate\n  https: true\n',
    '  auth: negotiate\n  kerberos_principal: HTTP/sap.example.test@EXAMPLE.TEST\n',
    '  auth: basic\n  https: true\n  kerberos_principal: HTTP/sap.example.test@EXAMPLE.TEST\n',
])
def test_negotiate_profile_import_rejects_incomplete_or_conflicting_authentication(profiles_context, tmp_path, fields):
    invoke, _, _ = profiles_context
    source = tmp_path / 'invalid.yaml'
    source.write_text('connection:\n  host: sap.example.test\n' + fields)
    rejected = invoke('profile', 'import', source, '--name', 'INVALID')
    assert rejected.returncode != 0


@pytest.mark.parametrize('variable', ['ERPL_ADT_NEGOTIATE_SERVER_AUTH', 'SAP_NEGOTIATE_SERVER_AUTH'])
def test_legacy_basic_login_ignores_unrelated_negotiate_policy(profiles_context, variable):
    invoke, _, directory = profiles_context
    result = invoke('login', '--auth', 'basic', '--host', 'sap.example.test',
                    '--user', 'DEVELOPER', '--password-env', 'PROFILE_TEST_PASSWORD',
                    extra_env={variable: 'tls'})
    assert result.returncode == 0, 'Unrelated Negotiate environment blocked Basic login'
    saved = json.loads((directory / '.adt.creds').read_text())
    assert saved['auth'] == 'basic'
    assert saved['host'] == 'sap.example.test'
    assert 'negotiate_server_auth' not in saved


@pytest.mark.parametrize('variable', ['ERPL_ADT_NEGOTIATE_SERVER_AUTH', 'SAP_NEGOTIATE_SERVER_AUTH'])
def test_legacy_negotiate_login_refuses_environment_policy(profiles_context, variable):
    invoke, _, directory = profiles_context
    result = invoke('login', '--auth', 'negotiate', '--host', 'sap.example.test',
                    extra_env={variable: 'tls'})
    assert result.returncode != 0
    assert 'cannot persist a Negotiate server-authentication policy' in result.stderr
    assert not (directory / '.adt.creds').exists()


@pytest.mark.parametrize('auth', ['basic', 'negotiate'])
def test_legacy_login_refuses_explicit_unpersistable_policy(profiles_context, auth):
    invoke, _, directory = profiles_context
    result = invoke('login', '--auth', auth, '--host', 'sap.example.test',
                    '--negotiate-server-auth', 'tls')
    assert result.returncode != 0
    assert 'cannot persist a Negotiate server-authentication policy' in result.stderr
    assert not (directory / '.adt.creds').exists()


@pytest.mark.parametrize('variable', ['ERPL_ADT_NEGOTIATE_SERVER_AUTH', 'SAP_NEGOTIATE_SERVER_AUTH'])
def test_legacy_negotiate_login_ignores_empty_policy_environment(profiles_context, variable):
    invoke, _, directory = profiles_context
    result = invoke('login', '--auth', 'negotiate', '--host', 'sap.example.test', '--https',
                    '--kerberos-principal', 'HTTP/sap.example.test@EXAMPLE.TEST',
                    extra_env={variable: ''})
    assert result.returncode == 0, 'Empty policy environment must match normal resolver behavior'
    assert json.loads((directory / '.adt.creds').read_text())['auth'] == 'negotiate'
