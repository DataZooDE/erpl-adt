"""Message-server configuration acceptance through the real CLI (no SAP calls)."""
import json
import os

import pytest

from test_57_landscape import run_cli
from test_59_profiles import profiles_context  # noqa: F401


SERVICE_ID = '00000000-0000-4000-8000-000000000002'


def test_named_profile_roundtrips_a_message_server_route(profiles_context, tmp_path):
    invoke, _, _ = profiles_context
    source = tmp_path / 'group.yaml'
    source.write_text('connection:\n  auth: snc\n  client: "001"\n'
                      f'  snc_library: {json.dumps(str(tmp_path / "not-installed-provider"))}\n'
                      '  snc_partner: p:CN=A4H\n  message_server_host: ms.example.test\n'
                      '  message_server_service: "3601"\n  system_id: A4H\n  logon_group: PUBLIC\n')
    imported = invoke('profile', 'import', source, '--name', 'GROUP')
    assert imported.returncode == 0, imported.stdout + imported.stderr
    shown = invoke('profile', 'effective', '--profile', 'GROUP', '--json')
    assert shown.returncode == 0, shown.stdout + shown.stderr
    document = json.loads(shown.stdout)
    connection = document['connection']
    assert connection['message_server_host'] == 'ms.example.test'
    assert connection['message_server_service'] == '3601'
    assert connection['system_id'] == 'A4H'
    assert connection['logon_group'] == 'PUBLIC'
    assert not connection.get('host') and not connection.get('sysnr')
    assert document['sources']['logon_group'] == 'profile:GROUP'
    assert 'port' not in connection and 'https' not in connection
    stored = invoke('profile', 'show', 'GROUP', '--json')
    stored_connection = json.loads(stored.stdout)['connection']
    assert 'port' not in stored_connection and 'https' not in stored_connection


def test_message_server_landscape_import_preserves_the_snc_route(tmp_path):
    source = tmp_path / 'SAPUILandscape.xml'
    source.write_text('''<Landscape version="1">
      <Services><Service type="SAPGUI"
        uuid="00000000-0000-4000-8000-000000000002" name="A4H group"
        mode="0" server="PUBLIC" msid="00000000-0000-4000-8000-000000000003"
        client="001" user="DEVELOPER" language="EN"
        sncop="3" sncname="p:CN=A4H"/></Services>
      <Messageservers><Messageserver uuid="00000000-0000-4000-8000-000000000003"
        name="A4H" host="message.example.test" port="3601"/></Messageservers>
    </Landscape>''', encoding='utf-8')
    before = source.read_bytes()
    output = tmp_path / 'group.yaml'
    result = run_cli(tmp_path, 'landscape', 'import', source, '--destination', SERVICE_ID,
                     '--output', output, '--snc-library', '/opt/sap/libsapcrypto.so', '--json')
    assert result.returncode == 0, result.stdout + result.stderr
    connection = json.loads(result.stdout)['connection']
    assert connection['auth'] == 'snc'
    assert connection['message_server_host'] == 'message.example.test'
    assert connection['message_server_service'] == '3601'
    assert connection['system_id'] == 'A4H'
    assert connection['logon_group'] == 'PUBLIC'
    assert connection['snc_partner'] == 'p:CN=A4H'
    assert connection['snc_qop'] == '3'
    assert connection['client'] == '001'
    assert not connection.get('host') and not connection.get('sysnr'), 'Do not silently replace message-server routing with a direct server'
    assert source.read_bytes() == before
    assert output.is_file()
    assert not (tmp_path / '.adt.creds').exists()


def test_message_server_reference_can_resolve_from_an_allowed_include(tmp_path):
    source = tmp_path / 'SAPUILandscape.xml'
    source.write_text(f'''<Landscape><Services><Service type="SAPGUI" uuid="{SERVICE_ID}"
      name="A4H" mode="0" server="PUBLIC" msid="00000000-0000-4000-8000-000000000003"
      client="001" sncop="3" sncname="p:CN=A4H"/></Services>
      <Includes><Include index="0" url="servers.xml"/></Includes></Landscape>''', encoding='utf-8')
    servers = tmp_path / 'servers.xml'
    servers.write_text('''<Landscape><Messageservers>
      <Messageserver uuid="00000000-0000-4000-8000-000000000003"
      name="A4H" host="included.example.test" port="3601"/>
      </Messageservers></Landscape>''', encoding='utf-8')
    before = servers.read_bytes()
    result = run_cli(tmp_path, 'landscape', 'import', source, '--include-root', tmp_path,
                     '--destination', SERVICE_ID, '--output', tmp_path / 'included.yaml',
                     '--snc-library', '/opt/sap/libsapcrypto.so', '--json')
    assert result.returncode == 0, result.stdout + result.stderr
    connection = json.loads(result.stdout)['connection']
    assert connection['message_server_host'] == 'included.example.test'
    assert connection['logon_group'] == 'PUBLIC'
    assert servers.read_bytes() == before


