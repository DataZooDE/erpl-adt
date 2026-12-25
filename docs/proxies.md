# HTTPS through enterprise proxies

HTTP proxy routing is explicit. The default remains `direct`; `HTTP_PROXY`,
`HTTPS_PROXY`, `ALL_PROXY` and `NO_PROXY` are not read. RFC/SNC connections do not
use HTTP proxies. Message-server routing is a separate feature.

Use HTTPS when routing ADT through a proxy. The CLI opens a CONNECT tunnel and
validates the SAP server certificate inside it. Active proxy routing rejects
`--insecure`; configure the correct CA trust instead. Basic SAP credentials, SAP cookies
and client certificates belong to that protected destination connection. They are
not sent as proxy credentials. There is no automatic direct retry if a proxy fails.
System/PAC modes reject `--insecure` before route discovery, even if the resolved
route would be direct; an explicit `proxy_bypass` match is the exception.

## An explicit proxy (all platforms)

```yaml
connection:
  host: sap.example.com
  port: 443
  https: true
  client: "040"
  auth: basic
  user: YOUR_SAP_USER
  password_env: SAP_PASSWORD
  proxy_mode: explicit
  proxy_url: http://proxy.example.com:3128
  proxy_bypass: "localhost,127.0.0.1,.internal.example.com"
```

`proxy_url` requires an HTTP proxy authority with an explicit numeric port.
URLs containing credentials, paths, queries or fragments are rejected. For IPv6,
use `http://[::1]:3128`. HTTPS connections *to the proxy itself*, SOCKS and
SAProuter strings are not supported.

If the proxy requires Basic authentication, add these fields and set the named
environment variable in the process launching the CLI or MCP server:

```yaml
  proxy_user: YOUR_PROXY_USER
  proxy_password_env: CORPORATE_PROXY_PASSWORD
```

Only the variable name is saved in a profile. It must be exactly `PROXY_PASSWORD` or end
in the uppercase suffix `_PROXY_PASSWORD` (for example `CORPORATE_PROXY_PASSWORD`
or `corp_PROXY_PASSWORD`). The prefix may contain lowercase letters. This dedicated
namespace prevents a profile from using unrelated SAP or service-token variables
as proxy credentials. Proxy and SAP passwords are separate.
Proxy Basic authentication travels to the HTTP proxy before the TLS tunnel starts;
use it only on a network where your organization's proxy policy permits it.
Integrated proxy authentication (Kerberos/NTLM) is not supported. A 407 is reported
as a proxy authentication failure rather than a rejected SAP login.

The same explicit proxy works with PEM client certificates or Windows certificate
store authentication. Keep the usual `auth: x509` and certificate fields. TLS
verification remains enabled; install the appropriate trust or configure a PEM CA
for the portable transport. Windows certificate authentication uses Windows trust.

The native Windows certificate-store transport cannot reliably force loopback
SAP destinations (`localhost` or loopback IP addresses) through a proxy: WinHTTP
can bypass the proxy internally. erpl-adt therefore rejects active proxy routing
to these destinations rather than silently connecting directly. Use the real SAP
hostname for a proxied connection, or deliberately choose `proxy_mode: direct`
or a matching `proxy_bypass` entry for local access. This restriction does not
apply to the portable transport used by Basic and PEM authentication.

PAC/WPAD resolution also rejects loopback targets before evaluating the script,
because Windows can silently bypass the proxy at that stage. For a local SAP
system, use an explicit `proxy_bypass` entry or `proxy_mode: direct`.

## Windows system settings and PAC

The native Windows certificate-store transport also supports:

```yaml
connection:
  host: sap.example.com
  port: 443
  https: true
  client: "040"
  auth: x509
  client_certificate_thumbprint: YOUR_40_HEX_CHARACTER_THUMBPRINT
  proxy_mode: system
```

`system` reads the current Windows user's Internet proxy configuration, using its explicit PAC URL first, then a configured manual HTTPS proxy,
then auto-detection when neither is configured. It does not read another user's browser
session or cookies. An explicitly configured direct system route is allowed.
A failed configuration lookup, PAC download or PAC execution is an error.

To select a PAC file explicitly, replace the last field with:

```yaml
  proxy_mode: pac
  proxy_pac_url: https://configuration.example.com/proxy.pac
```

PAC URLs cannot contain credentials. PAC retrieval does not automatically use your
Windows credentials. The resolver selects the first PAC result, which must be an
HTTP proxy or `DIRECT`; it does not try subsequent entries after failure. Resolution
has a connection-timeout bound. PAC sees only `https://host:port/`, never ADT
paths or query terms. The selected route (or resolution failure) is cached for
the transport lifetime, keeping stateful operations on the same route. Restart
the CLI/MCP connection to pick up changed system or PAC settings.

