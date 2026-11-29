"""Message-server configuration acceptance through the real CLI (no SAP calls)."""
import json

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
                    '--system-id', 'A4H', '--logon-group', 'PUBLIC', '--json')
    assert result.returncode == 0, result.stdout + result.stderr
    document = json.loads(result.stdout)
    assert document['connection']['logon_group'] == 'PUBLIC'
    assert document['sources']['message_server_host'] == 'flag:message-server-host'
    assert not document['connection'].get('host')