def test_missing_message_server_reference_does_not_create_a_direct_profile(tmp_path):
    source = tmp_path / 'SAPUILandscape.xml'
    source.write_text(f'''<Landscape><Services><Service type="SAPGUI" uuid="{SERVICE_ID}"
      name="A4H" mode="0" server="PUBLIC" msid="00000000-0000-4000-8000-000000000003"
      client="001" sncop="3" sncname="p:CN=A4H"/></Services></Landscape>''', encoding='utf-8')
    output = tmp_path / 'missing.yaml'
    result = run_cli(tmp_path, 'landscape', 'import', source, '--destination', SERVICE_ID,
                     '--output', output, '--snc-library', '/opt/sap/libsapcrypto.so', '--json')
    assert result.returncode == 1
    assert 'reference' in json.loads(result.stdout)['error'].lower()
    assert not output.exists()


def test_message_server_cli_flags_preserve_a_complete_route(profiles_context, tmp_path):
    invoke, _, _ = profiles_context
    result = invoke('profile', 'effective', '--auth', 'snc', '--client', '001',
                    '--snc-library', tmp_path / 'not-installed-provider', '--snc-partner', 'p:CN=A4H',
                    '--message-server-host', 'ms.example.test', '--message-server-service', '3601',
                    '--message-server-sid', 'A4H', '--logon-group', 'PUBLIC', '--json')
    assert result.returncode == 0, result.stdout + result.stderr
    document = json.loads(result.stdout)
    assert document['connection']['logon_group'] == 'PUBLIC'
    assert document['sources']['message_server_host'] == 'flag:message-server-host'
    assert not document['connection'].get('host')


@pytest.mark.parametrize("operation", ["list", "auth-switch"])
def test_message_server_profile_lists_and_rejects_auth_switch_without_crashing(profiles_context, tmp_path, operation):
    invoke, _, _ = profiles_context
    source = tmp_path / 'group.yaml'
    source.write_text('connection:\n  auth: snc\n  client: "001"\n'
                      f'  snc_library: {json.dumps(str(tmp_path / "provider"))}\n'
                      '  snc_partner: p:CN=A4H\n  message_server_host: ms.example.test\n'
                      '  message_server_service: "3601"\n  system_id: A4H\n  logon_group: PUBLIC\n')
    imported = invoke('profile', 'import', source, '--name', 'GROUP')
    assert imported.returncode == 0, imported.stdout + imported.stderr
    if operation == 'list':
        listed = invoke('profile', 'list')
        assert listed.returncode == 0, listed.stdout + listed.stderr
        assert 'ms.example.test' in listed.stdout and 'PUBLIC' in listed.stdout
        return
    changed = invoke('profile', 'effective', '--profile', 'GROUP', '--auth', 'basic', '--json')
    assert changed.returncode == 1, changed.stdout + changed.stderr
    assert 'Assertion' not in changed.stderr and 'type_error' not in changed.stderr


def test_export_system_id_does_not_select_message_server_routing(profiles_context):
    invoke, _, _ = profiles_context
    # --system-id belongs to the exports; no connection setting goes by that name.
    refused = invoke('profile', 'effective', '--host', 'direct.example.test', '--system-id', 'EXPORT', '--json')
    assert refused.returncode == 2 and '--system-id' in refused.stderr, refused.stdout + refused.stderr
    result = invoke('profile', 'effective', '--host', 'direct.example.test', '--json')
    assert result.returncode == 0, result.stdout + result.stderr
    assert json.loads(result.stdout)['connection']['host'] == 'direct.example.test'


@pytest.mark.parametrize('missing', ['message-server-host', 'logon-group'])
def test_route_flags_require_explicit_values(profiles_context, tmp_path, missing):
    invoke, _, _ = profiles_context
    flags = ['--auth', 'snc', '--client', '001', '--snc-library', str(tmp_path / 'provider'),
             '--snc-partner', 'p:CN=A4H']
    for name, value in [('message-server-host', 'ms.test'), ('message-server-service', '3601'),
                        ('message-server-sid', 'A4H'), ('logon-group', 'PUBLIC')]:
        flags.append('--' + name)
        if name != missing:
            flags.append(value)
    result = invoke('profile', 'effective', *flags, '--json')
    assert result.returncode == 1, result.stdout + result.stderr


