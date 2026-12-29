# Message-server connections with SNC

Use a message server and logon group when your SAP connection is load balanced.
The message server selects an application server; erpl-adt then authenticates to
that server using SNC and sends ADT requests through RFC. No Basic password is
needed. Your SNC provider, credentials and SAP user mapping must already work.
SAP crypto is supplied separately by your administrator, not bundled with erpl-adt.

```yaml
connection:
  auth: snc
  message_server_host: message.example.com
  message_server_service: "3601"
  system_id: PRD
  logon_group: PUBLIC
  client: "040"
  language: EN
  snc_library: 'C:\Program Files\SAP\FrontEnd\SecureLogin\lib\sapcrypto.dll'
  snc_partner: 'p:CN=your-system'
  snc_qop: "9"
```

The library path and SNC partner above are examples: use the actual 64-bit
provider and partner identity from your working SAP connection. Linux commonly
uses `libsapcrypto.so`. Preserve provider environment such as `SECUDIR` if your
credential setup needs it. An optional `user` asserts the expected mapped SAP
user; it does not provide a password or select another identity.

```sh
erpl-adt doctor --config group.yaml --json
erpl-adt --config group.yaml discover services
erpl-adt --config group.yaml source read /sap/bc/adt/oo/classes/cl_abap_typedescr/source/main
erpl-adt profile import group.yaml --name PRD
erpl-adt --profile PRD discover services
erpl-adt --profile PRD mcp
```

For an existing SAP UI landscape, `landscape import` resolves the service's
`msid` against its `Messageserver` entry and preserves the group, system ID,
client, language and SNC settings. Supply the provider explicitly, as with a
direct SNC import. See [landscape import](landscape.md) for destination UUIDs
and the explicit local include-root option. Source landscape files are not changed.

The equivalent flags are `--message-server-host`, `--message-server-service`,
`--message-server-sid` and `--logon-group`. Environment variables are
`SAP_MESSAGE_SERVER_HOST`, `SAP_MESSAGE_SERVER_SERVICE`,
`SAP_MESSAGE_SERVER_SID` and `SAP_LOGON_GROUP` (also supported with the
`ERPL_ADT_` prefix). `--system-id` remains an export option, not a connection flag.

## Selection and limitations

- Supply all four route fields together at the same precedence level. Flags
  override environment, which overrides the selected profile. A partial override
  fails rather than mixing destinations. Higher-priority direct `--host` settings
  can replace a group route; ambient environment hosts cannot replace a saved
  group route. The same source cannot specify both routes. A system number that is
  only in the environment (`SAP_SYSNR`) is ignored when a group route is used.
- Do not add `host` or `sysnr` to a group connection. HTTP ports and HTTPS flags
  do not control this RFC route. The message-server service must be an explicit
  numeric TCP port; service aliases such as `sapmsPRD` are not resolved.
- The supported message-server protocol currently limits group names to **10
  printable ASCII characters**, without surrounding spaces. Longer names fail
  before connecting. Hostnames use DNS labels or bracketed IPv6 addresses;
  URLs, SAProuter strings and underscore-containing names are rejected.
- The nominated application-server hostname must resolve and be reachable from
  the machine running erpl-adt. Container/NAT setups may need administrator DNS
  configuration. The client never substitutes a different host automatically.
- The SNC partner stays exactly as configured, irrespective of the server
  selected by the message server. SNC verifies that peer before logon. The SAP
  system ID and optional mapped user are checked before ADT operations.
- Selection, authentication and identity failures stop the operation. There is
  no direct-server/password fallback or automatic retry against another server.
  Connect timeouts bound each message-server socket operation, not the total
  elapsed selection time. A single-server test does not prove multi-server failover.

For diagnostics, run `doctor --config group.yaml --json` and follow the
[tracing guide](reporting-issues.md). Report which stage failed, the erpl-adt version and
whether the same destination works in SAP GUI/Eclipse. Review traces before
attaching them to an issue; never attach provider credentials, keys or passwords.

## Live acceptance

Set `SAP_MESSAGE_SERVER_TEST_CONFIG` to a profile for a controlled system and
`ERPL_ADT_BINARY` to the built binary. The selected hostname must resolve in its
execution environment. Run:

```sh
uv run --project test/integration_py pytest -v test/integration_py/test_63_message_server_live.py
```

These tests execute real CLI and MCP reads through message-server selection and
SNC, then check unknown groups, unreachable message servers, wrong system IDs,
wrong SNC partners and wrong mapped users. They use the shared live-SAP test
lock and make no repository changes. Multi-server balancing and failover need a
separate multi-server environment.

Offline factory tests additionally verify that group routing sends no direct-server
parameters or password and does not retry the factory after failure. Live errors
verify rejection; they do not by themselves prove the absence of every network attempt.

Deployment records are scoped to the configured route, including its group and
client, using a fixed-length filesystem-safe key. Two different routes to the
same SAP system keep separate local histories, just as different direct host
aliases do. Use one consistent profile for a deployment workspace; do not rely
on local history to detect changes made through another route or workspace.
