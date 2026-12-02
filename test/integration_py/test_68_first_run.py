"""Execute the guide's first-success commands against SAP from two fresh directories."""
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import time

import pytest

from proxy_peer import connect_proxy


def interactive_bash(setup, script, cwd, environment, password):
    """Type into a real terminal only after Bash's silent password prompt."""
    import errno
    import pty
    import select
    import shlex
    import signal
    import termios

    master, slave = pty.openpty()
    prompt = b'__ERPL_FIRST_RUN_PROMPT__ '
    env = {key: value for key, value in environment.items()
           if not key.startswith(('ADT_', 'BASH_FUNC_')) and
           key not in ('PROMPT_COMMAND', 'BASH_ENV', 'ENV', 'SHELLOPTS', 'BASHOPTS')}
    env.update(PS1=prompt.decode(), HISTFILE='/dev/null', TERM='dumb')
    output = bytearray()
    child = None
    deadline = time.monotonic() + 90
    try:
        child = subprocess.Popen(['bash', '--noprofile', '--norc', '-i'], cwd=cwd,
                                 env=env, stdin=slave, stdout=slave, stderr=slave,
                                 start_new_session=True)
        os.close(slave)
        slave = None

        def receive():
            if time.monotonic() >= deadline:
                raise TimeoutError('Interactive onboarding exceeded its deadline')
            if not select.select([master], [], [], 0.1)[0]:
                return True
            try:
                data = os.read(master, 65536)
            except OSError as error:
                if error.errno == errno.EIO:
                    return False
                raise
            output.extend(data)
            if len(output) > 1024 * 1024:
                raise RuntimeError('Unexpected interactive onboarding output size')
            return bool(data)

        def expect(text, offset):
            while text not in output[offset:]:
                if not receive():
                    raise AssertionError('Interactive shell ended before its expected prompt')

        expect(prompt, 0)
        # Paste the actual block with bracketed paste disabled (TERM=dumb).
        # Match the real standalone prompt, not the echoed read command, and
        # require echo to be disabled before sending any real SAP password.
        os.write(master, setup.read_bytes() + b'\n')
        prompt_deadline = time.monotonic() + 10
        while not (re.search(rb'(?:^|[\r\n])SAP password: \Z', output) and
                   not termios.tcgetattr(master)[3] & termios.ECHO):
            if time.monotonic() >= prompt_deadline or not receive():
                raise AssertionError('Pasted setup did not wait at the silent password prompt')
        offset = len(output)
        os.write(master, password.encode() + b'\n')
        expect(prompt, offset)
        os.write(master, ('source ' + shlex.quote(str(script)) + '; exit "$?"\n').encode())
        while receive():
            pass
        code = child.wait(timeout=max(0.1, deadline - time.monotonic()))
        return subprocess.CompletedProcess(['bash', 'documented interactive setup'], code,
                                           stdout=output.decode('utf-8', errors='replace'), stderr='')
    finally:
        try:
            if child is not None:
                groups = {child.pid} if child.returncode is None else set()
                try:
                    foreground = os.tcgetpgrp(master)
                    if foreground > 0 and os.getsid(foreground) == child.pid:
                        groups.add(foreground)
                except OSError:
                    pass
                for group in groups:
                    try:
                        os.killpg(group, signal.SIGKILL)
                    except ProcessLookupError:
                        pass
                child.wait(timeout=5)
        finally:
            os.close(master)
            if slave is not None:
                os.close(slave)


