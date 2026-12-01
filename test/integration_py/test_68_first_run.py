"""Execute the guide's first-success commands against SAP from two fresh directories."""
import json
import os
from pathlib import Path
import re
import shutil
import subprocess

def test_documented_first_run_is_independent_of_working_directory(sap_config, tmp_path):
    root = Path(__file__).resolve().parents[2]
    guide = (root / 'docs/getting-started.md').read_text(encoding='utf-8')
    platform = 'powershell' if os.name == 'nt' else 'bash'
    blocks = re.findall(r'<!-- acceptance:first-run:' + platform + r' -->\s*```' +
                        platform + r'\n(.*?)\n```', guide, re.DOTALL)
    assert len(blocks) == 1, 'Expected exactly one executable first-run block'
    binary = Path(os.environ.get('ERPL_ADT_BINARY', root / 'build/erpl-adt')).resolve()
    installation = tmp_path / 'Installed Tools'
    installation.mkdir()
    executable = installation / binary.name
    shutil.copy2(binary, executable)
    home = tmp_path / 'Fresh Home'
    home.mkdir()
    profile = tmp_path / 'SAP Connection.yaml'
    templates = re.findall(r'<!-- acceptance:first-run:yaml -->\s*```yaml\n(.*?)\n```',
                           guide, re.DOTALL)
    assert len(templates) == 1, 'Expected one documented connection template'
    connection = templates[0]
    # Substitute only destination values; exercise the actual documented YAML
    # fields. This disposable local trial fixture uses HTTP, not production TLS.
    for key, value in {'host': sap_config['host'], 'port': sap_config['port'],
                       'client': sap_config['client'], 'user': sap_config['user'],
                       'https': False}.items():
        connection, count = re.subn(r'(?m)^  ' + key + r':.*$',
            lambda match: '  ' + key + ': ' + json.dumps(value), connection)
        assert count == 1, 'Missing or duplicate documented destination field'
    profile.write_text(connection + '\n', encoding='utf-8')
    profile.chmod(0o600)
    original = profile.read_bytes()
    env = {key: value for key, value in os.environ.items()
           if not key.startswith(('SAP_', 'ERPL_ADT_', 'SAPRFC_TRACE_'))}
    env.update(HOME=str(home), USERPROFILE=str(home), XDG_CONFIG_HOME=str(home),
               APPDATA=str(home), LOCALAPPDATA=str(home), DATAZOO_DISABLE_TELEMETRY='1',
               ADT_BINARY=str(executable), ADT_PROFILE=str(profile),
               ADT_OBJECT='/sap/bc/adt/oo/classes/cl_abap_random',
               ADT_PASSWORD=sap_config['password'])
    for label in ('first project', 'unrelated project'):
        cwd = tmp_path / label
        cwd.mkdir()
        decoy = b'{"host":"127.0.0.1","port":1,"user":"WRONG","password":"NOT_A_PASSWORD"}'
        if label == 'unrelated project':
            (cwd / '.adt.creds').write_bytes(decoy)
            (cwd / '.adt.creds').chmod(0o600)
        if os.name == 'nt':
            script = cwd / 'first-run.ps1'
            script.write_text('\n'.join('$' + key + '=$env:' + key for key in
                ('ADT_BINARY', 'ADT_PROFILE', 'ADT_OBJECT')) + '\n' + blocks[0], encoding='utf-8')
            command = ['powershell.exe', '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', str(script)]
        else:
            script = cwd / 'first-run.sh'
            script.write_text(blocks[0], encoding='utf-8')
            command = ['bash', str(script)]
        result = subprocess.run(command, cwd=cwd, env=env, capture_output=True,
                                text=True, timeout=120)
        assert sap_config['password'] not in result.stdout + result.stderr, 'Output exposed password'
        assert result.returncode == 0, 'Documented first-run command failed; inspect private reports'
        def report(name):
            return json.loads((cwd / name).read_text(encoding='utf-8'))
        assert 'erpl-adt' in (cwd / 'version.txt').read_text(encoding='utf-8')
        effective = report('effective.json')
        assert effective['sources']['password'] == 'config:password_env'
        for field in ('host', 'user', 'client'):
            assert effective['sources'][field] == 'config'
        assert report('doctor.json')['ok'] is True
        assert any(workspace.get('services') for workspace in report('discovery.json')['workspaces'])
        assert report('object.json')['name'].upper() == 'CL_ABAP_RANDOM'
        mcp = report('mcp-verification.json')
        assert mcp['success'] is True
        assert [row['stage'] for row in mcp['checks']] == ['initialize', 'discovery', 'object_read']
        entry = report('mcp-client-preview.json')['mcpServers']['erpl-adt']
        assert Path(entry['command']) == executable
        assert entry['args'] == ['--config', str(profile), 'mcp']
        assert not (cwd / '.mcp.json').exists(), 'Preview unexpectedly installed client configuration'
        if label == 'unrelated project':
            assert (cwd / '.adt.creds').read_bytes() == decoy
        else:
            assert not (cwd / '.adt.creds').exists()
        for artifact in cwd.iterdir():
            if artifact.is_file():
                assert sap_config['password'].encode() not in artifact.read_bytes(), 'File exposed password'
    assert profile.read_bytes() == original
    assert not (home / '.adt.creds').exists()
    # Effective configuration must reveal stale shell overrides without trying
    # to contact an unintended destination. These are deliberately bogus values.
    for key, field, value in [('SAP_HOST', 'host', 'invalid.example'),
                              ('SAP_PASSWORD', 'password', 'not-a-real-password')]:
        result = subprocess.run([str(executable), '--config', str(profile),
                                 'profile', 'effective', '--json'], cwd=home,
                                env={**env, key: value}, capture_output=True,
                                text=True, timeout=15)
        assert result.returncode == 0
        effective = json.loads(result.stdout)
        assert effective['sources'][field] != 'config:password_env'
        assert key in effective['sources'][field]
        if field == 'host':
            assert effective['connection']['host'] == value
        else:
            assert value not in result.stdout + result.stderr
