"""CLI landscape import tests using synthetic and controlled SAP-generated fixtures."""
import json
import os
from pathlib import Path
import subprocess

import pytest

DIRECT_ID = "00000000-0000-4000-8000-000000000001"
GROUP_ID = "00000000-0000-4000-8000-000000000002"
PARTNER = "p:CN=SAP Server, O=Example & Sons, C=DE"


def run_cli(tmp_path, *args):
    binary = Path(os.environ.get("ERPL_ADT_BINARY", Path(__file__).parents[2] / "build/erpl-adt"))
    env = {k: v for k, v in os.environ.items()
           if not k.startswith(("SAP_", "ERPL_ADT_", "SAPRFC_TRACE_"))}
    env["DATAZOO_DISABLE_TELEMETRY"] = "1"
    return subprocess.run([str(binary.resolve()), *map(str, args)], cwd=tmp_path,
                          env=env, text=True, encoding="utf-8", capture_output=True, timeout=20)


@pytest.fixture
def landscape(tmp_path):
    path = tmp_path / "SAPUILandscape.xml"
    path.write_text(f"""<?xml version="1.0" encoding="UTF-8"?>
<Landscape version="1">
  <Services>
    <Service type="SAPGUI" uuid="{DIRECT_ID}" name="Entwicklung München"
      mode="1" server="sap.example.test:3207" client="040" user="TEST_USER"
      sncop="3" sncname="p:CN=SAP Server, O=Example &amp; Sons, C=DE"/>
    <Service type="SAPGUI" uuid="{GROUP_ID}" name="Entwicklung München"
      mode="0" server="PUBLIC" msid="00000000-0000-4000-8000-000000000003"
      client="040" sncop="3" sncname="p:CN=SAP Group"/>
  </Services>
  <Messageservers>
    <Messageserver uuid="00000000-0000-4000-8000-000000000003"
      name="Example" host="message.example.test" port="3600"/>
  </Messageservers>
</Landscape>
""", encoding="utf-8")
    return path


def test_landscape_lists_duplicate_names_with_stable_selection_ids(tmp_path, landscape):
    before = landscape.read_bytes()
    result = run_cli(tmp_path, "landscape", "list", landscape, "--json")
    assert result.returncode == 0, result.stderr
    report = json.loads(result.stdout)
    assert report["schema_version"] == 1
    destinations = {d["id"]: d for d in report["destinations"]}
    assert set(destinations) == {DIRECT_ID, GROUP_ID}
    assert destinations[DIRECT_ID]["name"] == "Entwicklung München"
    assert destinations[DIRECT_ID]["route"] == "direct"
    assert destinations[GROUP_ID]["route"] == "message_server"
    assert landscape.read_bytes() == before
    assert not (tmp_path / ".adt.creds").exists()


def test_landscape_import_preserves_client_and_snc_identity(tmp_path, landscape):
    output = tmp_path / "selected.yaml"
    result = run_cli(tmp_path, "landscape", "import", landscape, "--destination", DIRECT_ID,
                     "--output", output, "--snc-library", "/opt/example/libsapcrypto.so", "--json")
    assert result.returncode == 0, result.stderr
    assert output.is_file()
    report = json.loads(result.stdout)
    assert report["destination_id"] == DIRECT_ID
    assert report["connection"]["host"] == "sap.example.test"
    assert report["connection"]["sysnr"] == "07"
    assert report["connection"]["client"] == "040"
    assert report["connection"]["auth"] == "snc"
    assert report["connection"]["snc_partner"] == PARTNER
    assert report["connection"]["snc_qop"] == "3"
    assert "password" not in report["connection"]
    assert "insecure" not in output.read_text(encoding="utf-8")
    assert not (tmp_path / ".adt.creds").exists()


def test_landscape_ambiguous_name_requires_id(tmp_path, landscape):
    output = tmp_path / "selected.yaml"
    result = run_cli(tmp_path, "landscape", "import", landscape,
                     "--destination", "Entwicklung München", "--output", output)
    assert result.returncode != 0
    assert "ambiguous" in (result.stdout + result.stderr).lower()
    assert DIRECT_ID in result.stdout + result.stderr
    assert not output.exists()


def test_landscape_message_server_is_not_guessed_as_direct_host(tmp_path, landscape):
    output = tmp_path / "selected.yaml"
    result = run_cli(tmp_path, "landscape", "import", landscape,
                     "--destination", GROUP_ID, "--output", output)
    assert result.returncode != 0
    assert "message-server" in (result.stdout + result.stderr).lower()
    assert not output.exists()


