"""Real MCP clients start erpl-adt from a generated configuration and read SAP (#134).

Opt-in acceptance against a live SAP system, run by hand:

    uv run --no-project scripts/ci/mcp_client_acceptance.py --binary build/erpl-adt \
        --sap-config a4h.yaml --password-env SAP_PASSWORD --clients claude,codex,agy

The YAML names host, port, client, user and https, and `password_env`; the password
itself comes from the environment and is never written anywhere.

Each client (Claude Code, Codex, agy) runs headless with only erpl-adt's read tools
pre-approved: adt_discover and adt_read_object of CL_ABAP_RANDOM. The verdict comes
from the tool results in the client's own output, not from the model's answer.

Cases:
  yaml/terminal   --config route, password variable set: the read succeeds. For Codex
                  this proves env_vars, since Codex starts servers with almost no
                  environment.
  yaml/stripped   the client starts with only HOME, PATH, USER, LOGNAME, LANG, TERM and
                  SHELL, as a desktop app does: the tool error names the credential.
  native          named profile with the password in the OS credential store and no
                  password variable at all: the read succeeds. On Linux this runs in a
                  private D-Bus session with its own keyring; the desktop keyring is
                  never touched.

Codex and agy keep their MCP servers in their own files: the run adds a server
`erpl-adt-134` through `setup mcp --write`, removes it again and restores the
original file if removal left any difference.
"""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time

SERVER = 'erpl-adt-134'
TOOLS = ('adt_discover', 'adt_read_object')
PROMPT = ('Use the MCP server ' + SERVER + '. Call its tool adt_discover once, then call adt_read_object once '
          'with uri "/sap/bc/adt/oo/classes/cl_abap_random". Then answer in one line what the two calls returned.')
STRIPPED = ('HOME', 'PATH', 'USER', 'LOGNAME', 'LANG', 'TERM', 'SHELL')


def tool_outputs(output):
    """The text of the MCP tool results in a client's JSON event stream, nothing the model wrote."""
    texts = []
    for line in output.splitlines():
        try:
            event = json.loads(line)
        except ValueError:
            continue
        if not isinstance(event, dict):
            continue
        message = event.get('message') if isinstance(event.get('message'), dict) else {}
        for part in message.get('content') or []:  # Claude Code: user turn with tool_result parts
            if isinstance(part, dict) and part.get('type') == 'tool_result':
                texts.append(json.dumps(part.get('content')))
        item = event.get('item') or {}  # Codex: item.completed of type mcp_tool_call
        if event.get('type') == 'item.completed' and item.get('type') == 'mcp_tool_call':
            texts.append(json.dumps(item.get('result')) + json.dumps(item.get('error')))
        step = event.get('step_update') or {}  # agy: tool step call_mcp_tool with output
        if step.get('tool_name') == 'call_mcp_tool':
            texts.append(json.dumps((step.get('tool_info') or {}).get('output')))
    return '\n'.join(texts)


def verdict(output):
    """read | credential | other, judged from the tool results only."""
    flat = tool_outputs(output).replace('\\"', '"').replace('\\\\', '\\')
    if 'MCP credentials' in flat:
        return 'credential'
    # "changed_by" is a key of adt_read_object's result.
    if 'changed_by' in flat and 'CLAS/OC' in flat:
        return 'read'
    return 'other'


def client_command(client, mcp_config=None):
    if client == 'claude':
        return ['claude', '-p', PROMPT, '--mcp-config', str(mcp_config), '--strict-mcp-config',
                '--allowedTools', ','.join('mcp__' + SERVER + '__' + tool for tool in TOOLS),
                '--output-format', 'stream-json', '--verbose', '--model', 'claude-haiku-5-5']
    if client == 'codex':
        approvals = []
        for tool in TOOLS:
            approvals += ['-c', 'mcp_servers.' + SERVER + '.tools.' + tool + '.approval_mode="approve"']
        return ['codex', 'exec', '--json', '--skip-git-repo-check', *approvals, PROMPT]
    settings = {'permissions': {'allow': ['mcp(' + SERVER + '/' + tool + ')' for tool in TOOLS]}}
    return ['agy', '-p', PROMPT, '--settings', json.dumps(settings), '--output-format', 'stream-json']


