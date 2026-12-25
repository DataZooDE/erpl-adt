"""MCP setup acceptance through the real CLI and generated client configs."""
import json
import os
from pathlib import Path
import shutil
import subprocess

import pytest


@pytest.fixture
def setup_context(tmp_path, monkeypatch):
    binary = Path(os.environ.get('ERPL_ADT_BINARY', Path(__file__).parents[2] / 'build/erpl-adt')).resolve()
    installation = tmp_path / 'Program Files' / 'ERPL'
    installation.mkdir(parents=True)
    executable = installation / binary.name
    shutil.copy2(binary, executable)
    profiles = tmp_path / 'SAP Profiles'
    profiles.mkdir()
    profile = profiles / 'development.yaml'
    profile.write_text('connection:\n  host: localhost\n  port: 50000\n  client: "001"\n'
                       '  auth: basic\n  user: DEVELOPER\n  password_env: ISSUE113_PASSWORD\n', encoding='utf-8')
    unrelated = tmp_path / 'unrelated'
    unrelated.mkdir()
    monkeypatch.setenv('ISSUE113_PASSWORD', 'ISSUE113_SECRET_MUST_NOT_BE_EMBEDDED')
    return binary, executable, profile, unrelated


def invoke(context, *args):
    binary, _, _, cwd = context
    env = {key: value for key, value in os.environ.items()
           if not key.startswith(('SAP_', 'ERPL_ADT_', 'SAPRFC_TRACE_'))}
    env['DATAZOO_DISABLE_TELEMETRY'] = '1'
    return subprocess.run([str(binary), 'setup', 'mcp', *map(str, args)],
                          cwd=cwd, env=env, capture_output=True, text=True, encoding='utf-8', timeout=20)


@pytest.mark.parametrize('client', ['claude-code', 'claude-desktop'])
def test_setup_emits_absolute_launch_spec_without_password(setup_context, client):
    _, executable, profile, unrelated = setup_context
    result = invoke(setup_context, '--client', client, '--executable', executable, '--profile', profile)
    assert result.returncode == 0, result.stdout + result.stderr
    document = json.loads(result.stdout)
    entry = document['mcpServers']['erpl-adt']
    assert entry['command'] == str(executable)
    assert entry['args'] == ['--config', str(profile), 'mcp']
    assert 'ISSUE113_SECRET_MUST_NOT_BE_EMBEDDED' not in result.stdout + result.stderr
    assert not (unrelated / '.mcp.json').exists()
    assert not (unrelated / '.adt.creds').exists()


def test_setup_preview_and_write_preserve_unrelated_entries(setup_context):
    _, executable, profile, unrelated = setup_context
    destination = unrelated / '.mcp.json'
    original = {'mcpServers': {'existing': {'command': '/existing/server', 'args': ['--keep']}},
                'customSetting': {'keep': True}}
    destination.write_text(json.dumps(original), encoding='utf-8')
    before = destination.read_bytes()
    flags = ['--client', 'claude-code', '--executable', executable, '--profile', profile,
             '--output', destination]
    preview = invoke(setup_context, *flags)
    assert preview.returncode == 0, preview.stdout + preview.stderr
    assert destination.read_bytes() == before
    selected = json.loads(preview.stdout)
    assert set(selected['mcpServers']) == {'erpl-adt'}
    written = invoke(setup_context, *flags, '--write')
    assert written.returncode == 0, written.stdout + written.stderr
    merged = json.loads(destination.read_text(encoding='utf-8'))
    assert merged['mcpServers']['existing'] == original['mcpServers']['existing']
    assert merged['customSetting'] == original['customSetting']
    assert merged['mcpServers']['erpl-adt'] == selected['mcpServers']['erpl-adt']


@pytest.mark.skipif(os.name == 'nt', reason='POSIX executable permission check')
def test_setup_rejects_nonexecutable_file(setup_context):
    _, executable, profile, _ = setup_context
    executable.chmod(0o600)
    result = invoke(setup_context, '--client', 'claude-code', '--executable', executable, '--profile', profile)
    assert result.returncode == 1
    assert 'executable' in result.stderr.lower()


@pytest.mark.skipif(os.name == 'nt', reason='POSIX byte filenames')
def test_setup_rejects_non_utf8_symlink_target(setup_context):
    _, executable, profile, _ = setup_context
    target = executable.parent / os.fsdecode(b'program-\xff')
    try:
        executable.rename(target)
    except OSError as error:
        import errno
        if error.errno == errno.EILSEQ:
            pytest.skip('Filesystem rejects non-UTF-8 filenames')
        raise
    executable.symlink_to(target)
    result = invoke(setup_context, '--client', 'claude-code', '--executable', executable, '--profile', profile)
    assert result.returncode == 1
    assert 'utf-8' in result.stderr.lower()