def test_legacy_login_preserves_group_route_without_authorizing_a_provider(profiles_context, tmp_path):
    invoke, _, working = profiles_context
    provider = tmp_path / 'not-installed-provider'
    flags = ['--auth', 'snc', '--client', '001', '--snc-library', str(provider),
             '--snc-partner', 'p:CN=A4H', '--message-server-host', 'ms.test',
             '--message-server-service', '3601', '--message-server-sid', 'A4H', '--logon-group', 'PUBLIC']
    result = invoke('login', *flags)
    assert result.returncode == 0, result.stdout + result.stderr
    saved = json.loads((working / '.adt.creds').read_text())
    assert saved['message_server_host'] == 'ms.test' and saved['logon_group'] == 'PUBLIC'
    assert not saved.get('host') and not saved.get('sysnr')
    assert 'snc_library' not in saved and 'password' not in saved
    effective = invoke('profile', 'effective', '--snc-library', provider, '--json')
    assert effective.returncode == 0, effective.stdout + effective.stderr
    assert json.loads(effective.stdout)['connection']['message_server_host'] == 'ms.test'
    previous = (working / '.adt.creds').read_bytes()
    conflicting = invoke('login', *flags, '--host', 'direct.test')
    assert conflicting.returncode != 0
    assert (working / '.adt.creds').read_bytes() == previous


def test_doctor_accepts_explicit_message_server_route_flags(profiles_context, tmp_path):
    invoke, _, _ = profiles_context
    result = invoke('doctor', '--auth', 'snc', '--client', '001', '--json',
                    '--snc-library', tmp_path / 'not-installed-provider', '--snc-partner', 'p:CN=A4H',
                    '--message-server-host', '127.0.0.1', '--message-server-service', '1',
                    '--message-server-sid', 'A4H', '--logon-group', 'PUBLIC')
    assert result.returncode == 1
    report = json.loads(result.stdout)
    assert any(check['stage'] == 'configuration' and check['status'] == 'passed'
               for check in report['checks']), report


@pytest.mark.parametrize('direction', ['direct-to-group', 'group-to-direct', 'partial-group'])
def test_route_overrides_replace_a_complete_route_family(profiles_context, tmp_path, direction):
    invoke, _, _ = profiles_context
    source = tmp_path / 'route.yaml'
    base = ('connection:\n  auth: snc\n  client: "001"\n'
            f'  snc_library: {json.dumps(str(tmp_path / "provider"))}\n  snc_partner: p:CN=A4H\n')
    if direction == 'direct-to-group':
        base += '  host: direct.test\n  sysnr: "07"\n'
        flags = ['--message-server-host', 'ms.test', '--message-server-service', '3601',
                 '--message-server-sid', 'A4H', '--logon-group', 'PUBLIC']
    else:
        base += '  message_server_host: ms.test\n  message_server_service: "3601"\n  system_id: A4H\n  logon_group: PUBLIC\n'
        flags = ['--host', 'replacement.test'] if direction == 'group-to-direct' else ['--logon-group', 'OTHER']
    source.write_text(base)
    assert invoke('profile', 'import', source, '--name', 'ROUTE').returncode == 0
    result = invoke('profile', 'effective', '--profile', 'ROUTE', *flags, '--json')
    if direction == 'partial-group':
        assert result.returncode == 1, result.stdout + result.stderr
        return
    assert result.returncode == 0, result.stdout + result.stderr
    connection = json.loads(result.stdout)['connection']
    if direction == 'direct-to-group':
        assert connection['message_server_host'] == 'ms.test'
        assert not connection.get('host') and not connection.get('sysnr')
    else:
        assert connection['host'] == 'replacement.test'
        assert 'message_server_host' not in connection


@pytest.mark.parametrize('second_host', ['ms.test', 'different.test'])
def test_landscape_identical_message_server_references_are_safe_to_deduplicate(tmp_path, second_host):
    source = tmp_path / 'SAPUILandscape.xml'
    source.write_text(f'''<Landscape><Services><Service type="SAPGUI" uuid="{SERVICE_ID}"
      name="A4H" mode="0" server="PUBLIC" msid="00000000-0000-4000-8000-000000000003"
      client="001" sncop="3" sncname="p:CN=A4H"/></Services><Messageservers>
      <Messageserver uuid="00000000-0000-4000-8000-000000000003" name="A4H" host="ms.test" port="3601"/>
      <Messageserver port="3601" host="{second_host}" name="A4H" uuid="00000000-0000-4000-8000-000000000003"/>
      </Messageservers></Landscape>''')
    output = tmp_path / 'group.yaml'
    result = run_cli(tmp_path, 'landscape', 'import', source, '--destination', SERVICE_ID,
                     '--output', output, '--snc-library', '/opt/sap/libsapcrypto.so', '--json')
    if second_host == 'ms.test':
        assert result.returncode == 0, result.stdout + result.stderr
        assert json.loads(result.stdout)['connection']['message_server_host'] == 'ms.test'
    else:
        assert result.returncode == 1
        assert 'duplicate' in json.loads(result.stdout)['error'].lower()
        assert not output.exists()


