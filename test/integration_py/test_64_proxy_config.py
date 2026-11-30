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


def test_proxy_environment_is_explicit_and_atomic(profiles_context, tmp_path):
    invoke, _, _ = profiles_context
    path = config(tmp_path, '  proxy_mode: explicit\n  proxy_url: http://old.example.test:8080\n  proxy_user: olduser\n  proxy_password_env: OLD_PASSWORD\n')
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