def test_setup_conflict_requires_explicit_replacement(setup_context):
    _, executable, profile, unrelated = setup_context
    output = unrelated / '.mcp.json'
    original = {'mcpServers': {'erpl-adt': {'command': '/previous/server'}, 'keep': {'command': '/keep'}}}
    output.write_text(json.dumps(original), encoding='utf-8')
    before = output.read_bytes()
    flags = ['--client', 'claude-code', '--executable', executable, '--profile', profile, '--output', output, '--write']
    result = invoke(setup_context, *flags)
    assert result.returncode == 1
    assert '--replace-server' in result.stderr
    assert output.read_bytes() == before
    replaced = invoke(setup_context, *flags, '--replace-server')
    assert replaced.returncode == 0, replaced.stderr
    assert json.loads(output.read_text(encoding='utf-8'))['mcpServers']['keep'] == original['mcpServers']['keep']


@pytest.mark.parametrize('contents', ['{broken', '[]', '{"mcpServers":null}'])
def test_setup_invalid_existing_config_is_unchanged(setup_context, contents):
    _, executable, profile, unrelated = setup_context
    output = unrelated / '.mcp.json'
    output.write_text(contents, encoding='utf-8')
    result = invoke(setup_context, '--client', 'claude-code', '--executable', executable,
                    '--profile', profile, '--output', output, '--write')
    assert result.returncode == 1
    assert output.read_text(encoding='utf-8') == contents
    assert not list(unrelated.glob('.erpl-mcp-*.tmp'))


@pytest.mark.parametrize('field', ['client_certificate', 'client_key', 'ca_certificate', 'snc_library'])
def test_setup_rejects_cwd_dependent_profile_paths(setup_context, field):
    _, executable, profile, unrelated = setup_context
    profile.write_text(profile.read_text(encoding='utf-8') + f'  {field}: ./local/provider.pem\n', encoding='utf-8')
    before = profile.read_bytes()
    output = unrelated / '.mcp.json'
    result = invoke(setup_context, '--client', 'claude-code', '--executable', executable,
                    '--profile', profile, '--output', output, '--write')
    assert result.returncode == 1
    assert field in result.stderr
    assert 'absolute' in result.stderr.lower()
    assert profile.read_bytes() == before
    assert not output.exists()


def test_setup_rejects_malformed_profile_without_echoing_secrets(setup_context):
    _, executable, profile, _ = setup_context
    profile.write_text('connection: [ISSUE113_SECRET_MUST_NOT_BE_EMBEDDED', encoding='utf-8')
    result = invoke(setup_context, '--client', 'claude-code', '--executable', executable, '--profile', profile)
    assert result.returncode == 1
    assert 'profile' in result.stderr.lower()
    assert 'ISSUE113_SECRET_MUST_NOT_BE_EMBEDDED' not in result.stdout + result.stderr


@pytest.mark.parametrize('client', ['claude-code', 'claude-desktop'])
@pytest.mark.parametrize('missing_password', [False, True])
def test_generated_launch_distinguishes_missing_credentials_from_offline_sap(setup_context, client, missing_password):
    _, executable, profile, unrelated = setup_context
    profile.write_text('connection:\n  host: 127.0.0.1\n  port: 1\n  client: "001"\n'
                       '  auth: basic\n  user: DEVELOPER\n  password_env: ISSUE113_PASSWORD\n', encoding='utf-8')
    generated = invoke(setup_context, '--client', client, '--executable', executable, '--profile', profile)
    assert generated.returncode == 0, generated.stderr
    entry = json.loads(generated.stdout)['mcpServers']['erpl-adt']
    env = {key: value for key, value in os.environ.items()
           if not key.startswith(('SAP_', 'ERPL_ADT_', 'SAPRFC_TRACE_'))}
    if missing_password:
        env.pop('ISSUE113_PASSWORD', None)
    env['DATAZOO_DISABLE_TELEMETRY'] = '1'
    home = unrelated / 'empty-home'
    home.mkdir()
    env.update(HOME=str(home), USERPROFILE=str(home))
    request = {'jsonrpc': '2.0', 'id': 1, 'method': 'initialize', 'params': {
        'protocolVersion': '2025-03-26', 'capabilities': {},
        'clientInfo': {'name': 'generated-config-acceptance', 'version': '1'}}}
    requests = [request, {'jsonrpc': '2.0', 'method': 'notifications/initialized'},
                {'jsonrpc': '2.0', 'id': 2, 'method': 'tools/call',
                 'params': {'name': 'adt_discover', 'arguments': {}}}]
    process = subprocess.run([entry['command'], *entry['args']], cwd=unrelated, env=env,
                             input=''.join(json.dumps(message) + '\n' for message in requests), capture_output=True,
                             text=True, encoding='utf-8', timeout=15)
    # A GUI client shows a server that exits at startup only as "failed"; the
    # missing variable must reach it as a tool error it can display (#134).
    assert process.returncode == 0, process.stderr
    messages = [json.loads(line) for line in process.stdout.splitlines()]
    response = next(message for message in messages if message.get('id') == 1)
    assert response['result']['protocolVersion'] == '2025-03-26'
    assert 'tools' in response['result']['capabilities']
    discovery = next(message for message in messages if message.get('id') == 2)
    assert discovery['result']['isError'] is True
    text = ' '.join(part.get('text', '') for part in discovery['result']['content'])
    if missing_password:
        assert 'ISSUE113_PASSWORD' in text
        assert 'setup mcp --named-profile' in text
    else:
        assert 'ISSUE113_PASSWORD' not in text
    assert 'ISSUE113_SECRET_MUST_NOT_BE_EMBEDDED' not in process.stdout + process.stderr
    assert not (unrelated / '.adt.creds').exists()
    assert not (home / '.adt.creds').exists()