def test_landscape_follows_explicitly_allowed_local_include(tmp_path, landscape):
    outer = tmp_path / "outer.xml"
    outer.write_text('<Landscape version="1"><Includes>'
                     '<Include index="1" url="SAPUILandscape.xml"/>'
                     '</Includes></Landscape>', encoding="utf-8")
    result = run_cli(tmp_path, "landscape", "list", outer, "--include-root", tmp_path, "--json")
    assert result.returncode == 0, result.stderr
    assert {d["id"] for d in json.loads(result.stdout)["destinations"]} == {DIRECT_ID, GROUP_ID}


def test_landscape_include_requires_explicit_local_root(tmp_path, landscape):
    outer = tmp_path / "outer.xml"
    outer.write_text('<Landscape version="1"><Includes>'
                     '<Include index="1" url="SAPUILandscape.xml"/>'
                     '</Includes></Landscape>', encoding="utf-8")
    result = run_cli(tmp_path, "landscape", "list", outer, "--json")
    assert result.returncode != 0
    assert "include-root" in result.stdout + result.stderr


@pytest.mark.parametrize("url,reason", [
    ("https://example.invalid/landscape.xml", "remote"),
    ("../outside.xml", "outside"),
    ("outer.xml", "cycle"),
    ("missing.xml", "read"),
])
def test_landscape_include_errors_are_explicit(tmp_path, url, reason):
    outer = tmp_path / "outer.xml"
    outer.write_text(f'<Landscape version="1"><Includes>'
                     f'<Include index="1" url="{url}"/>'
                     '</Includes></Landscape>', encoding="utf-8")
    result = run_cli(tmp_path, "landscape", "list", outer, "--include-root", tmp_path, "--json")
    assert result.returncode != 0
    report = json.loads(result.stdout)
    assert reason in report["error"].lower()


def test_landscape_import_never_overwrites_existing_profile(tmp_path, landscape):
    output = tmp_path / "existing.yaml"
    output.write_text("existing settings", encoding="utf-8")
    result = run_cli(tmp_path, "landscape", "import", landscape, "--destination", DIRECT_ID,
                     "--output", output, "--snc-library", "/opt/example/libsapcrypto.so", "--json")
    assert result.returncode != 0
    assert output.read_text(encoding="utf-8") == "existing settings"


def test_landscape_import_preserves_logon_language(tmp_path, landscape):
    landscape.write_text(landscape.read_text(encoding="utf-8").replace('user="TEST_USER"', 'user="TEST_USER" language="DE"'), encoding="utf-8")
    result = run_cli(tmp_path, "landscape", "import", landscape, "--destination", DIRECT_ID,
                     "--output", tmp_path / "language.yaml", "--snc-library", "/opt/provider.so", "--json")
    assert result.returncode == 0, result.stderr
    assert json.loads(result.stdout)["connection"]["language"] == "DE"


def test_landscape_default_message_server_mode_is_recognized(tmp_path, landscape):
    landscape.write_text(landscape.read_text(encoding="utf-8").replace('mode="0"', ''), encoding="utf-8")
    result = run_cli(tmp_path, "landscape", "list", landscape, "--json")
    assert result.returncode == 0, result.stderr
    group = next(d for d in json.loads(result.stdout)["destinations"] if d["id"] == GROUP_ID)
    assert group["route"] == "message_server"


def test_landscape_basic_requires_explicit_http_port(tmp_path, landscape):
    landscape.write_text(landscape.read_text(encoding="utf-8").replace('sncop="3"', 'sncop="0"'), encoding="utf-8")
    result = run_cli(tmp_path, "landscape", "import", landscape, "--destination", DIRECT_ID,
                     "--output", tmp_path / "basic.yaml", "--json")
    assert result.returncode != 0
    assert "http-port" in json.loads(result.stdout)["error"]