class ClientFiles:
    """Backs up the config file a client keeps its MCP servers in, and restores it."""

    def __init__(self, client):
        home = Path.home()
        # agy caches the tool list of each server it has started.
        self.cache = home / '.gemini' / 'antigravity-cli' / 'mcp' / SERVER if client == 'agy' else None
        self.cache_existed = bool(self.cache and self.cache.exists())
        self.path = {'codex': Path(os.environ.get('CODEX_HOME', home / '.codex')) / 'config.toml',
                     'agy': home / '.gemini' / 'config' / 'mcp_config.json'}.get(client)
        self.client = client
        self.backup = self.path.read_bytes() if self.path and self.path.exists() else None

    def restore(self):
        if self.cache and not self.cache_existed and self.cache.exists():
            shutil.rmtree(self.cache)
        if not self.path:
            return
        remover = {'codex': ['codex', 'mcp', 'remove', SERVER], 'agy': ['agy', 'mcp', 'remove', SERVER]}
        subprocess.run(remover[self.client], capture_output=True, timeout=60)
        current = self.path.read_bytes() if self.path.exists() else None
        if current != self.backup:
            if self.backup is None:
                self.path.unlink()
            else:
                self.path.write_bytes(self.backup)
            print('  restored', self.path, flush=True)


def run_case(args, client, route, environment, work):
    files = ClientFiles(client)
    setup = [str(args.binary), 'setup', 'mcp', '--client', 'claude-code' if client == 'claude' else client,
             '--executable', str(args.binary), '--name', SERVER, '--write', *route]
    mcp_config = work / (client + '.mcp.json')
    if client == 'claude':
        mcp_config.unlink(missing_ok=True)
        setup += ['--output', str(mcp_config)]
    try:
        written = subprocess.run(setup, env=environment, capture_output=True, text=True, timeout=60)
        if written.returncode:
            return 'setup failed: ' + written.stderr.strip()
        started = time.monotonic()
        result = subprocess.run(client_command(client, mcp_config), cwd=work, env=environment,
                                capture_output=True, text=True, encoding='utf-8', timeout=args.timeout)
        (work / (client + '-' + str(int(started)) + '.log')).write_text(result.stdout + result.stderr, encoding='utf-8')
        return verdict(result.stdout + result.stderr)
    except subprocess.TimeoutExpired:
        return 'timeout'
    finally:
        files.restore()


def base_environment(args):
    env = {key: value for key, value in os.environ.items() if not key.startswith(('SAP_', 'ERPL_ADT_'))}
    env['DATAZOO_DISABLE_TELEMETRY'] = '1'
    return env


def yaml_cases(args, work, results):
    route = ['--profile', str(args.sap_config)]
    terminal = base_environment(args)
    terminal[args.password_env] = os.environ[args.password_env]
    stripped = {key: terminal[key] for key in STRIPPED if key in terminal}
    stripped['DATAZOO_DISABLE_TELEMETRY'] = '1'
    for client in args.clients:
        results[(client, 'yaml/terminal')] = run_case(args, client, route, terminal, work)
        print(client, 'yaml/terminal', results[(client, 'yaml/terminal')], flush=True)
        results[(client, 'yaml/stripped')] = run_case(args, client, route, stripped, work)
        print(client, 'yaml/stripped', results[(client, 'yaml/stripped')], flush=True)