def test_generated_launch_discovers_and_reads_real_sap(setup_context):
    """Opt in with a profile whose credentials/provider exist in this environment."""
    source = os.getenv('SAP_MCP_SETUP_TEST_CONFIG')
    if not source:
        pytest.skip('Set SAP_MCP_SETUP_TEST_CONFIG for real SAP acceptance')
    binary, executable, profile, unrelated = setup_context
    profile.write_bytes(Path(source).read_bytes())
    before = profile.read_bytes()
    generated = invoke(setup_context, '--client', 'claude-code', '--executable', executable, '--profile', profile)
    assert generated.returncode == 0, generated.stderr
    entry = json.loads(generated.stdout)['mcpServers']['erpl-adt']
    env = {key: value for key, value in os.environ.items()
           if not key.startswith(('SAP_', 'ERPL_ADT_', 'SAPRFC_TRACE_'))}
    # Preserve only credential variables explicitly named by the selected profile.
    import yaml
    connection = yaml.safe_load(before).get('connection', {})
    password_env = connection.get('password_env')
    if password_env and password_env in os.environ:
        env[password_env] = os.environ[password_env]
    home = unrelated / 'empty-live-home'
    home.mkdir()
    env.update(HOME=str(home), USERPROFILE=str(home), DATAZOO_DISABLE_TELEMETRY='1')
    messages = [
        {'jsonrpc': '2.0', 'id': 1, 'method': 'initialize', 'params': {
            'protocolVersion': '2025-03-26', 'capabilities': {},
            'clientInfo': {'name': 'setup-live-acceptance', 'version': '1'}}},
        {'jsonrpc': '2.0', 'method': 'notifications/initialized'},
        {'jsonrpc': '2.0', 'id': 2, 'method': 'tools/call',
         'params': {'name': 'adt_discover', 'arguments': {}}},
        {'jsonrpc': '2.0', 'id': 3, 'method': 'tools/call',
         'params': {'name': 'adt_read_object',
                    'arguments': {'uri': '/sap/bc/adt/oo/classes/cl_abap_random'}}},
    ]
    process = subprocess.run([entry['command'], *entry['args']], cwd=unrelated, env=env,
                             input=''.join(json.dumps(message) + '\n' for message in messages),
                             capture_output=True, text=True, encoding='utf-8', timeout=90)
    assert process.returncode == 0, process.stderr
    responses = {message['id']: message for line in process.stdout.splitlines()
                 if 'id' in (message := json.loads(line))}
    assert 'result' in responses[1]
    for response_id in (2, 3):
        assert 'error' not in responses[response_id], responses[response_id]
        assert not responses[response_id]['result'].get('isError'), responses[response_id]
    assert 'CL_ABAP_RANDOM' in json.dumps(responses[3]).upper()
    verified = subprocess.run([str(binary), 'setup', 'verify-mcp', '--executable', str(executable),
                               '--profile', str(profile), '--timeout', '30', '--json'],
                              cwd=unrelated, env=env, capture_output=True, text=True,
                              encoding='utf-8', timeout=35)
    assert verified.returncode == 0, verified.stdout + verified.stderr
    report = json.loads(verified.stdout)
    assert report['success'] is True
    assert [check['stage'] for check in report['checks']] == ['initialize', 'discovery', 'object_read']
    assert profile.read_bytes() == before
    assert not (home / '.adt.creds').exists()
    assert not (unrelated / '.adt.creds').exists()


