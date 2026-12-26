# First successful CLI and MCP connection

Start with a connection profile, verify a read, then configure your MCP client.
Saving a login does not contact SAP, and MCP initialization alone does not prove
SAP access. The commands below perform discovery and read one existing object;
they do not edit ABAP code or release transports.

## Install and choose authentication

This walkthrough requires `v2026.12.03` or later; the named-profile route for
desktop apps and Codex in [Connect your MCP client](#connect-your-mcp-client)
requires `v2026.12.05`. Earlier releases do not contain
the `profile` and `setup` commands used below, or the TLS hostname-verification
correction.

Install it with `uv tool install erpl-adt` (`uv tool upgrade erpl-adt` for an
existing installation), or extract the archive for your platform from the
[latest release](https://github.com/DataZooDE/erpl-adt/releases/latest).
Keep the executable in a stable directory on PATH, or use its absolute path in
the setup below. On Linux/macOS, make an extracted binary executable with
`chmod +x /absolute/path/to/erpl-adt`. The release binaries are not signed.

Before entering any SAP credentials, run:

```text
erpl-adt --version
erpl-adt profile effective --help
erpl-adt setup verify-mcp --help
```

All three commands must succeed. Linux supports x86-64, macOS ARM64 (Apple Silicon; no Intel build), and Windows
x64. For managed/offline computers, obtain an approved build through your
organization's software process. Signing is tracked in
[issue #119](https://github.com/DataZooDE/erpl-adt/issues/119).

Choose the method your SAP administrator supports. A browser opening ADT without
a password prompt does not establish which authentication method it used.

| Available connection | Profile preparation |
| --- | --- |
| SAP user and password over HTTPS | Use `auth: basic`, `user` and `password_env` as below. |
| HTTPS client certificate | Use the [X.509 guide](sso.md), including the matching certificate/key or Windows certificate thumbprint and trusted server CA. |
| SAP GUI/Eclipse SNC connection | Use the [RFC/SNC guide](sso.md). The external SNC provider and a valid user identity are required; the SAP crypto library is not bundled. |
| Local SAP GUI landscape | [Import a connection](landscape.md), then check the resulting transport, host, client and authentication. Importing settings is not a successful login. |
| HTTP Negotiate (Kerberos) | Use the [Negotiate guide](sso.md#http-negotiate--kerberos) with an existing Kerberos ticket and an explicit service principal. Browser cookies cannot be imported. |

Direct Eclipse-project import is not supported. Use an absolute YAML path in the
steps below. [Named profiles](profiles.md) are an alternative for managing saved
destinations and native credential-store references. This walkthrough uses an
explicit YAML file rather than a selected default or a project's `.adt.creds`.

## Prepare one explicit profile

For Basic authentication, save this as `sap.yaml` at a stable absolute path and
replace the host, HTTPS port, SAP client and user with your actual destination:

<!-- acceptance:first-run:yaml -->
```yaml
connection:
  host: sap.example.com
  port: 44300
  https: true
  client: "040"
  auth: basic
  user: YOUR_SAP_USER
  password_env: ADT_PASSWORD
  # If your SAP CA is not in the default trust store:
  # ca_certificate: /absolute/path/to/trusted-sap-ca.pem
```

Use absolute paths for CA files, certificates, keys, SNC libraries and trace files.
On Windows, YAML single-quoted paths such as `'C:\SAP Profiles\sap-ca.pem'` avoid
backslash escapes. Keep the profile and generated reports private. Never put a
password, private key or token into an issue, a command-line argument or MCP JSON.
Use verified HTTPS for passwords outside a disposable local test environment;
do not use `--insecure` to fix trust errors.

In **Bash** (start `bash` first if your macOS terminal uses zsh), set the paths and
read a Basic password without adding it to history. Confirm `command -v erpl-adt`
returns an executable before continuing; `uvx` alone does not install one on PATH.

<!-- acceptance:first-run:bash-setup -->
```bash
ADT_BINARY="$(command -v erpl-adt)"  # Or an absolute extracted executable path.
ADT_PROFILE="$HOME/SAP Profiles/sap.yaml"
ADT_OBJECT=/sap/bc/adt/oo/classes/cl_abap_random
read -r -s -p 'SAP password: ' ADT_PASSWORD; printf '\n'; export ADT_PASSWORD
```

In **Windows PowerShell 5.1 or PowerShell 7**, use the corresponding paths.
If PowerShell still shows `>>` after pasting, press Enter once more:

<!-- acceptance:first-run:powershell-setup -->
```powershell
$ADT_BINARY = (Get-Command erpl-adt.exe -ErrorAction Stop).Source
$ADT_PROFILE = "$HOME\SAP Profiles\sap.yaml"
$ADT_OBJECT = '/sap/bc/adt/oo/classes/cl_abap_random'
& {
    $secret = Read-Host 'SAP password' -AsSecureString
    $pointer = [Runtime.InteropServices.Marshal]::SecureStringToBSTR($secret)
    try { $env:ADT_PASSWORD = [Runtime.InteropServices.Marshal]::PtrToStringBSTR($pointer) }
    finally { [Runtime.InteropServices.Marshal]::ZeroFreeBSTR($pointer); $secret.Dispose() }
}
```

Skip the password prompt for X.509/SNC. Environment variables are inherited by
child processes and are not an OS credential vault. For regular Basic use, see
`profile enroll` in the [profile guide](profiles.md); it requires an available,
unlocked native credential store and has no plaintext fallback.
That is a separate named-profile launch method; see the caveat in
[Connect your MCP client](#connect-your-mcp-client) before changing this walkthrough.

`CL_ABAP_RANDOM` is a standard example. If unavailable or unauthorized on your
system, set `ADT_OBJECT` to a known readable ADT object URI. Before continuing,
inspect `erpl-adt --config <absolute-profile> profile effective --json`: existing
`SAP_*` or `ERPL_ADT_*` environment settings can override a YAML destination.
In particular, `SAP_PASSWORD` and `ERPL_ADT_PASSWORD` override the profile's
`password_env` selection. Remove unintended overrides from the launching process.

## Verify from your working directory

Create or enter an empty working directory. Run the block for your shell. Reports
are written there, so inspect them locally before sharing anything. Every command
uses the explicit profile and the executable can live in a path containing spaces.

<!-- acceptance:first-run:bash -->
```bash
(
set -e
umask 077
trap 'echo "First-run check failed; inspect the reports in this directory." >&2' ERR
"$ADT_BINARY" --version > version.txt
"$ADT_BINARY" --config "$ADT_PROFILE" profile effective --json > effective.json
"$ADT_BINARY" --config "$ADT_PROFILE" doctor --json > doctor.json
"$ADT_BINARY" --config "$ADT_PROFILE" --json discover services > discovery.json
"$ADT_BINARY" --config "$ADT_PROFILE" --json object read "$ADT_OBJECT" > object.json
"$ADT_BINARY" setup verify-mcp --executable "$ADT_BINARY" --profile "$ADT_PROFILE" --object "$ADT_OBJECT" --timeout 30 --json > mcp-verification.json
"$ADT_BINARY" setup mcp --client claude-code --executable "$ADT_BINARY" --profile "$ADT_PROFILE" > mcp-client-preview.json
)
```

<!-- acceptance:first-run:powershell -->
```powershell
& {
    $previousEncoding = [Console]::OutputEncoding
    $utf8 = [Text.UTF8Encoding]::new($false)
    try {
        [Console]::OutputEncoding = $utf8
        function Save-AdtReport([string]$File, [string[]]$Arguments) {
            $lines = & $ADT_BINARY @Arguments
            $status = $LASTEXITCODE
            [IO.File]::WriteAllText((Join-Path $PWD.ProviderPath $File), ($lines -join "`n"), $utf8)
            if ($status -ne 0) { throw "First-run check failed; inspect $File" }
        }
        Save-AdtReport 'version.txt' @('--version')
        Save-AdtReport 'effective.json' @('--config', $ADT_PROFILE, 'profile', 'effective', '--json')
        Save-AdtReport 'doctor.json' @('--config', $ADT_PROFILE, 'doctor', '--json')
        Save-AdtReport 'discovery.json' @('--config', $ADT_PROFILE, '--json', 'discover', 'services')
        Save-AdtReport 'object.json' @('--config', $ADT_PROFILE, '--json', 'object', 'read', $ADT_OBJECT)
        Save-AdtReport 'mcp-verification.json' @('setup', 'verify-mcp', '--executable', $ADT_BINARY, '--profile', $ADT_PROFILE, '--object', $ADT_OBJECT, '--timeout', '30', '--json')
        Save-AdtReport 'mcp-client-preview.json' @('setup', 'mcp', '--client', 'claude-code', '--executable', $ADT_BINARY, '--profile', $ADT_PROFILE)
    } finally { [Console]::OutputEncoding = $previousEncoding }
}
```

Inspect `effective.json` for the intended host, user and client and their sources.
For the Basic example, `sources.password` should be `config:password_env`; an
environment password source indicates an override. Success means `doctor.json`
has `ok: true`, discovery contains ADT services,
`object.json` identifies the requested object, and `mcp-verification.json` has
`success: true` with successful initialization, discovery and object-read stages.
Changing working directories should not change those results. No `login` is
needed: legacy login saves a project-local `.adt.creds`, which is not the profile
used by this walkthrough.

## Connect your MCP client

Inspect `mcp-client-preview.json`: it contains an absolute executable, absolute
profile path and argument array, without copying the password. Follow the
[MCP setup guide](mcp-setup.md) to preview a merge into your client's configuration
and explicitly write it. Select `--client claude-desktop`, `agy` or `codex` for
those clients.

The client starts the server with its own environment. Claude Desktop started
from the Dock or Start menu, and Codex, do not pass on the `ADT_PASSWORD` you
exported in this shell. For those, enroll the profile with a stored password and
use `setup mcp --named-profile DEV`; check it with
`setup verify-mcp --named-profile DEV --clean-env`, which starts the server with
only what such a client passes on. Then ask the client to discover services and
read the same object. If the password is missing there, its tool calls say so.
See [the MCP setup guide](mcp-setup.md#the-client-does-not-get-your-terminals-variables)
and the [named-profile guide](profiles.md).

After password-based checks, remove the temporary environment value with
`unset ADT_PASSWORD` in Bash or `Remove-Item Env:ADT_PASSWORD` in PowerShell once
the required client process has been started from that shell and inherited it.
Clearing the parent environment
does not remove a copy already inherited by a child.

## Build a catalog and use it

With the profile verified, one command reads a package or BW InfoArea into a local file; searching it needs no SAP:

```bash
erpl-adt --profile DEV catalog sync catalog.duckdb --sid A4H --package ZMY_PACKAGE
erpl-adt catalog search catalog.duckdb "procurement"
erpl-adt catalog webui catalog.duckdb      # open the printed address
erpl-adt setup mcp --client claude-desktop --executable "$(command -v erpl-adt)" \
    --catalog-db "$PWD/catalog.duckdb" --write
```

The first write downloads the DuckDB `fts` and `vss` extensions; see
[what is downloaded from where](proxies.md#duckdb-extension-downloads), also for switching it off.

The [catalog guide](catalog-ui.md) explains the web UI and desktop app. See [Catalog](../README.md#catalog) for sync semantics, curation, export, connecting AI clients and
[sharing the web UI](../README.md#share-the-web-ui-safely).

## If a later operation fails

Use `doctor --capabilities --json` with the same explicit profile. Advertised
services and successful reads do not prove write permissions or every workflow.
For example, the abapGit ADT backend must be installed separately, and BW services
may be unavailable. Follow the [doctor guide](doctor.md) and
[trace and issue-reporting guide](reporting-issues.md). Review and sanitize a trace
before attaching it to GitHub; never attach credential files, cookies or keytabs.

Acceptance evidence and remaining coverage limits are recorded in the
[development test report](development/first-run-120.md).