@pytest.fixture(params=['http', 'https'])
def first_run_target(request, sap_config):
    target = {'host': sap_config['host'], 'port': sap_config['port'],
              'client': sap_config['client'], 'user': sap_config['user'], 'https': False}
    if request.param == 'http':
        yield target
        return
    required = ('SAP_FIRST_RUN_TLS_HOST', 'SAP_FIRST_RUN_TLS_PORT', 'SAP_FIRST_RUN_TLS_CA')
    if not any(os.getenv(key) for key in required):
        pytest.skip('Set SAP_FIRST_RUN_TLS_HOST/PORT/CA for verified HTTPS first-run acceptance')
    if not all(os.getenv(key) for key in required):
        pytest.fail('Incomplete HTTPS first-run settings: provide SAP_FIRST_RUN_TLS_HOST, SAP_FIRST_RUN_TLS_PORT and SAP_FIRST_RUN_TLS_CA')
    target.update(host=os.environ[required[0]], port=int(os.environ[required[1]]), https=True,
                  ca_certificate=str(Path(os.environ[required[2]]).resolve()))
    assert Path(target['ca_certificate']).is_file()
    authority = str(target['host']) + ':' + str(target['port'])
    upstream = (os.getenv('SAP_FIRST_RUN_TLS_UPSTREAM_HOST', target['host']),
                int(os.getenv('SAP_FIRST_RUN_TLS_UPSTREAM_PORT', str(target['port']))))
    # CONNECT forwards encrypted bytes to SAP. It does not terminate TLS or
    # replace the certificate, and avoids changing the machine's DNS/hosts file.
    with connect_proxy(allowed_authority=authority, upstream=upstream) as (port, requests):
        target.update(proxy_mode='explicit', proxy_url=f'http://127.0.0.1:{port}')
        yield target
        assert requests, 'HTTPS acceptance did not traverse the configured route'
        assert all(method == 'CONNECT' and destination == authority and 'authorization' not in headers
                   for method, destination, headers in requests)


