"""Verify the real Windows CLI creates credentials with a protected user-only ACL."""
import argparse
import base64
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def powershell(script, environment):
    encoded = base64.b64encode(script.encode('utf-16-le')).decode('ascii')
    environment = {key: value for key, value in environment.items() if key != 'PRIVATE_FILE_TEST_PASSWORD'}
    result = subprocess.run(['powershell.exe', '-NoProfile', '-NonInteractive',
                             '-EncodedCommand', encoded], env=environment,
                            capture_output=True, text=True, encoding='utf-8', errors='replace', timeout=30)
    assert result.returncode == 0, 'Windows ACL fixture command failed: ' + result.stderr
    return result.stdout.strip()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', type=Path, required=True)
    args = parser.parse_args()
    assert sys.platform == 'win32', 'This acceptance requires native Windows'
    binary = args.binary.resolve()
    with tempfile.TemporaryDirectory(prefix='erpl-private-file-') as directory:
        env = {key: value for key, value in os.environ.items()
               if not key.startswith(('SAP_', 'ERPL_ADT_', 'SAPRFC_TRACE_'))}
        env.update(DATAZOO_DISABLE_TELEMETRY='1', ERPL_PRIVATE_TEST_DIRECTORY=directory,
                   PRIVATE_FILE_TEST_PASSWORD='PLANTED_PRIVATE_FILE_114')
        powershell('''
$ErrorActionPreference = 'Stop'
$path = $env:ERPL_PRIVATE_TEST_DIRECTORY
$acl = Get-Acl -LiteralPath $path
$sid = New-Object System.Security.Principal.SecurityIdentifier('S-1-1-0')
$rule = New-Object System.Security.AccessControl.FileSystemAccessRule(
    $sid, 'FullControl', 'ContainerInherit,ObjectInherit', 'None', 'Allow')
$acl.AddAccessRule($rule)
Set-Acl -LiteralPath $path -AclObject $acl
$installed = (Get-Acl -LiteralPath $path).GetAccessRules($true, $false, [System.Security.Principal.SecurityIdentifier])
$everyone = @($installed | Where-Object { $_.IdentityReference.Value -eq 'S-1-1-0' -and
    $_.AccessControlType -eq 'Allow' -and
    ($_.InheritanceFlags -band [System.Security.AccessControl.InheritanceFlags]::ObjectInherit) -ne 0 })
if ($everyone.Count -eq 0) { throw 'Broad parent ACL fixture was not installed' }
''', env)
        for scenario in ('creation', 'replacement'):
            if scenario == 'replacement':
                powershell('''
$ErrorActionPreference = 'Stop'
$path = Join-Path $env:ERPL_PRIVATE_TEST_DIRECTORY '.adt.creds'
$acl = Get-Acl -LiteralPath $path
$sid = New-Object System.Security.Principal.SecurityIdentifier('S-1-1-0')
$rule = New-Object System.Security.AccessControl.FileSystemAccessRule($sid, 'FullControl', 'Allow')
$acl.AddAccessRule($rule)
Set-Acl -LiteralPath $path -AclObject $acl
$rules = (Get-Acl -LiteralPath $path).GetAccessRules($true, $true, [System.Security.Principal.SecurityIdentifier])
if (@($rules | Where-Object { $_.IdentityReference.Value -eq 'S-1-1-0' }).Count -eq 0) {
    throw 'Legacy broad file ACL fixture was not installed'
}
''', env)
            result = subprocess.run([str(binary), 'login', '--host', 'fixture.example.test',
                '--user', 'TEST', '--client', '040', '--password-env', 'PRIVATE_FILE_TEST_PASSWORD'],
                cwd=directory, env=env, capture_output=True, text=True, timeout=30)
            assert result.returncode == 0, 'CLI login fixture failed'
            assert 'PLANTED_PRIVATE_FILE' not in result.stdout + result.stderr
            metadata = json.loads(powershell('''
    $ErrorActionPreference = 'Stop'
    $acl = Get-Acl -LiteralPath (Join-Path $env:ERPL_PRIVATE_TEST_DIRECTORY '.adt.creds')
    $rules = @($acl.GetAccessRules($true, $true, [System.Security.Principal.SecurityIdentifier]) |
        ForEach-Object { @{sid=$_.IdentityReference.Value; type=$_.AccessControlType.ToString(); inherited=$_.IsInherited} })
    @{ protected=$acl.AreAccessRulesProtected; rules=$rules;
       owner=$acl.GetOwner([System.Security.Principal.SecurityIdentifier]).Value;
       user=[System.Security.Principal.WindowsIdentity]::GetCurrent().User.Value } | ConvertTo-Json -Depth 4 -Compress
    ''', env))
            assert metadata['protected'], f'Credential file inherits the broad parent ACL: {metadata}'
            assert metadata['owner'] == metadata['user'], f'Credential file owner differs from current user: {metadata}'
            assert isinstance(metadata['rules'], list), f'Unexpected ACL rule metadata: {metadata}'
            assert metadata['rules'] and all(rule['sid'] == metadata['user'] and
                rule['type'] == 'Allow' and not rule['inherited'] for rule in metadata['rules']), \
                f'Credential file grants access outside the current user: {metadata}'
            effective = subprocess.run([str(binary), 'profile', 'effective', '--json'],
                cwd=directory, env=env, capture_output=True, text=True, timeout=30)
            assert effective.returncode == 0, 'Protected saved credentials cannot be loaded'
            assert json.loads(effective.stdout)['connection']['user'] == 'TEST'
            assert 'PLANTED_PRIVATE_FILE' not in effective.stdout + effective.stderr
            assert not list(Path(directory).glob('.profiles-*.tmp')), 'Private temporary files remain'
            print(f'Windows CLI credential {scenario} uses a protected current-user ACL.', flush=True)


if __name__ == '__main__':
    main()