def test_preview_and_write_do_not_print_existing_server_secrets(setup_context):
    _, executable, profile, unrelated = setup_context
    output = unrelated / '.mcp.json'
    secret = 'OTHER_SERVER_PRIVATE_TOKEN'
    existing = {'mcpServers': {'other': {'command': '/other', 'env': {'TOKEN': secret}}}}
    output.write_text(json.dumps(existing), encoding='utf-8')
    flags = ['--client', 'claude-code', '--executable', executable, '--profile', profile, '--output', output]
    for extra in ([], ['--write']):
        result = invoke(setup_context, *flags, *extra)
        assert result.returncode == 0, result.stderr
        assert secret not in result.stdout + result.stderr
    assert json.loads(output.read_text(encoding='utf-8'))['mcpServers']['other'] == existing['mcpServers']['other']


@pytest.mark.skipif(os.name == 'nt', reason='Creating symlinks requires Windows privilege')
def test_setup_preserves_stable_executable_symlink(setup_context):
    _, executable, profile, unrelated = setup_context
    stable = unrelated / 'erpl-adt-current'
    stable.symlink_to(executable)
    result = invoke(setup_context, '--client', 'claude-code', '--executable', stable, '--profile', profile)
    assert result.returncode == 0, result.stderr
    assert json.loads(result.stdout)['mcpServers']['erpl-adt']['command'] == str(stable)


def test_replacement_preserves_selected_server_extra_settings(setup_context):
    _, executable, profile, unrelated = setup_context
    output = unrelated / '.mcp.json'
    output.write_text(json.dumps({'mcpServers': {'erpl-adt': {
        'command': '/old', 'env': {'EXISTING_SECRET': 'RETAIN_BUT_DO_NOT_PRINT'}, 'custom': True}}}), encoding='utf-8')
    result = invoke(setup_context, '--client', 'claude-code', '--executable', executable, '--profile', profile,
                    '--output', output, '--write', '--replace-server')
    assert result.returncode == 0, result.stderr
    entry = json.loads(output.read_text(encoding='utf-8'))['mcpServers']['erpl-adt']
    assert entry['env'] == {'EXISTING_SECRET': 'RETAIN_BUT_DO_NOT_PRINT'}
    assert entry['custom'] is True
    assert entry['command'] == str(executable)
    assert 'RETAIN_BUT_DO_NOT_PRINT' not in result.stdout + result.stderr


def test_repeated_setup_preserves_order_and_extra_fields(setup_context):
    _, executable, profile, unrelated = setup_context
    output = unrelated / '.mcp.json'
    existing = {'zSetting': True, 'mcpServers': {
        'zServer': {'command': '/z'},
        'erpl-adt': {'command': str(executable), 'args': ['--config', str(profile), 'mcp'],
                     'type': 'stdio', 'env': {'KEEP': 'local'}},
        'aServer': {'command': '/a'}}, 'aSetting': False}
    output.write_text(json.dumps(existing, indent=2) + '\n', encoding='utf-8')
    flags = ['--client', 'claude-code', '--executable', executable, '--profile', profile,
             '--output', output, '--write']
    result = invoke(setup_context, *flags)
    assert result.returncode == 0, result.stderr
    after = json.loads(output.read_text(encoding='utf-8'))
    assert list(after) == list(existing)
    assert list(after['mcpServers']) == list(existing['mcpServers'])
    assert after == existing
    before_repeat = output.read_bytes()
    assert invoke(setup_context, *flags).returncode == 0
    assert output.read_bytes() == before_repeat


def test_verify_mcp_reports_initialized_but_unavailable_sap(setup_context):
    binary, executable, profile, unrelated = setup_context
    env = {key: value for key, value in os.environ.items()
           if not key.startswith(('SAP_', 'ERPL_ADT_', 'SAPRFC_TRACE_'))}
    env['DATAZOO_DISABLE_TELEMETRY'] = '1'
    profile.write_text('connection:\n  host: 127.0.0.1\n  port: 1\n  client: "001"\n'
                       '  auth: basic\n  user: DEVELOPER\n  password_env: ISSUE113_PASSWORD\n', encoding='utf-8')
    result = subprocess.run([str(binary), 'setup', 'verify-mcp', '--executable', str(executable),
                             '--profile', str(profile), '--timeout', '3', '--json'],
                            cwd=unrelated, env=env, capture_output=True, text=True, encoding='utf-8', timeout=10)
    assert result.returncode == 1
    report = json.loads(result.stdout)
    assert report['success'] is False
    assert report['checks'][0]['stage'] == 'initialize'
    assert report['checks'][0]['passed'] is True
    assert report['checks'][1]['stage'] == 'discovery'
    assert report['checks'][1]['passed'] is False
    assert 'ISSUE113_SECRET_MUST_NOT_BE_EMBEDDED' not in result.stdout + result.stderr