def test_message_server_connection_reaches_the_selected_listener(profiles_context, tmp_path):
    """Real CLI -> C++ factory -> RFC ABI -> message-server handshake, offline."""
    import socket
    import threading
    invoke, _, _ = profiles_context
    observed = []
    with socket.socket() as listener:
        listener.bind(('127.0.0.1', 0))
        listener.listen(1)
        listener.settimeout(10)
        def receive():
            try:
                peer, _ = listener.accept()
                with peer:
                    peer.settimeout(3)
                    header = b''
                    while len(header) < 4:
                        chunk = peer.recv(4 - len(header))
                        if not chunk:
                            return
                        header += chunk
                    length = int.from_bytes(header, 'big')
                    if not 0 < length <= 65536:
                        return
                    frame = b''
                    while len(frame) < length:
                        chunk = peer.recv(length - len(frame))
                        if not chunk:
                            return
                        frame += chunk
                    observed.append(frame)
            except OSError:
                pass
        worker = threading.Thread(target=receive)
        worker.start()
        result = invoke('discover', 'services', '--auth', 'snc', '--client', '001',
                        '--snc-library', tmp_path / 'unused-provider', '--snc-partner', 'p:CN=A4H',
                        '--message-server-host', '127.0.0.1',
                        '--message-server-service', str(listener.getsockname()[1]),
                        '--message-server-sid', 'A4H', '--logon-group', 'PUBLIC', '--json')
        worker.join(timeout=12)
        assert not worker.is_alive()
    if 'RFC tunnel support is not enabled' in result.stdout + result.stderr:
        assert os.getenv('ERPL_ADT_EXPECT_RFC') != '1', 'RFC-enabled acceptance requires the RFC transport'
        pytest.skip('This build intentionally omits the optional RFC transport')
    assert result.returncode == 1, result.stdout + result.stderr
    assert observed and b'**MESSAGE**' in observed[0], result.stdout + result.stderr
    assert 'requires host' not in result.stdout + result.stderr


def test_group_length_matches_supported_wire_limit(profiles_context, tmp_path):
    invoke, _, _ = profiles_context
    result = invoke('profile', 'effective', '--auth', 'snc', '--client', '001',
                    '--snc-library', tmp_path / 'unused-provider', '--snc-partner', 'p:CN=A4H',
                    '--message-server-host', 'ms.test', '--message-server-service', '3601',
                    '--message-server-sid', 'A4H', '--logon-group', 'ELEVENCHARS', '--json')
    assert result.returncode == 1, result.stdout + result.stderr


@pytest.mark.parametrize('variant', ['complete', 'partial', 'conflict', 'flags-win'])
def test_message_server_environment_is_atomic_and_obeys_precedence(profiles_context, tmp_path, variant):
    invoke, _, _ = profiles_context
    env = {'SAP_MESSAGE_SERVER_HOST': 'environment.test', 'SAP_MESSAGE_SERVER_SERVICE': '3601',
           'SAP_MESSAGE_SERVER_SID': 'A4H', 'SAP_LOGON_GROUP': 'PUBLIC'}
    flags = ['--auth', 'snc', '--client', '001', '--snc-library', str(tmp_path / 'provider'),
             '--snc-partner', 'p:CN=A4H', '--json']
    if variant == 'partial':
        del env['SAP_LOGON_GROUP']
    elif variant == 'conflict':
        env['SAP_HOST'] = 'direct.test'
    elif variant == 'flags-win':
        flags += ['--message-server-host', 'flag.test', '--message-server-service', '3602',
                  '--message-server-sid', 'DEV', '--logon-group', 'DEVGROUP']
    result = invoke('profile', 'effective', *flags, extra_env=env)
    if variant in ('partial', 'conflict'):
        assert result.returncode == 1, result.stdout + result.stderr
    else:
        assert result.returncode == 0, result.stdout + result.stderr
        connection = json.loads(result.stdout)['connection']
        assert connection['message_server_host'] == ('flag.test' if variant == 'flags-win' else 'environment.test')
        assert 'host' not in connection


def test_ambient_direct_host_cannot_replace_a_saved_group_route(profiles_context, tmp_path):
    invoke, _, _ = profiles_context
    source = tmp_path / 'group.json'
    source.write_text(json.dumps({'connection': {'auth': 'snc', 'client': '001',
        'snc_library': str(tmp_path / 'provider'), 'snc_partner': 'p:CN=A4H',
        'message_server_host': 'ms.test', 'message_server_service': '3601',
        'system_id': 'A4H', 'logon_group': 'PUBLIC'}}))
    assert invoke('profile', 'import', source, '--name', 'GROUP').returncode == 0
    result = invoke('profile', 'effective', '--profile', 'GROUP', '--json',
                    extra_env={'SAP_HOST': 'ambient.test'})
    assert result.returncode == 1, result.stdout + result.stderr
