"""Message-server configuration acceptance through the real CLI (no SAP calls)."""
import json

from test_57_landscape import run_cli


SERVICE_ID = '00000000-0000-4000-8000-000000000002'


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
