"""Real SAP HTTPS via a CONNECT tunnel, without changing DNS or disabling TLS.

Opt in with SAP_PROXY_TEST_CONFIG (trusted HTTPS profile, optionally X.509).
SAP_PROXY_UPSTREAM_HOST/PORT can map its TLS hostname to a controlled local SAP.
Proxy observes CONNECT metadata only; it never terminates/decrypts SAP TLS.
"""
import copy
import json
import os
from pathlib import Path
import subprocess

import pytest
import yaml

from proxy_peer import connect_proxy
from test_55_sso_live import McpProcess


@pytest.fixture
def proxy_live(tmp_path):
    path = os.getenv('SAP_PROXY_TEST_CONFIG')
    if not path:
        pytest.skip('Set SAP_PROXY_TEST_CONFIG for real SAP HTTPS proxy acceptance')
    document = yaml.safe_load(Path(path).read_text())
    connection = document['connection']
    assert connection['https'] and not connection.get('insecure', False)
    authority = f"{connection['host']}:{connection['port']}"
    upstream_host = os.getenv('SAP_PROXY_UPSTREAM_HOST')
    upstream = (upstream_host, int(os.environ['SAP_PROXY_UPSTREAM_PORT'])) if upstream_host else None
    binary = os.environ['ERPL_ADT_BINARY']
    env = {k: v for k, v in os.environ.items() if not k.startswith(('SAP_', 'ERPL_ADT_'))}

    def profile(port, **overrides):
        config = copy.deepcopy(document)
        config['connection'].update(proxy_mode='explicit', proxy_url=f'http://127.0.0.1:{port}')
        config['connection'].update(overrides)
        target = tmp_path / 'proxy.json'
        target.write_text(json.dumps(config))
        target.chmod(0o600)
        return target

    def invoke(config, *args):
        return subprocess.run([binary, '--config', str(config), *args, '--json'],
                              env=env, text=True, capture_output=True, timeout=90)
    return authority, upstream, binary, profile, invoke


def test_live_verified_https_cli_and_mcp_through_connect(proxy_live):
    authority, upstream, binary, profile, invoke = proxy_live
    with connect_proxy(allowed_authority=authority, upstream=upstream) as (port, requests):
        config = profile(port)
        result = invoke(config, 'discover', 'services')
        assert result.returncode == 0, result.stderr
        assert json.loads(result.stdout)
        uri = '/sap/bc/adt/oo/classes/cl_abap_typedescr/source/main'
        result = invoke(config, 'source', 'read', uri)
        assert result.returncode == 0, result.stderr
        assert 'cl_abap_typedescr' in result.stdout.lower()
        mcp = McpProcess(binary, config)
        try:
            assert mcp.call('adt_discover', {})
            assert 'cl_abap_typedescr' in mcp.call('adt_read_source', {'uri': uri}).lower()
        finally:
            mcp.close()
        assert len(requests) >= 3
        assert all(method == 'CONNECT' and target == authority for method, target, _ in requests)
        assert all('authorization' not in headers for _, _, headers in requests)


@pytest.mark.parametrize('failure', ['authentication', 'unavailable', 'tls-hostname', 'bypass'])
def test_live_proxy_failures_do_not_fall_back(proxy_live, failure):
    authority, upstream, _, profile, invoke = proxy_live
    with connect_proxy(status=407 if failure == 'authentication' else 200,
                       allowed_authority=None if failure == 'tls-hostname' else authority,
                       upstream=upstream) as (port, requests):
        options = {}
        if failure == 'tls-hostname':
            options['host'] = 'wrong-sap-certificate.invalid'
        elif failure == 'bypass':
            # Intentionally unresolvable target: success would reveal proxy use
            # or unexpected fallback; the proxy must receive no CONNECT.
            options.update(host='bypassed-sap.invalid', proxy_bypass='bypassed-sap.invalid')
        config = profile(1 if failure == 'unavailable' else port, **options)
        result = invoke(config, 'discover', 'services')
        assert result.returncode != 0
        assert 'error' in (result.stdout + result.stderr).lower()
        if failure in ('unavailable', 'bypass'):
            assert not requests
        else:
            assert requests
        if failure == 'authentication':
            assert '407' in result.stdout + result.stderr or 'proxy' in (result.stdout + result.stderr).lower()
