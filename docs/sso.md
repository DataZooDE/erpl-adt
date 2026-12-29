# Passwordless SAP connections

Select the transport explicitly with `--auth x509` or `--auth snc`. Both modes
use SAP's mapped user identity; `--user` optionally asserts the expected user.
They never fall back to a Basic password, including an ambient `SAP_PASSWORD`.
A browser downloading discovery without a prompt does not identify its
mechanism: a cached certificate selection, HTTP Negotiate, or an existing
browser session can all produce that observation. Browser cookie import is not
supported.

## HTTP Negotiate / Kerberos

Available from `v2026.12.03`. Controlled HTTPS test
servers backed by an isolated MIT Kerberos realm exercise actual CLI, MCP and
`doctor` commands; those servers are not SAP. The successful real-SAP evidence is
Linux, native macOS and native Windows CLI/MCP reads and doctor checks against local A4H with the explicit TLS
server-authentication policy below. No successful real-SAP run of the default
`kerberos-mutual` policy has been recorded: the client rejects A4H's missing final
Kerberos proof. Details are in the [acceptance record](development/http-negotiate-118.md).
This is separate from the X.509 and RFC/SNC paths below.

Use the Kerberos ticket of the process running erpl-adt. Obtain a ticket through
your organization's normal login tooling before starting the CLI or MCP server.
The provider depends on the platform:

| Platform | Credential source and runtime | Acceptance evidence |
| --- | --- | --- |
| Linux | Existing MIT credential cache; loads `libgssapi_krb5.so.2` on demand. Other authentication modes do not require that runtime. | Controlled Kerberos/HTTPS tests and real A4H reads with the explicit TLS policy. |
| macOS | Statically linked MIT Kerberos reads the native `API:` cache through the system Kerberos framework. No separate Homebrew Kerberos runtime is required. | Native cache/provider tests and real A4H CLI/MCP reads using an Apple `API:` cache and the explicit TLS policy. |
| Windows | The system Kerberos SSPI package uses the current process/thread logon context. A local Windows account alone does not establish a usable enterprise Kerberos identity. | SSPI contract tests and real A4H CLI/MCP reads from an isolated Kerberos logon using the explicit TLS policy. |

On Linux and macOS, `klist` shows the selected tickets. On macOS, `/usr/bin/klist -l`
lists native identities and `/usr/bin/kswitch -p user@REALM` selects one. A new
security context observes that selection; it does not change an already
authenticated SAP session's pinned identity. Restart MCP after deliberately
switching the SAP identity. Windows uses the logon context of the process running
MCP, which can differ from your interactive browser's context.

The client does not
prompt for a password, acquire credentials from a client keytab, delegate your
credentials, select NTLM, or fall back to Basic authentication. A browser's cookies
and SSO session are not transferred to the CLI.

