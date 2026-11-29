"""Opt-in SAP acceptance for destination-scoped abapGit deployment records."""
import json
import os
from pathlib import Path
import re
import subprocess
import uuid

import pytest


def test_live_named_profile_deploy_records_use_the_selected_destination(tmp_path):
    source_name = os.getenv('SAP_PROFILE_DEPLOY_TEST_CONFIG')
    if not source_name:
        pytest.skip('Set SAP_PROFILE_DEPLOY_TEST_CONFIG for disposable SAP deployment acceptance')
    import yaml
    source = Path(source_name).resolve()
    configuration = yaml.safe_load(source.read_text())['connection']
    assert 'password' not in configuration, 'Use password_env or SSO for live acceptance'
    env = {key: value for key, value in os.environ.items()
           if not key.startswith(('SAP_', 'ERPL_ADT_', 'SAPRFC_TRACE_'))}
    env.update(ERPL_ADT_PROFILE_STORE=str(tmp_path / 'profiles.json'), DATAZOO_DISABLE_TELEMETRY='1')
    if variable := configuration.get('password_env'):
        env[variable] = os.environ[variable]
    binary = Path(__file__).parents[2] / 'build' / ('erpl-adt.exe' if os.name == 'nt' else 'erpl-adt')
    def invoke(*arguments, allowed=(0,)):
        result = subprocess.run([str(binary), *map(str, arguments), '--json'], cwd=tmp_path,
                                env=env, capture_output=True, text=True, encoding='utf-8', timeout=180)
        assert result.returncode in allowed, 'Profile deployment acceptance command failed: ' + ' '.join(map(str, arguments[:2]))
        return json.loads(result.stdout) if result.returncode == 0 else None

    invoke('profile', 'import', source, '--name', 'LIVE')
    # The selected profile must also own the deployment record namespace.
    (tmp_path / '.adt.creds').write_text(json.dumps({'host': 'legacy.invalid', 'port': 50001, 'client': '999'}))
    selected = invoke('--profile', 'LIVE', 'profile', 'effective')['connection']
    assert selected['host'] in ('localhost', '127.0.0.1', '::1'), 'This mutating acceptance requires local disposable SAP'
    system = f"{selected['host']}:{selected['port']}/{selected['client']}"
    segment = re.sub(r'[^A-Za-z0-9._#-]', '_', system.replace('/', '#'))
    subprocess.run(['git', 'init', '-q', str(tmp_path)], check=True, capture_output=True)
    name = 'ZERPL_P114_' + uuid.uuid4().hex[:12].upper()
    fixture = Path(__file__).parent / 'fixtures/abapgit/erpl_fixture/src/zerpl_fx_d_status.doma.xml'
    target = tmp_path / (name.lower() + '.doma.xml')
    target.write_text(fixture.read_text(encoding='utf-8-sig').replace('ZERPL_FX_D_STATUS', name), encoding='utf-8')
    created = False
    try:
        report = invoke('--profile', 'LIVE', 'abapgit', 'deploy', target, '--package', '$TMP')
        created = any(entry['name'] == name and entry['action'] == 'created' for entry in report['objects'])
        assert created
        records = tmp_path / '.git/erpl-adt/deployed'
        expected = records / segment / 'DOMA' / name / target.name
        assert expected.is_file(), 'Deployment record used a different destination than the SAP session'
        assert not (records / 'legacy.invalid_50001#999').exists()
    finally:
        cleanup = invoke('--profile', 'LIVE', 'abapgit', 'delete', target, '--package', '$TMP', '--force',
                         allowed=(0,) if created else (0, 2))
        if created:
            assert any(entry['name'] == name and entry['action'] == 'deleted' for entry in cleanup['objects']), \
                'The temporary SAP domain was not deleted'