def test_replacing_http_server_discards_transport_credentials(setup_context):
    _, executable, profile, unrelated = setup_context
    output = unrelated / '.mcp.json'
    output.write_text(json.dumps({'mcpServers': {'erpl-adt': {
        'type': 'http', 'url': 'https://old.example/mcp',
        'headers': {'Authorization': 'Bearer STALE_SECRET'}, 'env': {'KEEP': 'value'}}}}), encoding='utf-8')
    result = invoke(setup_context, '--client', 'claude-code', '--executable', executable,
                    '--profile', profile, '--output', output, '--write', '--replace-server')
    assert result.returncode == 0, result.stderr
    entry = json.loads(output.read_text(encoding='utf-8'))['mcpServers']['erpl-adt']
    assert 'url' not in entry
    assert 'headers' not in entry
    assert entry['env'] == {'KEEP': 'value'}
    assert 'STALE_SECRET' not in result.stdout + result.stderr


@pytest.mark.parametrize('mode', ['closed', 'closed_stdin', 'malformed', 'stderr', 'oversized', 'silent'])
def test_verifier_bounds_and_sanitizes_unresponsive_peers(setup_context, mode):
    import time
    binary, _, profile, unrelated = setup_context
    peer = binary.parent / 'test' / ('erpl_adt_probe_peer.exe' if os.name == 'nt' else 'erpl_adt_probe_peer')
    assert peer.is_file(), 'Build target erpl_adt_probe_peer for verifier acceptance'
    profile.write_text('# ' + mode + '\nconnection:\n  host: localhost\n', encoding='utf-8')
    # The bound below is the verifier's, not the OS's: macOS scans a freshly
    # built unsigned binary on its first launch (seconds on x86 runners), so
    # launch the peer once before timing. Without arguments it exits at once.
    subprocess.run([str(peer)], capture_output=True, timeout=60)
    start = time.monotonic()
    result = subprocess.run([str(binary), 'setup', 'verify-mcp', '--executable', str(peer),
                             '--profile', str(profile), '--timeout', '1', '--json'],
                            cwd=unrelated, capture_output=True, text=True, encoding='utf-8', timeout=8)
    assert time.monotonic() - start < 5
    assert result.returncode == 1
    report = json.loads(result.stdout)
    assert report['success'] is False
    assert report['checks'][0]['passed'] is False
    assert 'PRIVATE_TOKEN' not in result.stdout + result.stderr
    assert len(result.stdout + result.stderr) < 4096
    if mode == 'silent':
        assert 'timed out' in report['checks'][0]['message']
        assert report['checks'][0]['failure'] == 'timeout'
    elif mode in ('closed', 'closed_stdin'):
        assert 'stopped' in report['checks'][0]['message']
        assert report['checks'][0]['failure'] == 'closed'
    else:
        assert 'protocol response' in report['checks'][0]['message']
    pid = int(Path(str(profile) + '.pid').read_text(encoding='utf-8'))
    if os.name == 'nt':
        import ctypes
        from ctypes import wintypes
        kernel = ctypes.WinDLL('kernel32', use_last_error=True)
        kernel.OpenProcess.argtypes = [wintypes.DWORD, wintypes.BOOL, wintypes.DWORD]
        kernel.OpenProcess.restype = wintypes.HANDLE
        kernel.GetExitCodeProcess.argtypes = [wintypes.HANDLE, ctypes.POINTER(wintypes.DWORD)]
        kernel.CloseHandle.argtypes = [wintypes.HANDLE]
        handle = kernel.OpenProcess(0x1000, False, pid)
        if handle:
            try:
                status = wintypes.DWORD()
                assert kernel.GetExitCodeProcess(handle, ctypes.byref(status))
                assert status.value != 259, 'Probe child is still running'
            finally:
                kernel.CloseHandle(handle)
        else:
            assert ctypes.get_last_error() == 87, 'Cannot establish child exit status'
    else:
        with pytest.raises(ProcessLookupError):
            os.kill(pid, 0)