Configure the service principal explicitly; its hostname/realm spelling is
preserved and is not rewritten through reverse DNS. This example retains the
strict default policy, which has only passed against controlled test servers.
For the policy tested with A4H, add the fields in
[Explicit TLS server authentication](#explicit-tls-server-authentication-development).

```yaml
connection:
  host: sap.example.test
  port: 443
  https: true
  client: "040"
  auth: negotiate
  kerberos_principal: HTTP/sap.example.test@EXAMPLE.TEST
  # Optional when the enterprise CA is not in the default trust store:
  ca_certificate: /path/to/enterprise-ca.pem
  # Optional assertion of the SAP user to which Kerberos maps:
  user: MARCEL
```

```sh
erpl-adt --config adt.yaml doctor --json
erpl-adt --config adt.yaml discover services
erpl-adt --config adt.yaml mcp
```

The principal is also accepted as `--kerberos-principal` or
`ERPL_ADT_KERBEROS_PRINCIPAL` (`SAP_KERBEROS_PRINCIPAL` is an alias). A higher-priority
host, port or HTTPS override requires an explicit principal at the same or higher
priority. `profile effective --json` shows the principal and its source. Saved
login and named profiles retain settings, but `--session-file` and the session
import/export API are unsupported: keep a lock/write/unlock workflow in one MCP
process.

By default, verified HTTPS, a Kerberos-only mutually authenticated exchange, and
TLS channel binding are mandatory. The client authenticates with a safe systeminformation
GET before application requests, then checks the mapped SAP user and client.
The mutual policy currently uses Kerberos-only SPNEGO tokens on Linux/macOS and
raw Kerberos tokens from the Kerberos SSP on Windows. The TLS policy uses raw
Kerberos on every platform. These wire formats are not interchangeable for every
server; Linux test results do not prove Windows interoperability.
It carries routing/security cookies across the exchange and pins subsequent
requests to that verified certificate binding. A failed write is never retried
as part of authentication. After a stateless authentication failure, the next
independent MCP operation may obtain fresh process credentials and must recheck
the original SAP identity. HTTP 401 recovery passed controlled tests and a real
A4H test that logged off the server session and deliberately removed its
supplemental SSO cookie from one request. The same MCP process then acquired a
fresh Kerberos context and resumed reads. Natural session-timeout recovery has
not been observed; this test deliberately injected credential loss. The first
read receiving HTTP 401 fails and is not replayed
automatically. For a stateless session, retry that read as a new MCP tool call
after checking the authentication error. Valid process credentials are still
required. Stateful authentication loss retains the failed
context; a new session and verification of outstanding SAP locks may be required.
Retrying reads while still stateful cannot recover the session. Leave the lock
workflow through `adt_unlock`, or restart MCP and verify outstanding SAP locks.
No automatic recovery claims that those locks were released. If logoff keeps
failing, restart the MCP process and verify outstanding SAP locks before resuming;
restarting the client itself does not release a server-side lock.

For diagnostics use `-vv` on `discover services`; authentication tokens and
security cookies remain redacted. Keep `doctor` free of verbose/raw tracing so its
report stays sanitized. Follow the issue-reporting guidance in
[the tracing guide](reporting-issues.md); do not attach credential caches, keytabs or tokens.

### Explicit TLS server authentication (development)

The tested local A4H system omits the final Kerberos proof even after accepting the
user's ticket. The default `negotiate_server_auth: kerberos-mutual` rejects that
response; successful mutual authentication against a real SAP system remains unproven.
An experimental, explicit alternative uses TLS to authenticate the server and
one-token Kerberos to authenticate the client. Linux and native macOS CLI/MCP
discovery and source reads have passed against a local A4H system configured with
a controlled Kerberos realm. This does not establish compatibility with every SAP
system or the native Windows credential provider.

To select it, add these fields to the HTTPS Negotiate connection above:

```yaml
  negotiate_server_auth: tls
  ca_certificate: /path/to/trusted-sap-ca.pem
  user: MARCEL
  client: "040"
```

All three trust/identity fields are required explicitly. Use a CA bundle you trust
for this SAP endpoint. System trust alone, HTTP and `--insecure` are refused. The
client checks SAP's returned user and client before allowing application requests.
There is no automatic fallback from mutual authentication. A bare HTTP 200 without
the required completed Kerberos context and matching SAP identity is insufficient.

The policy also accepts `--negotiate-server-auth tls`. Environment variables cannot
select this policy: use the flag or a deliberately selected configuration/profile.
In TLS mode, CA trust, the expected SAP user/client and the Kerberos principal must
also come from explicit flags or that configuration/profile. Environment overrides
for these settings are rejected, even when they match the configured value.
Named profiles preserve it; legacy `.adt.creds` cannot authorize it, and `login`
rejects the policy flag with guidance to use profiles. When overriding
host, port or HTTPS at higher precedence, restate the policy, principal, CA bundle,
expected user and client using explicit flags. `profile effective --json` shows the
resolved policy and its source.

Doctor reports the selected server-authentication policy, whether Kerberos mutual
authentication was established, and that SAP channel-binding enforcement is
unverified. CLI/MCP diagnostics also identify TLS-only server authentication after
a successful login. Quiet logging can suppress that diagnostic; use `doctor --json`
to inspect the authentication checks independently of log verbosity. This mode does not prove that the TLS endpoint holds the SAP
Kerberos service key. Sending channel-binding data does not prove SAP enforced it;
trusting a TLS-inspection CA can therefore expose the ticket to that intermediary.

## HTTPS with a client certificate

The SAP ICM must trust the client certificate and map it to a user in the chosen
client. Use an HTTPS endpoint, even when discovery advertises an HTTP URL.
The client rejects cross-origin endpoints and TLS downgrades.

```yaml
connection:
  host: sap.example.com
  port: 443
  https: true
  client: '040'
  auth: x509
  client_certificate: /secure/client-chain.pem
  client_key: /secure/client.key
  ca_certificate: /secure/company-ca.pem
```

```sh
erpl-adt discover services --config connection.yaml
erpl-adt mcp --config connection.yaml
```

The certificate file may contain its intermediate chain. The PEM key must be
unencrypted; protect its filesystem permissions. Encrypted PEM keys are
rejected without prompting. The CA bundle is optional when the server is
already trusted. Avoid `--insecure` outside disposable test systems.

On Windows, a certificate with a protected/non-exportable private key can be
selected from the current user's `MY` store:

```sh
erpl-adt discover services --host sap.example.com --port 443 --https \
  --client 040 --auth x509 --client-certificate-thumbprint SHA1_THUMBPRINT
```

This uses WinHTTP and the Windows key provider. Do not combine a thumbprint
with PEM key/certificate/CA options; Windows uses its own server trust store.
The certificate must be available to the account running the process. Native
Windows test coverage uses a non-exportable key; a particular Secure Login
Client installation still needs its own acceptance test.

## RFC tunnel with SNC SSO

Release archives and Python wheels include statically linked RFC/SNC support
through erpl-proto. They need no SAP NW RFC SDK or separate erpl-proto library.
The operator supplies an SNC mechanism library and an initiating
credential, and SAP must trust/map that identity. No password is required.

```yaml
connection:
  host: sap.example.com
  client: '040'
  auth: snc
  sysnr: '00'
  snc_library: /opt/sapcrypto/libsapcrypto.so
  snc_partner: 'p:CN=SAPSERVER'
  snc_qop: '9'
```

Use the same CLI/MCP commands with this profile. Configure the credential
location as required by the mechanism (for CommonCryptoLib, typically
`SECUDIR`). `snc_name` is optional: omission selects the mechanism's default
initiating credential. QoP 1, 2, 3 and 9 are supported; 9 requires privacy, and
policy-dependent QoP 8 is rejected. Negotiated protection must meet the
requested level. HTTPS certificate options are invalid for this transport.

Each RFC connection owns the ADT stateful context. Keep lock/write/unlock
operations in one MCP process. HTTP cookie session files are not supported
for RFC. Destinations use a direct application server (`host` plus `sysnr`) or a
[message server and logon group](message-server.md). A new
independent MCP tool call can recover after a failed operation;
mutations are never replayed automatically.

## RFC diagnostics

Add a top-level `tracing` section to an explicitly selected YAML profile:

```yaml
tracing:
  rfc_wire: true
  rfc_invoke: true
  rfc_abi: false
  rfc_stubs: false
```

Run a single read-only reproduction in PowerShell 7 or newer:

```powershell
.\erpl-adt.exe discover services --config .\connection.yaml `
  1> .\discovery-output.txt 2> .\erpl-snc-trace.log
```

`rfc_wire` records RFC protocol records; it does not trace every early gateway
or SNC provider handshake step. `rfc_invoke` records function calls and outcomes.
`rfc_abi` adds selected field-access/conversion diagnostics, and `rfc_stubs`
reports unimplemented compatibility calls. All output goes to stderr, including
when running MCP; stdout remains reserved for command results or JSON-RPC.

Settings are applied once at process startup, before connecting. Explicit
`true` enables the matching `SAPRFC_TRACE_WIRE`, `SAPRFC_TRACE_INVOKE`,
`SAPRFC_TRACE_ABI`, or `SAPRFC_TRACE_STUBS` environment switch; explicit `false`
disables it even if inherited. Omitted settings preserve existing environment
switches. Unknown `tracing` keys and non-boolean tracing values are errors. Tracing is never enabled
from saved `.adt.creds` credentials. Restart the process after changing settings.

Set the switches to `false` after reproducing the problem. Known sensitive fields
are redacted, but traces can still contain payloads and identifiers; review them
before sharing privately. Include the binary version and reproduction time.
For capture commands, MCP handling, and what belongs in a public GitHub report,
follow the [issue reporting and trace guide](reporting-issues.md).

## Saving settings

`erpl-adt login` accepts the same explicit authentication flags and saves
certificate and destination references in `.adt.creds`, without copying private keys
or saving an SSO password. Certificate/key/CA paths are stored as absolute paths;
an explicit `--insecure` choice is also saved. Command flags override environment
variables, which override the selected profile and defaults. `--config` selects
a YAML profile in place of `.adt.creds`. SNC library selection must remain explicit
as described below.
For Basic authentication, YAML `password_env` remains supported.

An X.509 cookie session file is bound to the origin, SAP client and certificate
identity. Legacy/unbound or mismatched files are rejected. Use separate
session files for separate identities. After certificate replacement, start a new
session file; do not reuse cookies bound to the old identity. A rejected file is
not silently replaced, because it may still own a lock.
Session saves replace the file atomically. If saving fails, the command reports
the failure and retains responsibility for closing its SAP session. A source-write
error at this stage explicitly says the source was already written; read it back
before retrying. The session file's directory must be writable so the temporary
file can be created and renamed into place.

## Building and validating

Downloaded release binaries already include RFC/SNC. The default source build
includes HTTPS certificate support and leaves RFC disabled so contributors can
build without private-repository access. To build RFC support from source,
obtain authorized access to the pinned private erpl-proto revision and install
the Rust toolchain specified in `cmake/ErplProto.cmake`:

```sh
cmake -S . -B build -DERPL_ADT_WITH_RFC=ON \
  -DFETCHCONTENT_SOURCE_DIR_ERPL_PROTO=/path/to/pinned/erpl-proto
cmake --build build
```

An offline build additionally needs the pinned Rust toolchain and all Cargo crates
already cached; providing the source directory alone is insufficient.

The owner of erpl-proto has approved linking it into erpl-adt, including the
static linking used by RFC-enabled builds. The dependency retains its BSL 1.1
license; this approval does not relicense its source. Neither SAP crypto
libraries nor SAP SDK binaries are bundled.

Offline usage tests run the actual CLI and MCP binaries against a local mTLS
server. Live acceptance runs the actual MCP binary against SAP, verifies the
mapped identity, discovery/search, Unicode class creation/write/activation,
recovery after rejected writes, deletion, and lock cleanup on process exit.

```sh
ERPL_ADT_BINARY=/path/to/erpl-adt uv run --project test/integration_py pytest -q \
  test/integration_py/test_54_sso_protocol.py \
  test/integration_py/test_54_sso_lifecycle.py test/integration_py/test_54_profile_usage.py
SAP_X509_TEST_CONFIG=/secure/x509.yaml SAP_SNC_TEST_CONFIG=/secure/snc.yaml \
  ERPL_ADT_BINARY=/path/to/erpl-adt uv run --project test/integration_py pytest -q \
  test/integration_py/test_55_sso_live.py
```

Live tests skip a mode whose profile is absent; a skip is not acceptance
coverage. The controlled Linux A4H tests do not establish the authentication
mechanism or compatibility of an unobserved customer installation.

### Connection profile precedence and switching authentication

Explicit flags override environment variables, which override the selected connection profile.
`--config <file>` selects that YAML profile instead of the implicit `.adt.creds` file;
no saved settings are mixed into an explicitly selected profile. YAML `https` and
`insecure` use YAML boolean parsing (for example `true`, `True`, `yes` and `on`).
Invalid boolean values are rejected rather than silently selecting HTTP.

Changing `--auth` while using `.adt.creds` retains destination settings but discards
credentials and the expected user from the previous authentication mode. Switching
to SNC also discards saved HTTP TLS settings. Selecting a Windows certificate
thumbprint replaces an inherited PEM identity and discards saved custom CA trust
because native certificates use the Windows trust store. Conversely, explicitly
selecting a PEM certificate/key replaces an inherited Windows thumbprint.
Explicitly supplied incompatible
settings still produce an error, except SNC settings that are only in the
environment: without `--auth snc` they are ignored. An explicit `--user` or `SAP_USER`/`ERPL_ADT_USER`
continues to assert the expected SAP identity in either SSO mode.

A project-local `.adt.creds` file cannot authorize loading an SNC native library.
Supply the library through `--snc-library`, `ERPL_ADT_SNC_LIBRARY`/`SAP_SNC_LIBRARY`,
or `snc_library` in a YAML file explicitly selected with `--config`. This also applies
after saving an SNC login: only the destination is saved, and the library must come
from one of those deliberate sources. Only select configuration files and libraries
you trust.

Windows certificate thumbprints may include spaces and the invisible left-to-right
mark copied by Certificate Manager. These display characters are removed; all
remaining characters must form a 40-digit hexadecimal thumbprint.

### Long-running MCP sessions and certificate renewal

MCP initialization and local catalog tools do not require a live SAP connection.
Authentication happens before the first SAP operation. If a connection or identity
check fails, a later independent tool call can try again; failed mutations are
never replayed automatically. Healthy sessions reuse their verified identity.
Both SSO transports pin the first verified SAP user for the process, even when
`--user` is omitted. A later mapping to a different user blocks the operation;
start a new process after deliberately changing the mapping.

PEM identities are checked for replacement at the next independent SAP operation.
A replacement must load and validate before the old server session is closed;
then new cookies and a fresh mapped-identity check are required. Rotate certificates
before expiry. If SAP refuses cleanup of the old session, recovery fails closed
rather than discarding a possibly live lock or reusing old cookies with a new key.
A transient certificate/key read failure blocks requests. Restoring the same
identity allows recovery without discarding the existing session or its locks.

Windows certificate selection remains pinned to the configured thumbprint. After
renewal to a different thumbprint, update the configuration and restart MCP. This
release does not automatically select certificates by subject, prompt for smart-card
PINs, or infer a Secure Login Client enrollment profile. Native requests use direct
WinHTTP connections; proxy/PAC routing is not configured by this transport.

### TLS certificate names

For HTTPS connections using the OpenSSL transport (Basic, PEM X.509 or HTTP
Negotiate), DNS certificate names match regardless of letter case. A DNS Subject
Alternative Name takes precedence over Common Name. An IP address must appear as
an IP Subject Alternative Name; a numeric Common Name or DNS entry is insufficient.
For older SAP certificates without a DNS SAN, a matching DNS Common Name remains
supported. Wildcards match one complete leftmost label, not a partial label or
multiple subdomains. Use canonical IP addresses, including brackets around IPv6
addresses in connection host settings.

Certificate verification errors distinguish a hostname/IP mismatch from a trust-chain
failure. Fix the hostname or install the appropriate CA certificate; do not disable
TLS verification to work around an identity mismatch. Windows certificate-store
connections use Windows' native certificate verification.
