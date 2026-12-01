"""Proxy configuration through actual CLI processes; no SAP or proxy sockets."""
import json
import pytest
from test_59_profiles import profiles_context  # noqa: F401


def config(tmp_path, extra):
    path = tmp_path / 'proxy.yaml'
    path.write_text('connection:\n  host: sap.example.test\n  https: true\n  port: 443\n  user: TEST\n' + extra)
    return path


def test_proxy_profile_roundtrip(profiles_context, tmp_path):
    invoke, _, _ = profiles_context
    path = config(tmp_path, '  proxy_mode: explicit\n  proxy_url: http://proxy.example.test:8080\n  proxy_bypass: localhost,.internal.test\n  proxy_user: bob\n  proxy_password_env: CORP_PROXY_PASSWORD\n')
    imported = invoke('profile', 'import', path, '--name', 'PROXY')
    assert imported.returncode == 0, imported.stdout + imported.stderr
    result = invoke('profile', 'effective', '--profile', 'PROXY', '--json')
    assert result.returncode == 0, result.stdout + result.stderr
    data = json.loads(result.stdout)
    assert data['connection']['proxy_mode'] == 'explicit'
    assert data['connection']['proxy_url'] == 'http://proxy.example.test:8080'
    assert data['connection']['proxy_password_env'] == 'CORP_PROXY_PASSWORD'
    assert data['sources']['proxy_mode'] == 'profile:PROXY'
    direct = invoke('profile', 'effective', '--profile', 'PROXY', '--proxy-mode', 'direct', '--json')
    assert direct.returncode == 0, direct.stdout + direct.stderr
    direct_data = json.loads(direct.stdout)['connection']
    assert direct_data['proxy_mode'] == 'direct'
    assert 'proxy_url' not in direct_data and 'proxy_password_env' not in direct_data


@pytest.mark.parametrize('extra', [
    '  proxy_mode: explicit\n',
    '  proxy_url: http://proxy.example.test:8080\n',
    '  proxy_mode: direct\n  proxy_url: http://proxy.example.test:8080\n',
    '  proxy_mode: explicit\n  proxy_url: http://user:secret@proxy.example.test:8080\n',
    '  proxy_mode: explicit\n  proxy_url: http://proxy.example.test:8080\n  proxy_user: bob\n',
])
def test_invalid_proxy_config_is_rejected(profiles_context, tmp_path, extra):
    invoke, _, _ = profiles_context
    result = invoke('profile', 'effective', '--config', config(tmp_path, extra), '--json')
    assert result.returncode != 0, result.stdout
    assert 'secret' not in result.stdout + result.stderr


def test_proxy_flag_requires_value(profiles_context):
    invoke, _, _ = profiles_context
    result = invoke('profile', 'effective', '--proxy-mode', '--json')
    assert result.returncode != 0, result.stdout


@pytest.mark.parametrize('mode', ['system', 'pac'])
def test_discovered_proxy_cannot_receive_configured_credentials(profiles_context, tmp_path, mode):
    invoke, home, _ = profiles_context
    extra = f'  proxy_mode: {mode}\n  proxy_user: bob\n  proxy_password_env: CORP_PROXY_PASSWORD\n'
    if mode == 'pac':
        extra += '  proxy_pac_url: https://configuration.example.test/proxy.pac\n'
    path = config(tmp_path, extra)
    secret = 'PROXY117_DISCOVERED_ROUTE_SECRET'
    for arguments in [
        ('profile', 'effective', '--config', path, '--json'),
        ('profile', 'import', path, '--name', 'UNSAFE'),
    ]:
        result = invoke(*arguments, extra_env={'CORP_PROXY_PASSWORD': secret})
        assert result.returncode != 0, result.stdout
        assert secret not in result.stdout + result.stderr
    assert not (home / 'profiles.json').exists()


def test_proxy_environment_is_explicit_and_atomic(profiles_context, tmp_path):
    invoke, _, _ = profiles_context
    path = config(tmp_path, '  proxy_mode: explicit\n  proxy_url: http://old.example.test:8080\n  proxy_user: olduser\n  proxy_password_env: OLD_PROXY_PASSWORD\n')
    result = invoke('profile', 'effective', '--config', path, '--json', extra_env={
        'ERPL_ADT_PROXY_MODE': 'explicit', 'ERPL_ADT_PROXY_URL': 'http://new.example.test:3128'})
    assert result.returncode == 0, result.stdout + result.stderr
    data = json.loads(result.stdout)
    assert data['connection']['proxy_url'] == 'http://new.example.test:3128'
    assert 'proxy_user' not in data['connection']
    assert data['sources']['proxy_url'] == 'environment:ERPL_ADT_PROXY_URL'
    incomplete = invoke('profile', 'effective', '--config', path, '--proxy-url', 'http://new.example.test:3128', '--json')
    assert incomplete.returncode != 0, incomplete.stdout


def test_generic_proxy_environment_does_not_change_default(profiles_context):
    invoke, _, _ = profiles_context
    result = invoke('profile', 'effective', '--json', extra_env={'HTTP_PROXY': 'http://example.test:9999', 'HTTPS_PROXY': 'http://example.test:9999'})
    assert result.returncode == 0, result.stdout + result.stderr
    assert json.loads(result.stdout)['connection']['proxy_mode'] == 'direct'