def test_verifier_rejects_profile_paths_dependent_on_working_directory(setup_context):
    binary, executable, profile, unrelated = setup_context
    profile.write_text(profile.read_text(encoding='utf-8') + '  ca_certificate: ./local-ca.pem\n', encoding='utf-8')
    result = subprocess.run([str(binary), 'setup', 'verify-mcp', '--executable', str(executable),
                             '--profile', str(profile), '--json'], cwd=unrelated,
                            capture_output=True, text=True, encoding='utf-8', timeout=10)
    assert result.returncode == 1
    assert 'absolute' in result.stderr
    assert 'ca_certificate' in result.stderr
    assert not result.stdout.strip()


def test_setup_generation_does_not_require_password_environment(setup_context, monkeypatch):
    _, executable, profile, _ = setup_context
    monkeypatch.delenv('ISSUE113_PASSWORD')
    result = invoke(setup_context, '--client', 'claude-code', '--executable', executable, '--profile', profile)
    assert result.returncode == 0, result.stderr
    assert json.loads(result.stdout)['mcpServers']['erpl-adt']['args'] == ['--config', str(profile), 'mcp']


def test_setup_rejects_relative_top_level_log_file(setup_context):
    _, executable, profile, _ = setup_context
    profile.write_text(profile.read_text(encoding='utf-8') + 'log_file: ./trace.log\n', encoding='utf-8')
    result = invoke(setup_context, '--client', 'claude-code', '--executable', executable, '--profile', profile)
    assert result.returncode == 1
    assert 'absolute log_file' in result.stderr


# --- #134: clients that do not pass the terminal's environment on -----------

def run_cli(context, *args, extra_env=None, home=None):
    binary, _, _, cwd = context
    env = {key: value for key, value in os.environ.items()
           if not key.startswith(('SAP_', 'ERPL_ADT_', 'SAPRFC_TRACE_', 'CODEX_HOME'))}
    env['DATAZOO_DISABLE_TELEMETRY'] = '1'
    if home is not None:
        env.update(HOME=str(home), USERPROFILE=str(home), APPDATA=str(home / 'AppData' / 'Roaming'))
    env.update(extra_env or {})
    return subprocess.run([str(binary), *map(str, args)], cwd=cwd, env=env, capture_output=True,
                          text=True, encoding='utf-8', timeout=30)


@pytest.fixture
def named_profile(setup_context, tmp_path):
    """A named profile DEV in an isolated store, its password in ISSUE113_PASSWORD."""
    _, _, profile, _ = setup_context
    store = {'ERPL_ADT_PROFILE_STORE': str(tmp_path / 'store' / 'profiles.json')}
    (tmp_path / 'store').mkdir()
    imported = run_cli(setup_context, 'profile', 'import', profile, '--name', 'DEV', extra_env=store)
    assert imported.returncode == 0, imported.stdout + imported.stderr
    return store


@pytest.mark.parametrize('client', ['claude-code', 'claude-desktop', 'agy'])
def test_setup_launches_a_named_profile(setup_context, named_profile, client):
    _, executable, _, _ = setup_context
    result = run_cli(setup_context, 'setup', 'mcp', '--client', client, '--executable', executable,
                     '--named-profile', 'DEV', extra_env=named_profile)
    assert result.returncode == 0, result.stderr
    entry = json.loads(result.stdout)['mcpServers']['erpl-adt']
    assert entry['command'] == str(executable)
    assert entry['args'] == ['--profile', 'DEV', 'mcp']
    assert 'ISSUE113_SECRET_MUST_NOT_BE_EMBEDDED' not in result.stdout + result.stderr


def test_setup_refuses_an_unknown_named_profile_and_two_routes(setup_context, named_profile):
    _, executable, profile, _ = setup_context
    unknown = run_cli(setup_context, 'setup', 'mcp', '--client', 'agy', '--executable', executable,
                      '--named-profile', 'NOPE', extra_env=named_profile)
    assert unknown.returncode == 1
    assert 'Named profile NOPE' in unknown.stderr
    both = run_cli(setup_context, 'setup', 'mcp', '--client', 'agy', '--executable', executable,
                   '--named-profile', 'DEV', '--profile', profile, extra_env=named_profile)
    assert both.returncode == 1
    assert '--named-profile' in both.stderr