def test_landscape_basic_profile_is_usable_by_doctor(tmp_path, landscape, monkeypatch):
    from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
    import threading
    import base64
    from test_56_doctor import DISCOVERY
    received = []
    secret = "LANDSCAPE_PLANTED_SECRET_112"
    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):
            received.append((self.path, self.headers.get("Authorization"), self.headers.get("Accept-Language")))
            data = DISCOVERY.encode()
            self.send_response(200)
            self.send_header("Content-Type", "application/atomsvc+xml")
            self.send_header("Content-Length", str(len(data)))
            self.end_headers()
            self.wfile.write(data)
        def log_message(self, *_):
            pass
    peer = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
    thread = threading.Thread(target=peer.serve_forever, daemon=True)
    thread.start()
    source = landscape.read_text(encoding="utf-8").replace("sap.example.test", "127.0.0.1")
    source = source.replace('sncop="3"', 'sncop="0"')
    source = source.replace('user="TEST_USER"', 'user="TEST_USER" language="DE"')
    landscape.write_text(source, encoding="utf-8")
    output = tmp_path / "basic.yaml"
    monkeypatch.setenv("LANDSCAPE_TEST_PASSWORD", secret)
    try:
        imported = run_cli(tmp_path, "landscape", "import", landscape, "--destination", DIRECT_ID,
                           "--http-port", peer.server_port, "--password-env", "LANDSCAPE_TEST_PASSWORD",
                           "--output", output, "--json")
        assert imported.returncode == 0, imported.stdout + imported.stderr
        connection = json.loads(imported.stdout)["connection"]
        assert connection["auth"] == "basic"
        assert connection["port"] == peer.server_port
        assert "sysnr" not in connection and "snc_partner" not in connection
        assert secret not in output.read_text(encoding="utf-8") + imported.stdout + imported.stderr
        checked = run_cli(tmp_path, "doctor", "--config", output, "--json")
        assert checked.returncode == 0, checked.stdout + checked.stderr
        assert json.loads(checked.stdout)["ok"]
        assert received
        assert all(path.startswith("/sap/bc/adt/discovery") for path, _, _ in received)
        expected = "Basic " + base64.b64encode(("TEST_USER:" + secret).encode()).decode()
        assert all(auth == expected and language == "de" for _, auth, language in received)
        assert secret not in checked.stdout + checked.stderr
        assert not (tmp_path / ".adt.creds").exists()
    finally:
        peer.shutdown()
        peer.server_close()
        thread.join()


def test_landscape_yaml_quotes_string_values(tmp_path, landscape):
    output = tmp_path / 'quoted.yaml'
    result = run_cli(tmp_path, 'landscape', 'import', landscape,
                     '--destination', DIRECT_ID, '--output', output,
                     '--snc-library', '/opt/provider.so')
    assert result.returncode == 0, result.stderr
    text = output.read_text(encoding="utf-8")
    assert '"client": "040"' in text
    assert '"sysnr": "07"' in text


@pytest.mark.parametrize('field', ['name', 'user'])
def test_landscape_invalid_utf8_is_rejected_before_writing(tmp_path, landscape, field):
    text = landscape.read_text(encoding="utf-8").replace('Entwicklung München', 'Local')
    old = 'name="Local"' if field == 'name' else 'user="TEST_USER"'
    data = text.encode().replace(old.encode(), field.encode() + b'="M\xfcnchen"')
    landscape.write_bytes(data)
    output = tmp_path / 'invalid.yaml'
    result = run_cli(tmp_path, 'landscape', 'import', landscape,
                     '--destination', DIRECT_ID, '--output', output,
                     '--snc-library', '/opt/provider.so', '--json')
    assert result.returncode == 1
    assert 'utf-8' in json.loads(result.stdout)['error'].lower()
    assert not output.exists()


@pytest.mark.parametrize('flag', ['--user', '--password-env'])
def test_landscape_missing_flag_value_is_not_a_profile_value(tmp_path, landscape, flag):
    output = tmp_path / 'missing.yaml'
    result = run_cli(tmp_path, 'landscape', 'import', landscape,
                     '--destination', DIRECT_ID, '--snc-library', '/opt/provider.so',
                     flag, '--output', output, '--json')
    assert result.returncode == 1
    assert flag in json.loads(result.stdout)['error']
    assert not output.exists()


def test_landscape_rejects_terminal_controls(tmp_path, landscape):
    landscape.write_text(landscape.read_text(encoding="utf-8").replace('Entwicklung München', 'Bad&#x1B;[2J'), encoding="utf-8")
    result = run_cli(tmp_path, 'landscape', 'list', landscape, '--json')
    assert result.returncode == 1
    assert 'control' in json.loads(result.stdout)['error'].lower()