System/PAC modes require Windows certificate-store authentication. Other platforms,
Basic authentication and PEM identities must use `explicit` or `direct` mode;
unsupported combinations are rejected before connecting.

## Bypass and precedence

`proxy_bypass` is a comma-separated string. Supported entries are:

- `sap.example.com`: exact hostname, case-insensitive.
- `.example.com`: the domain itself and its subdomains, with a domain boundary.
- `127.0.0.1` or `[::1]`: exact IP literals.
- `<local>`: names without a dot or colon.

There are no wildcard, CIDR or port patterns. Explicit bypass selects a direct
connection; it is not a response to proxy failure. Windows static system bypass
settings support host patterns with `*` and `<local>`; `?` is treated literally. Entries containing a
scheme or port are not supported and do not select a bypass; use a host pattern or
an explicit `proxy_bypass` entry instead.

Proxy settings are one configuration unit. Any proxy command-line flag replaces
all proxy environment/profile fields; any dedicated proxy environment variable
replaces all saved proxy fields. Supply the complete desired proxy configuration at
the selected source. This prevents stale proxy URLs or credentials surviving a
mode change. Precedence is flags, dedicated environment, then selected profile/YAML.

All six YAML keys have corresponding flags (`--proxy-mode`, `--proxy-url`,
`--proxy-bypass`, `--proxy-pac-url`, `--proxy-user`, `--proxy-password-env`) and
`SAP_` or `ERPL_ADT_` environment variables (for example `SAP_PROXY_MODE`).
To override a saved proxy for one invocation, use `--proxy-mode direct`.

## Verify and use from CLI or MCP

```sh
erpl-adt profile import connection.yaml --name CORPORATE
erpl-adt profile effective --profile CORPORATE --json
erpl-adt doctor --profile CORPORATE
erpl-adt discover services --profile CORPORATE
erpl-adt source read /sap/bc/adt/oo/classes/cl_abap_random/source/main --profile CORPORATE
erpl-adt mcp --profile CORPORATE
```

A saved profile does not prove connectivity. Run doctor and a harmless read with the
same environment that will launch MCP. Use named profiles or `--config`; legacy
`login` refuses proxy settings instead of silently dropping them.

When reporting an issue, include version/platform, proxy mode, whether the failure
is PAC resolution, CONNECT/407, TLS verification or SAP authentication, and a
sanitized doctor result. Do not attach proxy passwords, authorization headers,
client keys or an unreviewed PAC script. Follow the existing tracing and GitHub
issue-reporting instructions for diagnostics.

## DuckDB extension downloads

The catalog uses DuckDB extensions that are not part of the binary. They are fetched over HTTP, not by the SAP
connection, so the `proxy_*` settings above do not apply to them; DuckDB uses the `HTTP_PROXY` environment variable
(`http://[user:password@]host:port`).

| Extension | From | When | Without it |
|-----------|------|------|------------|
| `fts` | `extensions.duckdb.org` (with DuckDB's mirror as fallback) | first command that writes a catalog (`sync`, `build --db`, `annotate`, starting `webui`) | search matches names, parts of names and typos, without full-text ranking |
| `vss` | same | same | no vector and hybrid search |
| `anofox_visualization` (BSL-1.1) | `community-extensions.duckdb.org` | first lineage diagram | the diagram has no SVG; nodes and edges are answered |

They are kept in `~/.duckdb/extensions` (some 70 MB) and loaded from there without any request. Commands that only
read (`search`, `stats`, `get`, `export`) never download. A download waits 3 seconds to connect and 5 seconds for
data, is not retried, and after a failure is not tried again by that process for 10 minutes.

- `ERPL_ADT_NO_EXTENSION_INSTALL=1` switches all downloads off.
- `ERPL_ADT_DUCKDB_EXTENSION_DIR` keeps the extensions elsewhere. For a machine without internet access, copy that
  directory (`~/.duckdb/extensions`) from a machine of the same platform and erpl-adt version.
- `ERPL_ADT_DUCKDB_EXTENSION_REPOSITORY` installs from an internal mirror of the repository layout instead.

## Acceptance coverage

The regression tests run actual CLI/MCP processes through a controlled CONNECT
proxy and inspect both CONNECT headers and TLS destination headers. They cover
credential separation, bypass, rejected tunnels, preserved TLS verification and
client-certificate authentication. Windows native acceptance additionally exercises
system settings and PAC in an isolated test account with temporary certificates.
Native Windows proxy tests use a non-loopback SAP hostname; a localhost connection
cannot establish that WinHTTP used the requested proxy. Portable transport tests
can use loopback destinations through the controlled proxy.

Live SAP acceptance is separate: `test/integration_py/test_66_proxy_live.py` uses an
explicit opt-in profile to perform discovery and source reads against real A4H.
Local protocol fixtures alone do not establish enterprise or real SAP acceptance.