def test_setup_codex_names_the_variables_it_must_pass_on(setup_context, named_profile):
    tomllib = pytest.importorskip('tomllib')  # Python 3.11+
    _, executable, profile, _ = setup_context
    yaml_route = run_cli(setup_context, 'setup', 'mcp', '--client', 'codex', '--executable', executable,
                         '--profile', profile)
    assert yaml_route.returncode == 0, yaml_route.stderr
    server = tomllib.loads(yaml_route.stdout)['mcp_servers']['erpl-adt']
    assert server == {'command': str(executable), 'args': ['--config', str(profile), 'mcp'],
                      'env_vars': ['ISSUE113_PASSWORD']}
    named_route = run_cli(setup_context, 'setup', 'mcp', '--client', 'codex', '--executable', executable,
                          '--named-profile', 'DEV', extra_env=named_profile)
    assert named_route.returncode == 0, named_route.stderr
    server = tomllib.loads(named_route.stdout)['mcp_servers']['erpl-adt']
    assert server['args'] == ['--profile', 'DEV', 'mcp']
    # An imported (not enrolled) profile still reads ISSUE113_PASSWORD: Codex must get it.
    assert server['env_vars'][:1] == ['ISSUE113_PASSWORD']
    assert 'ERPL_ADT_PROFILE_STORE' in server['env_vars']
    assert 'profile enroll' in named_route.stderr
    assert 'ISSUE113_SECRET_MUST_NOT_BE_EMBEDDED' not in yaml_route.stdout + named_route.stdout


def test_setup_codex_appends_to_its_config_and_never_overwrites(setup_context, tmp_path):
    tomllib = pytest.importorskip('tomllib')  # Python 3.11+
    _, executable, profile, _ = setup_context
    codex_home = tmp_path / 'codex-home'
    codex_home.mkdir()
    config = codex_home / 'config.toml'
    config.write_text('model = "o3"\n\n[mcp_servers.other]\ncommand = "/bin/other"\n', encoding='utf-8')
    flags = ['setup', 'mcp', '--client', 'codex', '--executable', executable, '--profile', profile, '--write']
    written = run_cli(setup_context, *flags, extra_env={'CODEX_HOME': str(codex_home)})
    assert written.returncode == 0, written.stderr
    assert 'Restart Codex' in written.stderr
    document = tomllib.loads(config.read_text(encoding='utf-8'))
    assert document['model'] == 'o3'
    assert document['mcp_servers']['other'] == {'command': '/bin/other'}
    assert document['mcp_servers']['erpl-adt']['args'] == ['--config', str(profile), 'mcp']
    before = config.read_bytes()
    again = run_cli(setup_context, *flags, extra_env={'CODEX_HOME': str(codex_home)})
    assert again.returncode == 1
    assert 'already has an MCP server' in again.stderr
    assert config.read_bytes() == before


def test_setup_writes_the_default_file_of_agy(setup_context, tmp_path):
    _, executable, profile, _ = setup_context
    home = tmp_path / 'agy-home'
    flags = ['setup', 'mcp', '--client', 'agy', '--executable', executable, '--profile', profile, '--write']
    missing = run_cli(setup_context, *flags, home=home)
    assert missing.returncode == 1
    assert 'installed' in missing.stderr
    (home / '.gemini' / 'config').mkdir(parents=True)
    written = run_cli(setup_context, *flags, home=home)
    assert written.returncode == 0, written.stderr
    document = json.loads((home / '.gemini' / 'config' / 'mcp_config.json').read_text(encoding='utf-8'))
    assert document['mcpServers']['erpl-adt']['args'] == ['--config', str(profile), 'mcp']


@pytest.mark.skipif(os.name == 'nt' or os.uname().sysname == 'Darwin', reason='Claude Desktop has a default file there')
def test_setup_claude_desktop_needs_output_where_it_has_no_default(setup_context, tmp_path):
    _, executable, profile, _ = setup_context
    result = run_cli(setup_context, 'setup', 'mcp', '--client', 'claude-desktop', '--executable', executable,
                     '--profile', profile, '--write', home=tmp_path / 'desktop-home')
    assert result.returncode == 1
    assert '--output' in result.stderr


def offline_profile(profile):
    profile.write_text('connection:\n  host: 127.0.0.1\n  port: 1\n  client: "001"\n'
                       '  auth: basic\n  user: DEVELOPER\n  password_env: ISSUE113_PASSWORD\n', encoding='utf-8')


def test_verify_mcp_names_terminal_variables_a_client_would_not_pass_on(setup_context):
    _, executable, profile, _ = setup_context
    offline_profile(profile)
    result = run_cli(setup_context, 'setup', 'verify-mcp', '--executable', executable, '--profile', profile,
                     '--timeout', '3', '--json', extra_env={'SAP_LANGUAGE': 'EN'})
    report = json.loads(result.stdout)
    assert report['clean_environment'] is False
    assert report['terminal_variables'] == ['ISSUE113_PASSWORD', 'SAP_LANGUAGE']
    assert '--clean-env' in report['warning']
    assert 'ISSUE113_SECRET_MUST_NOT_BE_EMBEDDED' not in result.stdout + result.stderr