def test_landscape_shared_service_reference_preserves_overrides(tmp_path, landscape):
    reference = tmp_path / 'local.xml'
    alias_id = '99999999-9999-4999-8999-999999999999'
    reference.write_text(f'<Landscape version="1"><Services>'
                         f'<Service type="Reference" uuid="{alias_id}" link="{DIRECT_ID}" '
                         'name="Personal connection" client="041" language="DE"/>'
                         '</Services><Includes><Include index="0" url="SAPUILandscape.xml"/>'
                         '</Includes></Landscape>', encoding="utf-8")
    output = tmp_path / 'alias.yaml'
    result = run_cli(tmp_path, 'landscape', 'import', reference, '--include-root', tmp_path,
                     '--destination', alias_id, '--snc-library', '/opt/provider.so',
                     '--output', output, '--json')
    assert result.returncode == 0, result.stderr + result.stdout
    connection = json.loads(result.stdout)['connection']
    assert connection['client'] == '041'
    assert connection['language'] == 'DE'
    assert connection['snc_partner'] == PARTNER
    assert connection['host'] == 'sap.example.test'


@pytest.mark.parametrize('kind', ['missing', 'cycle'])
def test_landscape_broken_references_fail_explicitly(tmp_path, kind):
    path = tmp_path / 'reference.xml'
    target = DIRECT_ID if kind == 'cycle' else GROUP_ID
    path.write_text(f'<Landscape><Services><Service type="Reference" uuid="{DIRECT_ID}" '
                    f'link="{target}" name="Broken"/></Services></Landscape>', encoding="utf-8")
    result = run_cli(tmp_path, 'landscape', 'list', path, '--json')
    assert result.returncode == 1
    assert kind in json.loads(result.stdout)['error'].lower()


@pytest.mark.parametrize('uri_form', ['single_slash', 'localhost', 'escaped_space'])
def test_landscape_local_file_uri_forms(tmp_path, landscape, uri_form):
    target = landscape
    if uri_form == 'escaped_space':
        target = tmp_path / 'shared landscape.xml'
        target.write_bytes(landscape.read_bytes())
    url = target.as_uri()
    if uri_form == 'single_slash':
        url = 'file:' + target.as_uri()[len('file://'):]
    elif uri_form == 'localhost':
        url = 'file://localhost' + target.as_uri()[len('file://'):]
    outer = tmp_path / 'local.xml'
    outer.write_text(f'<Landscape><Includes><Include index="0" url="{url}"/></Includes></Landscape>', encoding="utf-8")
    result = run_cli(tmp_path, 'landscape', 'list', outer, '--include-root', tmp_path, '--json')
    assert result.returncode == 0, result.stdout + result.stderr
    assert {entry['id'] for entry in json.loads(result.stdout)['destinations']} == {DIRECT_ID, GROUP_ID}


@pytest.mark.parametrize('attribute,reason', [
    ('routerid="aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa"', 'route'),
    ('sncnosso="1"', 'without-sso'),
])
def test_landscape_unsupported_security_routes_are_never_discarded(tmp_path, landscape, attribute, reason):
    landscape.write_text(landscape.read_text(encoding="utf-8").replace('mode="1"', 'mode="1" ' + attribute), encoding="utf-8")
    output = tmp_path / 'unsafe.yaml'
    result = run_cli(tmp_path, 'landscape', 'import', landscape, '--destination', DIRECT_ID,
                     '--snc-library', '/opt/provider.so', '--output', output, '--json')
    assert result.returncode == 1
    assert reason in json.loads(result.stdout)['error'].lower()
    assert not output.exists()


@pytest.mark.parametrize('malformed', ['<Landscape><Services>', '<Other/>'])
def test_landscape_malformed_document_has_controlled_failure(tmp_path, malformed):
    path = tmp_path / 'invalid.xml'
    path.write_text(malformed, encoding="utf-8")
    result = run_cli(tmp_path, 'landscape', 'list', path, '--json')
    assert result.returncode == 1
    assert json.loads(result.stdout)['error']
    assert not result.stderr


def test_landscape_duplicate_ids_across_includes_are_rejected(tmp_path, landscape):
    copy = tmp_path / 'copy.xml'
    copy.write_bytes(landscape.read_bytes())
    outer = tmp_path / 'outer.xml'
    outer.write_text('<Landscape><Includes><Include index="0" url="SAPUILandscape.xml"/>'
                     '<Include index="1" url="copy.xml"/></Includes></Landscape>', encoding="utf-8")
    result = run_cli(tmp_path, 'landscape', 'list', outer, '--include-root', tmp_path, '--json')
    assert result.returncode == 1
    assert 'duplicate' in json.loads(result.stdout)['error'].lower()