@pytest.mark.parametrize('shell', ['powershell.exe', 'pwsh'] if os.name == 'nt' else ['bash', 'pwsh'])
def test_documented_first_run_is_independent_of_working_directory(sap_config, first_run_target, tmp_path, shell):
    if not shutil.which(shell):
        pytest.skip('Requested shell is unavailable: ' + shell)
    root = Path(__file__).resolve().parents[2]
    guide = (root / 'docs/getting-started.md').read_text(encoding='utf-8')
    platform = 'bash' if shell == 'bash' else 'powershell'
    blocks = re.findall(r'<!-- acceptance:first-run:' + platform + r' -->\s*```' +
                        platform + r'\n(.*?)\n```', guide, re.DOTALL)
    assert len(blocks) == 1, 'Expected exactly one executable first-run block'
    if shell == 'bash':
        setup_blocks = re.findall(r'<!-- acceptance:first-run:bash-setup -->\s*```bash\n(.*?)\n```',
                                  guide, re.DOTALL)
        assert len(setup_blocks) == 1, 'Expected one documented Bash setup block'
    binary = Path(os.environ.get('ERPL_ADT_BINARY', root / 'build/erpl-adt')).resolve()
    installation = tmp_path / 'Installed Tools Überprüfung'
    installation.mkdir()
    executable = installation / binary.name
    shutil.copy2(binary, executable)
    home = tmp_path / 'Fresh Home Überprüfung'
    home.mkdir()
    (home / 'SAP Profiles').mkdir()
    profile = home / 'SAP Profiles/sap.yaml'
    templates = re.findall(r'<!-- acceptance:first-run:yaml -->\s*```yaml\n(.*?)\n```',
                           guide, re.DOTALL)
    assert len(templates) == 1, 'Expected one documented connection template'
    connection = templates[0]
    # Substitute destination values in the actual documented YAML fields.
    for key in ('host', 'port', 'client', 'user', 'https'):
        value = first_run_target[key]
        connection, count = re.subn(r'(?m)^  ' + key + r':.*$',
            lambda match: '  ' + key + ': ' + json.dumps(value), connection)
        assert count == 1, 'Missing or duplicate documented destination field'
    if first_run_target['https']:
        connection, count = re.subn(r'(?m)^  # ca_certificate:.*$',
            lambda match: '  ca_certificate: ' + json.dumps(first_run_target['ca_certificate']), connection)
        assert count == 1, 'Expected one documented CA-bundle field'
        for key in ('proxy_mode', 'proxy_url'):
            connection += '\n  ' + key + ': ' + json.dumps(first_run_target[key])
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
    env['PATH'] = str(installation) + os.pathsep + env['PATH']
    for label in ('first project', 'unrelated project'):
        cwd = tmp_path / label
        cwd.mkdir()
        decoy = b'{"host":"127.0.0.1","port":1,"user":"WRONG","password":"NOT_A_PASSWORD"}'
        if label == 'unrelated project':
            (cwd / '.adt.creds').write_bytes(decoy)
            (cwd / '.adt.creds').chmod(0o600)
        if platform == 'powershell':
            script = cwd / 'first-run.ps1'
            script.write_text('\n'.join('$' + key + '=$env:' + key for key in
                ('ADT_BINARY', 'ADT_PROFILE', 'ADT_OBJECT')) + '\n' + blocks[0], encoding='utf-8')
            command = [shell, '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', str(script)]
        else:
            script = cwd / 'first-run.sh'
            script.write_text(blocks[0], encoding='utf-8')
            command = ['bash', str(script)]
        if shell == 'bash':
            setup = cwd / 'documented-setup.sh'
            setup.write_text(setup_blocks[0], encoding='utf-8')
            result = interactive_bash(setup, script, cwd, env, sap_config['password'])
        else:
            result = subprocess.run(command, cwd=cwd, env=env, capture_output=True,
                                    text=True, timeout=90)
        leaked = sap_config['password'] in result.stdout + result.stderr
        assert not leaked, 'Output exposed password'
        assert result.returncode == 0, 'Documented first-run command failed; inspect private reports'
        def report(name):
            return json.loads((cwd / name).read_text(encoding='utf-8'))
        assert 'erpl-adt' in (cwd / 'version.txt').read_text(encoding='utf-8')
        effective = report('effective.json')
        assert effective['connection']['https'] is first_run_target['https']
        assert effective['connection']['insecure'] is False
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
                leaked = sap_config['password'].encode() in artifact.read_bytes()
                assert not leaked, 'File exposed password'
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
        assert effective['sources'][field].startswith('environment:')
        assert key in effective['sources'][field]
        if field == 'host':
            assert effective['connection']['host'] == value
        else:
            assert value not in result.stdout + result.stderr
    if first_run_target['https']:
        rejected = tmp_path / 'rejected TLS destination'
        rejected.mkdir()
        invalid_host = 'wrong-sap-certificate.invalid'
        authority = invalid_host + ':' + str(first_run_target['port'])
        upstream = (os.getenv('SAP_FIRST_RUN_TLS_UPSTREAM_HOST', first_run_target['host']),
                    int(os.getenv('SAP_FIRST_RUN_TLS_UPSTREAM_PORT', str(first_run_target['port']))))
        with connect_proxy(allowed_authority=authority, upstream=upstream) as (port, requests):
            bad = re.sub(r'(?m)^  host:.*$', '  host: ' + json.dumps(invalid_host), connection)
            bad = re.sub(r'(?m)^  proxy_url:.*$',
                         '  proxy_url: ' + json.dumps(f'http://127.0.0.1:{port}'), bad)
            bad_profile = tmp_path / 'Wrong hostname.yaml'
            bad_profile.write_text(bad + '\n', encoding='utf-8')
            result = subprocess.run(command, cwd=rejected, env={**env, 'ADT_PROFILE': str(bad_profile)},
                                    capture_output=True, text=True, timeout=30)
            assert result.returncode == 1, 'Walkthrough accepted the wrong SAP certificate hostname'
            error = json.loads((rejected / 'doctor.json').read_text(encoding='utf-8'))
            assert any(row['stage'] == 'tls' and row['status'] == 'failed' for row in error['checks'])
            assert not (rejected / 'discovery.json').exists()
            assert not (rejected / 'mcp-verification.json').exists()
            assert requests
            assert all(method == 'CONNECT' and destination == authority and 'authorization' not in headers
                       for method, destination, headers in requests)
            leaked = sap_config['password'] in result.stdout + result.stderr
            assert not leaked, 'Rejected TLS output exposed password'