def test_verify_mcp_clean_env_shows_what_a_desktop_client_sees(setup_context):
    _, executable, profile, _ = setup_context
    offline_profile(profile)
    clean = run_cli(setup_context, 'setup', 'verify-mcp', '--executable', executable, '--profile', profile,
                    '--timeout', '3', '--json', '--clean-env')
    report = json.loads(clean.stdout)
    assert clean.returncode == 1
    assert report['clean_environment'] is True
    assert report['terminal_variables'] == []
    assert report['checks'][0]['passed'] is True
    assert report['checks'][1]['failure'] == 'credential'
    assert '--named-profile' in report['checks'][1]['message']
    passed = run_cli(setup_context, 'setup', 'verify-mcp', '--executable', executable, '--profile', profile,
                     '--timeout', '3', '--json', '--clean-env', '--pass-env', 'ISSUE113_PASSWORD')
    assert json.loads(passed.stdout)['checks'][1]['failure'] == 'sap'


def test_setup_refuses_a_terminal_password_that_hides_the_profile(setup_context, named_profile):
    _, executable, _, _ = setup_context
    result = run_cli(setup_context, 'setup', 'mcp', '--client', 'codex', '--executable', executable,
                     '--named-profile', 'DEV', extra_env={**named_profile, 'SAP_PASSWORD': 'ISSUE113_SECRET_MUST_NOT_BE_EMBEDDED'})
    assert result.returncode == 1
    assert 'SAP_PASSWORD' in result.stderr and 'unset it' in result.stderr
    assert 'ISSUE113_SECRET_MUST_NOT_BE_EMBEDDED' not in result.stdout + result.stderr


def test_setup_points_a_profile_name_to_named_profile(setup_context):
    _, executable, _, _ = setup_context
    result = run_cli(setup_context, 'setup', 'mcp', '--client', 'agy', '--executable', executable, '--profile', 'DEV')
    assert result.returncode == 1
    assert '--named-profile DEV' in result.stderr


def test_verify_mcp_refuses_pass_env_without_clean_env(setup_context):
    _, executable, profile, _ = setup_context
    result = run_cli(setup_context, 'setup', 'verify-mcp', '--executable', executable, '--profile', profile,
                     '--pass-env', 'ISSUE113_PASSWORD')
    assert result.returncode == 1
    assert '--clean-env' in result.stderr


def test_setup_codex_preview_reports_a_conflict(setup_context, tmp_path):
    _, executable, profile, _ = setup_context
    codex_home = tmp_path / 'codex-conflict'
    codex_home.mkdir()
    (codex_home / 'config.toml').write_text("[ mcp_servers.'erpl-adt' ]\ncommand = '/old'\n", encoding='utf-8')
    result = run_cli(setup_context, 'setup', 'mcp', '--client', 'codex', '--executable', executable,
                     '--profile', profile, '--output', codex_home / 'config.toml')
    assert result.returncode == 1
    assert 'already has an MCP server' in result.stderr


def test_mcp_still_exits_on_a_configuration_error_with_a_credential(setup_context, named_profile):
    """Only a credential that can change while the server runs is deferred (crew review)."""
    binary, _, _, unrelated = setup_context
    env = {key: value for key, value in os.environ.items() if not key.startswith(('SAP_', 'ERPL_ADT_'))}
    env.update(named_profile, DATAZOO_DISABLE_TELEMETRY='1')
    env.pop('ISSUE113_PASSWORD', None)
    process = subprocess.run([str(binary), '--profile', 'DEV', '--host', 'other.example', 'mcp'],
                             cwd=unrelated, env=env, input='', capture_output=True, text=True,
                             encoding='utf-8', timeout=15)
    assert process.returncode != 0
    assert 'cannot be reused' in process.stderr
    assert not process.stdout.strip()


def test_setup_accepts_a_catalog_that_is_not_synced_yet(setup_context):
    _, executable, _, unrelated = setup_context
    result = invoke(setup_context, '--client', 'claude-code', '--executable', executable,
                    '--catalog-db', 'later.duckdb')
    assert result.returncode == 0, result.stdout + result.stderr
    args = json.loads(result.stdout)['mcpServers']['erpl-adt']['args']
    assert args == ['mcp', '--catalog-db', str(unrelated / 'later.duckdb'), '--tools', 'catalog']
    assert not (unrelated / 'later.duckdb').exists()


def test_setup_rejects_a_directory_as_catalog(setup_context):
    _, executable, _, unrelated = setup_context
    result = invoke(setup_context, '--client', 'claude-code', '--executable', executable,
                    '--catalog-db', unrelated)
    assert result.returncode != 0
    assert 'catalog-db' in result.stdout + result.stderr