def test_landscape_include_symlink_cannot_escape_allowed_root(tmp_path, landscape):
    allowed = tmp_path / 'allowed'
    allowed.mkdir()
    link = allowed / 'shared.xml'
    try:
        link.symlink_to(landscape)
    except OSError as error:
        pytest.skip(f'Symlinks unavailable: {error}')
    outer = allowed / 'outer.xml'
    outer.write_text('<Landscape><Includes><Include index="0" url="shared.xml"/></Includes></Landscape>', encoding="utf-8")
    result = run_cli(tmp_path, 'landscape', 'list', outer, '--include-root', allowed, '--json')
    assert result.returncode == 1
    assert 'outside' in json.loads(result.stdout)['error'].lower()


def test_landscape_live_import_doctor_discovery_and_read(tmp_path):
    """Opt-in acceptance using a supplied SAP-generated connection, not a mock."""
    source = os.getenv('SAP_LANDSCAPE_TEST_FILE')
    if not source:
        pytest.skip('Set SAP_LANDSCAPE_TEST_FILE for real SAP landscape acceptance')
    destination = os.environ['SAP_LANDSCAPE_TEST_DESTINATION']
    original = Path(source).read_bytes()
    output = tmp_path / 'imported.yaml'
    flags = []
    if library := os.getenv('SAP_LANDSCAPE_SNC_LIBRARY'):
        flags += ['--snc-library', library]
    else:
        flags += ['--http-port', os.environ['SAP_LANDSCAPE_HTTP_PORT']]
        if os.getenv('SAP_LANDSCAPE_HTTPS') == '1':
            flags += ['--https']
    if root := os.getenv('SAP_LANDSCAPE_INCLUDE_ROOT'):
        flags += ['--include-root', root]
    imported = run_cli(tmp_path, 'landscape', 'import', source, '--destination', destination,
                       '--output', output, '--json', *flags)
    assert imported.returncode == 0, imported.stdout + imported.stderr
    profile = output.read_bytes()
    binary = Path(os.environ.get('ERPL_ADT_BINARY', Path(__file__).parents[2] / 'build/erpl-adt')).resolve()
    env = {key: value for key, value in os.environ.items()
           if not key.startswith(('SAP_', 'ERPL_ADT_', 'SAPRFC_TRACE_'))}
    env['DATAZOO_DISABLE_TELEMETRY'] = '1'
    if not library:
        env['SAP_PASSWORD'] = os.environ['SAP_PASSWORD']
        assert env['SAP_PASSWORD'].encode() not in profile
    commands = [('doctor',), ('discover', 'services'), ('object', 'read', '/sap/bc/adt/oo/classes/cl_abap_random')]
    for command in commands:
        result = subprocess.run([str(binary), '--config', str(output), *command, '--json'],
                                cwd=tmp_path, env=env, capture_output=True, text=True, encoding="utf-8", timeout=60)
        assert result.returncode == 0, result.stdout + result.stderr
        report = json.loads(result.stdout)
        if command == ('doctor',):
            assert report['ok']
            assert any(check['stage'] == 'discovery' and check['status'] == 'passed'
                       for check in report['checks'])
            if library:
                assert any(check['stage'] == 'identity' and check['status'] == 'passed'
                           for check in report['checks'])
        elif command[0] == 'object':
            assert 'CL_ABAP_RANDOM' in result.stdout.upper()
    assert Path(source).read_bytes() == original
    assert output.read_bytes() == profile
    assert not (tmp_path / '.adt.creds').exists()


@pytest.mark.skipif(os.name == 'nt', reason='Windows command line uses Unicode')
@pytest.mark.parametrize('flag', ['--user', '--snc-library', '--output'])
def test_landscape_invalid_utf8_cli_values_never_write_profile(tmp_path, landscape, flag):
    output = tmp_path / 'invalid-cli.yaml'
    flags = ['--user', 'TEST_USER', '--snc-library', '/opt/provider.so', '--output', str(output)]
    flags[flags.index(flag) + 1] = os.fsdecode(b'invalid-\xff')
    result = run_cli(tmp_path, 'landscape', 'import', landscape, '--destination', DIRECT_ID,
                     *flags, '--json')
    assert result.returncode == 1
    assert 'utf-8' in json.loads(result.stdout)['error'].lower()
    assert not output.exists()
    assert not (tmp_path / os.fsdecode(b'invalid-\xff')).exists()


