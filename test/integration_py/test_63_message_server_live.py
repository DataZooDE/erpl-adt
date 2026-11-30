"""Real logon-group/SNC acceptance; opt in with SAP_MESSAGE_SERVER_TEST_CONFIG.

The profile must target a controlled SAP system with a trusted SNC identity.
No passwords or server mutations are needed. The selected hostname must resolve.
"""
import json
import os
from pathlib import Path
import subprocess

import pytest
import yaml

from test_55_sso_live import McpProcess


@pytest.fixture
def group_profile(tmp_path):
    path = os.getenv('SAP_MESSAGE_SERVER_TEST_CONFIG')
    if not path:
        pytest.skip('Set SAP_MESSAGE_SERVER_TEST_CONFIG for real message-server/SNC acceptance')
    document = yaml.safe_load(Path(path).read_text())
    assert document['connection']['auth'] == 'snc'
    assert document['connection']['logon_group']
    assert not document['connection'].get('password')
    target = tmp_path / 'group.json'
    target.write_text(json.dumps(document))
    return document, target


def invoke(profile, *args):
    binary = os.environ['ERPL_ADT_BINARY']
    env = {k: v for k, v in os.environ.items() if not k.startswith(('SAP_', 'ERPL_ADT_'))}
    return subprocess.run([binary, '--config', str(profile), *args, '--json'],
                          env=env, text=True, capture_output=True, timeout=90)


def test_live_group_discovery_and_source_through_cli_and_mcp(group_profile):
    _, profile = group_profile
    discovered = invoke(profile, 'discover', 'services')
    assert discovered.returncode == 0, discovered.stderr
    assert json.loads(discovered.stdout)
    uri = '/sap/bc/adt/oo/classes/cl_abap_typedescr/source/main'
    source = invoke(profile, 'source', 'read', uri)
    assert source.returncode == 0, source.stderr
    assert 'cl_abap_typedescr' in source.stdout.lower()
    mcp = McpProcess(os.environ['ERPL_ADT_BINARY'], profile)
    try:
        assert 'cl_abap_typedescr' in mcp.call('adt_read_source', {'uri': uri}).lower()
    finally:
        mcp.close()


@pytest.mark.parametrize('failure', ['unknown-group', 'wrong-system', 'unavailable-server', 'wrong-partner', 'wrong-user'])
def test_live_group_failures_reject_the_request(group_profile, failure):
    document, profile = group_profile
    connection = document['connection']
    if failure == 'unknown-group':
        connection['logon_group'] = 'ERPLNO116'
    elif failure == 'wrong-system':
        connection['system_id'] = 'ZZZ'
    elif failure == 'unavailable-server':
        connection['message_server_service'] = '1'
    elif failure == 'wrong-partner':
        connection['snc_partner'] = 'p:CN=ERPL-NOT-THIS-SYSTEM'
    else:
        connection['user'] = 'ERPLNO116'
    profile.write_text(json.dumps(document))
    result = invoke(profile, 'discover', 'services')
    assert result.returncode != 0, result.stdout
    assert 'error' in (result.stdout + result.stderr).lower()
    if failure == 'wrong-system':
        assert 'system ID' in result.stdout + result.stderr
    elif failure == 'wrong-user':
        assert 'authenticated identity' in result.stdout + result.stderr