def test_live_profiles_select_actual_server_identity_through_cli_and_mcp(tmp_path):
    source_name = os.getenv('SAP_PROFILE_DEPLOY_TEST_CONFIG')
    if not source_name:
        pytest.skip('Set SAP_PROFILE_DEPLOY_TEST_CONFIG for disposable SAP identity acceptance')
    import yaml
    connection = yaml.safe_load(Path(source_name).read_text())['connection']
    assert connection.get('auth', 'basic') == 'basic'
    assert connection['host'] in ('localhost', '127.0.0.1', '::1')
    assert 'password' not in connection and connection.get('password_env')
    connection['client'] = str(connection['client']).zfill(3)
    home, work = tmp_path / 'clean-home', tmp_path / 'unrelated-directory'
    home.mkdir()
    work.mkdir()
    env = {key: value for key, value in os.environ.items()
           if not key.startswith(('SAP_', 'ERPL_ADT_', 'SAPRFC_TRACE_'))}
    env.pop('XDG_CONFIG_HOME', None)
    env.update(HOME=str(home), USERPROFILE=str(home), LOCALAPPDATA=str(home / 'AppData'),
               DATAZOO_DISABLE_TELEMETRY='1')
    password = os.environ[connection['password_env']]
    env[connection['password_env']] = password
    env['PROFILE114_SECOND_PASSWORD'] = os.getenv('SAP_COLLEAGUE_PASSWORD', password)
    binary = Path(__file__).parents[2] / 'build' / ('erpl-adt.exe' if os.name == 'nt' else 'erpl-adt')
    assert password and env['PROFILE114_SECOND_PASSWORD'], 'Set nonempty acceptance credentials'
    def invoke(*arguments, cwd=work, input_text=None, allowed=(0,)):
        result = subprocess.run([str(binary), *map(str, arguments)], cwd=cwd, env=env,
            input=input_text, capture_output=True, text=True, encoding='utf-8', timeout=180)
        assert all(secret not in result.stdout + result.stderr for secret in
                   (password, env['PROFILE114_SECOND_PASSWORD']))
        assert result.returncode in allowed, f'Identity acceptance command {arguments[:2]} failed with exit {result.returncode}'
        return result.stdout
    users = {'FIRST': connection['user'].upper(), 'SECOND': os.getenv('SAP_COLLEAGUE_USER', 'BWDEVELOPER').upper()}
    assert users['FIRST'] != users['SECOND'], 'Acceptance requires two distinct SAP users'
    for name, user in users.items():
        settings = dict(connection, user=user)
        if name == 'SECOND':
            settings['password_env'] = 'PROFILE114_SECOND_PASSWORD'
        config = tmp_path / (name + '.yaml')
        config.write_text(yaml.safe_dump({'connection': settings}))
        invoke('profile', 'import', config, '--name', name, '--json')
    name = 'ZCL_P114_' + uuid.uuid4().hex[:12].upper()
    uri = '/sap/bc/adt/oo/classes/' + name.lower()
    source = tmp_path / 'identity.abap'
    source.write_text(f'''CLASS {name} DEFINITION PUBLIC FINAL CREATE PUBLIC.
  PUBLIC SECTION.
    INTERFACES if_oo_adt_classrun.
ENDCLASS.
CLASS {name} IMPLEMENTATION.
  METHOD if_oo_adt_classrun~main.
    out->write( |PROFILE_IDENTITY={{ sy-uname }}:{{ sy-mandt }}| ).
  ENDMETHOD.
ENDCLASS.
''')
    try:
        invoke('--profile', 'FIRST', 'object', 'create', '--type', 'CLAS/OC', '--name', name,
               '--package', '$TMP', '--description', 'Temporary profile identity acceptance', '--json')
        invoke('--profile', 'FIRST', 'source', 'write', uri + '/source/main', '--file', source, '--activate', '--json')
        for profile, user in users.items():
            invoke('profile', 'select', profile, '--json')
            effective = json.loads(invoke('profile', 'effective', '--json'))
            assert effective['profile'] == {'name': profile, 'source': 'selected_default'}
            output = json.loads(invoke('object', 'run', name, '--json', cwd=home))['output']
            expected = f"PROFILE_IDENTITY={user}:{connection['client']}"
            assert expected in output.splitlines()
            messages = [
                {'jsonrpc': '2.0', 'id': 1, 'method': 'initialize', 'params': {
                    'protocolVersion': '2025-03-26', 'capabilities': {},
                    'clientInfo': {'name': 'profile-identity-acceptance', 'version': '1'}}},
                {'jsonrpc': '2.0', 'method': 'notifications/initialized'},
                {'jsonrpc': '2.0', 'id': 2, 'method': 'tools/call', 'params': {
                    'name': 'adt_run_class', 'arguments': {'class_name': name}}}]
            lines = invoke('mcp', input_text=''.join(json.dumps(message) + '\n' for message in messages))
            responses = [json.loads(line) for line in lines.splitlines()]
            response = next((item for item in responses if item.get('id') == 2), None)
            assert response is not None, 'MCP identity response missing'
            assert 'result' in response and not response['result'].get('isError', False)
            texts = [item['text'] for item in response['result']['content'] if item['type'] == 'text']
            assert any(expected in json.loads(text)['output'].splitlines() for text in texts)
        stores = list(home.rglob('profiles.json'))
        assert len(stores) == 1, 'Expected the normal OS profile location under the clean home'
        assert password not in stores[0].read_text()
        assert not (work / '.adt.creds').exists()
    finally:
        try:
            invoke('--profile', 'FIRST', 'object', 'delete', uri, '--json', allowed=(0, 2))
        finally:
            invoke('profile', 'deselect', '--json')
            for profile in users:
                invoke('profile', 'remove', profile, '--json')