@pytest.mark.parametrize('flag', ['--include-root', '--destination'])
def test_landscape_bare_selection_flags_are_not_literal_true(tmp_path, landscape, flag):
    (tmp_path / 'true').mkdir()
    landscape.write_text(landscape.read_text(encoding="utf-8").replace('Entwicklung München', 'true', 1), encoding="utf-8")
    output = tmp_path / 'bare.yaml'
    flags = ['--destination', DIRECT_ID, '--include-root', str(tmp_path)]
    del flags[flags.index(flag) + 1]
    result = run_cli(tmp_path, 'landscape', 'import', landscape, *flags,
                     '--snc-library', '/opt/provider.so', '--output', output, '--json')
    assert result.returncode == 1
    assert flag in json.loads(result.stdout)['error']
    assert not output.exists()


def test_landscape_reference_matches_sap_gui_converter_output(tmp_path):
    fixtures = Path(__file__).parents[1] / 'testdata' / 'landscape'
    expected = (fixtures / 'reference-connections.txt').read_text(encoding="utf-8")
    assert 'Personal A4H München:conn=/H/localhost/S/3200&clnt=040&user=DEVELOPER&lang=DE' in expected
    output = tmp_path / 'reference.yaml'
    result = run_cli(tmp_path, 'landscape', 'import', fixtures / 'reference-input.xml',
                     '--destination', '44444444-4444-4444-8444-444444444444',
                     '--http-port', '50000', '--output', output, '--json')
    assert result.returncode == 0, result.stdout + result.stderr
    connection = json.loads(result.stdout)['connection']
    assert connection['host'] == 'localhost'
    assert connection['client'] == '040'
    assert connection['user'] == 'DEVELOPER'
    assert connection['language'] == 'DE'


@pytest.mark.parametrize('url,reason', [
    ('file:/%5Cserver/share/landscape.xml', 'network'),
    ('file:///%5C%5Cserver/share/landscape.xml', 'network'),
    ('file:/tmp/%FF.xml', 'utf-8'),
])
def test_landscape_rejects_unsafe_decoded_include_paths(tmp_path, url, reason):
    outer = tmp_path / 'outer.xml'
    outer.write_text(f'<Landscape><Includes><Include index="0" url="{url}"/></Includes></Landscape>', encoding="utf-8")
    result = run_cli(tmp_path, 'landscape', 'list', outer, '--include-root', tmp_path, '--json')
    assert result.returncode == 1
    assert reason in json.loads(result.stdout)['error'].lower()


@pytest.mark.parametrize('attribute,route', [
    ('routerid="aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa"', 'saprouter'),
    ('sncnosso="1"', 'unsupported'),
])
def test_landscape_list_identifies_unsupported_routes(tmp_path, landscape, attribute, route):
    landscape.write_text(landscape.read_text(encoding="utf-8").replace('mode="1"', 'mode="1" ' + attribute), encoding="utf-8")
    result = run_cli(tmp_path, 'landscape', 'list', landscape, '--json')
    assert result.returncode == 0, result.stdout + result.stderr
    entries = {entry['id']: entry for entry in json.loads(result.stdout)['destinations']}
    assert entries[DIRECT_ID]['route'] == route


@pytest.mark.parametrize('number,host,sysnr,partner,expected_fragment', [
    (1, 'alternate.example.test', '01', 'p:CN=Central', 'Override server:conn=/H/alternate.example.test/S/3201'),
    (2, 'central.example.test', '00', 'p:CN=Central', 'Override msid:conn=/H/central.example.test/S/3200'),
    (4, 'central.example.test', '00', 'p:CN=Local', 'sncname=p\\:CN=Local'),
])
def test_landscape_routing_overrides_match_sap_converter(tmp_path, number, host, sysnr, partner, expected_fragment):
    fixtures = Path(__file__).parents[1] / 'testdata' / 'landscape'
    assert expected_fragment in (fixtures / 'override-connections.txt').read_text(encoding="utf-8")
    result = run_cli(tmp_path, 'landscape', 'import', fixtures / 'reference-overrides.xml',
                     '--destination', f'77777777-7777-4777-8777-{number:012d}',
                     '--snc-library', '/opt/provider.so', '--output', tmp_path / 'override.yaml', '--json')
    assert result.returncode == 0, result.stdout + result.stderr
    connection = json.loads(result.stdout)['connection']
    assert connection['host'] == host
    assert connection['sysnr'] == sysnr
    assert connection['snc_partner'] == partner
    assert connection['snc_qop'] == '3'