def test_proxy_rejects_plain_http_unless_bypassed(profiles_context, tmp_path):
    invoke, _, _ = profiles_context
    path = config(tmp_path, '  proxy_mode: explicit\n  proxy_url: http://proxy.example.test:8080\n')
    rejected = invoke('profile', 'effective', '--config', path, '--https=false', '--json')
    assert rejected.returncode != 0, rejected.stdout
    path = config(tmp_path, '  proxy_mode: explicit\n  proxy_url: http://proxy.example.test:8080\n  proxy_bypass: .example.test\n')
    accepted = invoke('profile', 'effective', '--config', path, '--https=false', '--json')
    assert accepted.returncode == 0, accepted.stdout + accepted.stderr


def test_legacy_login_does_not_drop_proxy(profiles_context):
    invoke, _, directory = profiles_context
    result = invoke('login', '--host', 'sap.example.test', '--user', 'TEST', '--password', 'placeholder', '--proxy-mode', 'explicit', '--proxy-url', 'http://proxy.example.test:8080')
    assert result.returncode != 0, result.stdout
    assert 'profile' in result.stderr.lower()
    assert not (directory / '.adt.creds').exists()


def test_proxy_credentials_are_references_only(profiles_context, tmp_path):
    invoke, home, _ = profiles_context
    path = config(tmp_path, '  proxy_mode: explicit\n  proxy_url: http://proxy.example.test:8080\n  proxy_user: bob\n  proxy_password_env: CORP_PROXY_PASSWORD\n')
    secret = 'PROXY117_PRIVATE_MUST_NOT_APPEAR'
    imported = invoke('profile', 'import', path, '--name', 'SECRET', extra_env={'CORP_PROXY_PASSWORD': secret})
    assert imported.returncode == 0, imported.stdout + imported.stderr
    result = invoke('profile', 'effective', '--profile', 'SECRET', '--json', extra_env={'CORP_PROXY_PASSWORD': secret})
    assert result.returncode == 0, result.stdout + result.stderr
    assert secret not in result.stdout + result.stderr + (home / 'profiles.json').read_text()
    absent = invoke('profile', 'effective', '--profile', 'SECRET', '--json')
    assert absent.returncode == 0, absent.stdout + absent.stderr
    assert json.loads(absent.stdout)['connection']['proxy_password_env'] == 'CORP_PROXY_PASSWORD'


def test_proxy_bypass_accepts_spaces_around_comma_entries(profiles_context, tmp_path):
    invoke, _, _ = profiles_context
    path = config(tmp_path, '  proxy_mode: explicit\n  proxy_url: http://proxy.example.test:8080\n  proxy_bypass: " localhost, .example.test , 127.0.0.1 "\n')
    result = invoke('profile', 'effective', '--config', path, '--json')
    assert result.returncode == 0, result.stdout + result.stderr
    assert json.loads(result.stdout)['connection']['proxy_bypass'] == 'localhost,.example.test,127.0.0.1'


@pytest.mark.parametrize('source', ['flag', 'environment'])
def test_partial_proxy_override_explains_complete_group(profiles_context, tmp_path, source):
    invoke, _, _ = profiles_context
    path = config(tmp_path, '  proxy_mode: explicit\n  proxy_url: http://old.example.test:8080\n')
    args = ['discover', 'services', '--config', path, '--json']
    env = {}
    if source == 'flag':
        args += ['--proxy-url', 'http://new.example.test:3128']
    else:
        env = {'ERPL_ADT_PROXY_URL': 'http://new.example.test:3128'}
    result = invoke(*args, extra_env=env)
    assert result.returncode != 0
    output = result.stdout + result.stderr
    assert 'complete proxy configuration' in output.lower(), output
    assert 'proxy_mode' in output or '--proxy-mode' in output
    assert 'new.example.test' not in output


@pytest.mark.parametrize('status', [407, 403])
def test_doctor_classifies_proxy_rejection_before_sap_authentication(profiles_context, tmp_path, status):
    from proxy_peer import connect_proxy
    invoke, _, _ = profiles_context
    with connect_proxy(status=status) as (port, requests):
        path = config(tmp_path, f'  proxy_mode: explicit\n  proxy_url: http://127.0.0.1:{port}\n')
        result = invoke('doctor', '--config', path, '--host', '127.0.0.1', '--port', '1', '--password-env', 'PROFILE_TEST_PASSWORD', '--json')
        assert result.returncode != 0
        assert requests, result.stdout + result.stderr
        report = json.loads(result.stdout)
        failures = [item for item in report['checks'] if item['status'] == 'failed']
        assert failures[0]['stage'] == 'proxy', report
        assert 'SAP client and credentials' not in result.stdout
        assert 'ADT service activation and authorization' not in result.stdout


def test_active_proxy_requires_verified_tls_but_bypassed_http_is_allowed(profiles_context, tmp_path):
    invoke, _, _ = profiles_context
    path = config(tmp_path, '  proxy_mode: explicit\n  proxy_url: http://proxy.example.test:8080\n')
    result = invoke('discover', 'services', '--config', path, '--insecure', '--json')
    assert result.returncode != 0
    assert 'CA' in result.stdout + result.stderr
    assert 'verification' in result.stdout + result.stderr
    path = config(tmp_path, '  proxy_mode: explicit\n  proxy_url: http://proxy.example.test:8080\n  proxy_bypass: sap.example.test\n')
    bypass = invoke('profile', 'effective', '--config', path, '--insecure', '--https=false', '--json')
    assert bypass.returncode == 0, bypass.stdout + bypass.stderr
