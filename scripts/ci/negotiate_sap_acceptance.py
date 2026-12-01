"""Read-only Linux TLS/Negotiate acceptance against an already configured SAP.

No SAP setup, password login, ticket acquisition or TLS exceptions are performed.
Only boolean results are emitted; process output may contain private system data.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def _document(text):
    try:
        value = json.loads(text)
        return value if isinstance(value, dict) else {}
    except ValueError:
        return {}


def _has_services(document):
    workspaces = document.get('workspaces', [])
    return isinstance(workspaces, list) and any(
        isinstance(workspace, dict) and isinstance(workspace.get('services'), list) and
        any(isinstance(service, dict) and isinstance(service.get('href'), str) and service['href']
            for service in workspace['services']) for workspace in workspaces)


def _authentication_rejected(result, identity_required=False):
    if result.returncode != 1:
        return False
    # Extra diagnostics (including failed-logoff warnings) make this result
    # unverified. Do not discard them and accidentally pass incomplete cleanup.
    error = _document(result.stderr).get('error', {})
    if not isinstance(error, dict) or error.get('category') != 'authentication':
        return False
    identity_mismatch = 'expected SAP user and client' in error.get('message', '')
    if identity_required:
        return identity_mismatch
    return identity_mismatch or error.get('http_status') == 401


def run_acceptance(binary, config, source_uri, expected_source, wrong_client, environment):
    """The caller must hold the live-suite lock when using a real SAP endpoint."""
    if not expected_source or not source_uri.startswith('/sap/bc/adt/'):
        raise ValueError('Provide an ADT source URI and nonempty known source text')
    if len(wrong_client) != 3 or not wrong_client.isascii() or not wrong_client.isdigit():
        raise ValueError('The negative-test client must have three ASCII digits')
    args = [str(Path(binary).resolve()), '--config', str(Path(config).resolve())]
    checks = {}
    with tempfile.TemporaryDirectory(prefix='erpl-negotiate-acceptance-') as directory:
        env = {key: value for key, value in environment.items()
               if not key.startswith(('SAP_', 'ERPL_ADT_'))}
        env.update(HOME=directory, USERPROFILE=directory, XDG_CONFIG_HOME=directory,
                   DATAZOO_DISABLE_TELEMETRY='1')

        def invoke(command, child_env=None, messages=None):
            return subprocess.run([*args, *command], env=child_env or env, cwd=directory,
                                  input=messages, capture_output=True, text=True, timeout=90)

        effective = invoke(['profile', 'effective', '--json'])
        connection = _document(effective.stdout).get('connection', {})
        if (effective.returncode != 0 or not isinstance(connection, dict) or
                connection.get('auth') != 'negotiate' or connection.get('negotiate_server_auth') != 'tls' or
                connection.get('https') is not True or connection.get('insecure') is not False):
            raise ValueError('Acceptance requires an explicit verified-HTTPS TLS Negotiate configuration')

        doctor = invoke(['doctor', '--json'])
        rows = {row.get('stage'): row for row in _document(doctor.stdout).get('checks', [])}
        checks['doctor'] = (doctor.returncode == 0 and
            rows.get('identity', {}).get('status') == 'passed' and
            rows.get('negotiate_server_auth', {}).get('detail') == 'tls' and
            rows.get('negotiate_server_auth', {}).get('status') == 'warning' and
            'false' in rows.get('kerberos_mutual', {}).get('detail', '') and
            'unverified' in rows.get('channel_binding', {}).get('detail', ''))
        discovery = invoke(['--json', 'discover', 'services'])
        checks['cli_discovery'] = discovery.returncode == 0 and _has_services(_document(discovery.stdout))
        source = invoke(['--json', 'source', 'read', source_uri])
        checks['cli_source'] = source.returncode == 0 and expected_source in _document(source.stdout).get('source', '')

        requests = [
            {'jsonrpc': '2.0', 'id': 1, 'method': 'initialize', 'params': {
                'protocolVersion': '2025-06-18', 'capabilities': {},
                'clientInfo': {'name': 'negotiate-sap-acceptance', 'version': '1'}}},
            {'jsonrpc': '2.0', 'method': 'notifications/initialized'},
            {'jsonrpc': '2.0', 'id': 2, 'method': 'tools/call', 'params': {
                'name': 'adt_discover', 'arguments': {}}},
            {'jsonrpc': '2.0', 'id': 3, 'method': 'tools/call', 'params': {
                'name': 'adt_read_source', 'arguments': {'uri': source_uri}}},
        ]
        mcp = invoke(['mcp'], messages=''.join(json.dumps(request) + '\n' for request in requests))
        replies = {_document(line).get('id'): _document(line) for line in mcp.stdout.splitlines()}
        initialized = (mcp.returncode == 0 and
            replies.get(1, {}).get('result', {}).get('protocolVersion') == '2025-06-18')
        for label, number in [('mcp_discovery', 2), ('mcp_source', 3)]:
            result = replies.get(number, {}).get('result', {})
            content = result.get('structuredContent', {})
            valid = _has_services(content) if number == 2 else expected_source in content.get('source', '')
            checks[label] = initialized and not result.get('isError', False) and valid

        missing = invoke(['--json', 'discover', 'services'],
                         {**env, 'KRB5CCNAME': 'FILE:' + str(Path(directory) / 'absent-cache')})
        error = _document(missing.stderr).get('error', {})
        checks['missing_ticket'] = (missing.returncode == 1 and
            error.get('category') == 'authentication' and error.get('http_status') is None)
        wrong_user = invoke(['--user', 'ERPL118_DOES_NOT_EXIST', '--json', 'discover', 'services'])
        checks['wrong_user'] = _authentication_rejected(wrong_user, identity_required=True)
        bad_client = invoke(['--client', wrong_client, '--json', 'discover', 'services'])
        checks['wrong_client'] = _authentication_rejected(bad_client)
    return {'ok': all(checks.values()), 'checks': checks}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', required=True, type=Path)
    parser.add_argument('--config', required=True, type=Path)
    parser.add_argument('--source-uri', required=True)
    parser.add_argument('--expected-source', required=True, help='Known nonsecret text in the source')
    parser.add_argument('--wrong-client', required=True, help='Client where this identity must be rejected')
    args = parser.parse_args()
    sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'test/integration_py'))
    from live_suite_lock import LiveSuiteLock
    lock = LiveSuiteLock(Path.home() / '.cache/erpl-adt/live-sap-tests.lock')
    try:
        if not lock.acquire():
            print(json.dumps({'ok': False, 'error': 'Live SAP suite is busy; retry after it finishes'}))
            return 2
        report = run_acceptance(args.binary, args.config, args.source_uri,
                                args.expected_source, args.wrong_client, os.environ)
    except subprocess.TimeoutExpired:
        print(json.dumps({'ok': False, 'error': 'An acceptance command timed out'}))
        return 2
    except (ValueError, TypeError, AttributeError):
        print(json.dumps({'ok': False, 'error': 'Invalid acceptance configuration or unexpected command output'}))
        return 2
    except (OSError, RuntimeError):
        print(json.dumps({'ok': False, 'error': 'Cannot access the binary, configuration or live-suite lock'}))
        return 2
    finally:
        lock.close()
    print(json.dumps(report, indent=2))
    return 0 if report['ok'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