def test_landscape_incomplete_mode_override_is_not_guessed(tmp_path):
    fixtures = Path(__file__).parents[1] / 'testdata' / 'landscape'
    assert 'Override mode:conn=\n' in (fixtures / 'override-connections.txt').read_text(encoding="utf-8")
    output = tmp_path / 'mode.yaml'
    result = run_cli(tmp_path, 'landscape', 'import', fixtures / 'reference-overrides.xml',
                     '--destination', '77777777-7777-4777-8777-000000000003',
                     '--snc-library', '/opt/provider.so', '--output', output, '--json')
    assert result.returncode == 1
    assert 'message-server' in json.loads(result.stdout)['error']
    assert not output.exists()


def test_landscape_deprecated_snc_off_matches_sap_converter(tmp_path):
    fixtures = Path(__file__).parents[1] / 'testdata' / 'landscape'
    expected = (fixtures / 'protection-connections.txt').read_text(encoding="utf-8")
    line = next(line for line in expected.splitlines() if line.startswith('Protection -1:'))
    assert 'sncqop' not in line and 'sncname' not in line
    result = run_cli(tmp_path, 'landscape', 'import', fixtures / 'protection-input.xml',
                     '--destination', '99999999-9999-4999-8999-000000000001',
                     '--http-port', '50000', '--output', tmp_path / 'disabled.yaml', '--json')
    assert result.returncode == 0, result.stdout + result.stderr
    connection = json.loads(result.stdout)['connection']
    assert connection['auth'] == 'basic'
    assert 'snc_partner' not in connection


def test_landscape_legacy_snc_value_with_partner_is_not_downgraded(tmp_path, landscape):
    landscape.write_text(landscape.read_text(encoding="utf-8").replace('sncop="3"', 'sncop="-1"'), encoding="utf-8")
    output = tmp_path / 'ambiguous-snc.yaml'
    result = run_cli(tmp_path, 'landscape', 'import', landscape, '--destination', DIRECT_ID,
                     '--http-port', '50000', '--output', output, '--json')
    assert result.returncode == 1
    assert 'snc' in json.loads(result.stdout)['error'].lower()
    assert not output.exists()


def test_landscape_unicode_command_line_paths_and_values(tmp_path, landscape):
    source = tmp_path / 'Verbindungen München 日本.xml'
    source.write_bytes(landscape.read_bytes())
    output = tmp_path / 'Profil München 日本.yaml'
    library = str(tmp_path / 'SNC München 日本' / 'provider.dll')
    result = run_cli(tmp_path, 'landscape', 'import', source, '--destination', DIRECT_ID,
                     '--user', 'Müller_日本', '--snc-library', library, '--output', output, '--json')
    assert result.returncode == 0, result.stdout + result.stderr
    report = json.loads(result.stdout)
    assert report['connection']['user'] == 'Müller_日本'
    assert report['connection']['snc_library'] == library
    assert report['output'] == str(output)
    assert output.exists()


def test_landscape_reference_explicitly_disabling_snc_uses_basic(tmp_path, landscape):
    # SAP UI Landscape Configuration Guide 8.00 PL07, page 13: sncop=0 is disabled.
    # A retained partner name does not override this explicit operation setting.
    alias = 'aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa'
    landscape.write_text(landscape.read_text(encoding="utf-8").replace('</Services>',
        f'<Service type="Reference" uuid="{alias}" link="{DIRECT_ID}" '
        'name="Explicitly disabled SNC" sncop="0"/></Services>'), encoding="utf-8")
    output = tmp_path / 'disabled-reference.yaml'
    result = run_cli(tmp_path, 'landscape', 'import', landscape, '--destination', alias,
                     '--http-port', '50000', '--output', output, '--json')
    assert result.returncode == 0, result.stdout + result.stderr
    connection = json.loads(result.stdout)['connection']
    assert connection['auth'] == 'basic'
    assert connection['password_env'] == 'SAP_PASSWORD'
    assert 'snc_partner' not in connection