def native_cases(args, work, results):
    """Runs inside a private D-Bus session (Linux) with its own unlocked keyring."""
    env = base_environment(args)
    env['ERPL_ADT_PROFILE_STORE'] = str(work / 'profiles.json')
    if sys.platform.startswith('linux') and not args.session_keyring:
        (work / 'data').mkdir(mode=0o700, exist_ok=True)
        control = Path(tempfile.mkdtemp(prefix='erpl-keyring-', dir='/tmp'))
        env.update(XDG_DATA_HOME=str(work / 'data'))
        daemon = subprocess.Popen([shutil.which('gnome-keyring-daemon'), '--foreground', '--unlock',
                                   '--components=secrets', '--control-directory', str(control)],
                                  env=env, stdin=subprocess.PIPE, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        daemon.stdin.write(b'ISOLATED_TEST_KEYRING_134\n')
        daemon.stdin.close()
        time.sleep(2)
    else:
        daemon = None
    try:
        enroll_env = dict(env)
        enroll_env[args.password_env] = os.environ[args.password_env]
        enrolled = subprocess.run([str(args.binary), 'profile', 'enroll', str(args.sap_config), '--name', 'A4H134',
                                   '--password-env', args.password_env], env=enroll_env,
                                  capture_output=True, text=True, timeout=60)
        if enrolled.returncode:
            raise SystemExit('profile enroll failed: ' + enrolled.stdout + enrolled.stderr)
        try:
            # The command the docs recommend before configuring a client.
            verified = subprocess.run([str(args.binary), 'setup', 'verify-mcp', '--executable', str(args.binary),
                                       '--named-profile', 'A4H134', '--clean-env', '--json'], env=env,
                                      capture_output=True, text=True, timeout=120)
            try:
                report = json.loads(verified.stdout)
            except ValueError:
                report = {}
            results[('verify-mcp', 'native')] = 'read' if report.get('success') else (
                'credential' if any(c.get('failure') == 'credential' for c in report.get('checks', [])) else 'other')
            (work / 'verify-mcp.log').write_text(verified.stdout + verified.stderr, encoding='utf-8')
            print('verify-mcp native', results[('verify-mcp', 'native')], flush=True)
            for client in args.clients:
                results[(client, 'native')] = run_case(args, client, ['--named-profile', 'A4H134'], env, work)
                print(client, 'native', results[(client, 'native')], flush=True)
        finally:
            removed = subprocess.run([str(args.binary), 'profile', 'remove', 'A4H134'], env=env,
                                     capture_output=True, text=True, timeout=60)
            print('profile remove:', removed.returncode, removed.stdout.strip()[:200], flush=True)
    finally:
        if daemon:
            daemon.terminate()
            daemon.wait(timeout=10)


EXPECTED = {'yaml/terminal': 'read', 'yaml/stripped': 'credential', 'native': 'read'}


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--binary', type=Path, required=True)
    parser.add_argument('--sap-config', type=Path, required=True)
    parser.add_argument('--password-env', required=True)
    parser.add_argument('--clients', default='claude,codex,agy')
    parser.add_argument('--cases', default='yaml,native')
    parser.add_argument('--timeout', type=int, default=300)
    parser.add_argument('--work', type=Path, help='keep logs here (default: a temporary folder)')
    parser.add_argument('--session-keyring', action='store_true',
                        help='Linux: use the desktop Secret Service (KWallet, GNOME Keyring) instead of a private '
                             'gnome-keyring-daemon; the test entry is removed at the end')
    parser.add_argument('--native-worker', action='store_true', help=argparse.SUPPRESS)
    args = parser.parse_args()
    args.binary = args.binary.resolve()
    args.sap_config = args.sap_config.resolve()
    args.clients = [client for client in args.clients.split(',') if client]
    if args.password_env not in os.environ:
        parser.error('Set the password variable ' + args.password_env)
    work = (args.work or Path(tempfile.mkdtemp(prefix='erpl-mcp-clients-'))).resolve()
    work.mkdir(parents=True, exist_ok=True)
    results = {}
    if args.native_worker:
        native_cases(args, work, results)
        print(json.dumps({client + ' ' + case: value for (client, case), value in results.items()}))
        return 0
    cases = args.cases.split(',')
    if 'yaml' in cases:
        yaml_cases(args, work, results)
    if 'native' in cases:
        if sys.platform.startswith('linux') and not args.session_keyring:
            # Unix socket paths are limited to about 100 bytes: keep them short.
            sockets = Path(tempfile.mkdtemp(prefix='erpl-bus-', dir='/tmp'))
            policy = sockets / 'bus.conf'
            policy.write_text('<busconfig><type>session</type><listen>unix:tmpdir=' + str(sockets) +
                              '</listen><auth>EXTERNAL</auth><policy context="default"><allow send_destination="*"/>'
                              '<allow receive_sender="*"/><allow own="*"/></policy></busconfig>')
            worker = subprocess.run(['dbus-run-session', '--config-file=' + str(policy), '--', sys.executable,
                                     __file__, '--native-worker', '--binary', str(args.binary), '--sap-config',
                                     str(args.sap_config), '--password-env', args.password_env, '--clients',
                                     ','.join(args.clients), '--timeout', str(args.timeout), '--work', str(work / 'native')],
                                    capture_output=True, text=True)
            sys.stdout.write(worker.stdout[:-1].rsplit('\n', 1)[0] + '\n' if '\n' in worker.stdout.strip() else '')
            shutil.rmtree(sockets, ignore_errors=True)
            if worker.returncode:
                print(worker.stderr[-2000:])
                return worker.returncode
            for key, value in json.loads(worker.stdout.strip().splitlines()[-1]).items():
                client, case = key.split(' ')
                results[(client, case)] = value
        else:
            native_cases(args, work / 'native', results)
    failed = [(client, case, value) for (client, case), value in results.items() if value != EXPECTED[case]]
    print('logs:', work)
    for client, case, value in failed:
        print('FAIL', client, case, value, 'expected', EXPECTED[case])
    print('PASS' if not failed else 'FAILED', len(results) - len(failed), 'of', len(results))
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
