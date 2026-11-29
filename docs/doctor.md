# Diagnose a connection

Run the read-only doctor before searching or changing ABAP objects:

```sh
erpl-adt doctor --config sap.yaml
erpl-adt doctor --config sap.yaml --json
```

The command uses the same connection resolution as other CLI commands: explicit
flags override environment settings, which override the selected YAML profile.
Without `--config`, the CLI can use `.adt.creds` from the current directory.
Selecting a YAML profile replaces that saved profile. With Basic authentication,
missing user/password settings fail before a network request; use `--password-env`
or choose a configured SSO mode. See [SSO configuration](sso.md)
for HTTPS certificate and RFC/SNC examples.

The doctor checks configuration, initializes the selected transport and requests
`/sap/bc/adt/discovery`. HTTP 200 alone is insufficient: the response must contain
an AtomPub service document with collections. Certificate and SNC sessions also
verify their mapped SAP identity. Basic authentication reports identity as
`unknown` because discovery alone does not independently confirm the username.
Discovery access does not establish permission to write objects, run tests or
release transports.

The doctor creates no SAP objects and saves no credentials. Normal session cleanup
can issue a logoff request. Its default read inactivity timeout is 10 seconds;
`timeout:` in YAML or `--timeout <seconds>` overrides that default. Connection
attempts are capped at 10 seconds. These are transport inactivity/connection limits, not a whole-command
deadline: identity checks, retries and cleanup can add requests, and a peer that
keeps trickling response data can extend the total duration.

## Reading the report

Each check has a stage, status, detail and next action. A failed check stops later
checks; `unknown` means the doctor did not verify that property. Exit status is 0
when discovery and required identity checks succeed, and 1 for a diagnostic failure.

JSON contains `schema_version`, `ok` and a `checks` array. This is the same diagnostic
report as the human-readable output, with stable field names. For example:

```json
{"schema_version":1,"ok":false,"checks":[{"stage":"configuration","status":"failed","detail":"Connection settings or diagnostic arguments are invalid.","next_action":"Check the selected YAML profile and 'erpl-adt doctor --help'."}]}
```

A certificate/key loading failure is local configuration, not evidence that SAP
rejected the user. A TLS failure concerns trust, server identity or certificate
negotiation. HTTP 401 indicates authentication failure; HTTP 403 indicates denied
access and does not by itself distinguish missing authorization from an inactive
service. An HTML login page is not successful ADT discovery.

The report uses controlled diagnostic text and omits passwords, keys, certificate
paths and raw SAP response bodies. To keep that guarantee, the doctor refuses
`-v`/`-vv` and enabled RFC tracing before connecting, and suppresses transport logs.
Disable tracing in the selected profile and unset inherited `SAPRFC_TRACE_*`
switches when running the doctor. Explicit `false` YAML switches clear their
corresponding inherited settings, as for other commands.

When raw diagnostics are needed, run `erpl-adt discover --config sap.yaml` with the
[trace and issue guide](sso.md#rfc-diagnostics). Inspect that separate capture before
sharing it; it does not have the doctor's sanitized-output guarantee.

## Acceptance coverage

`test/integration_py/test_56_doctor.py` launches the real CLI in fresh directories.
Local HTTP and mutual TLS peers reproduce denied access, invalid discovery, TLS
trust failures, identity failures and timeouts. These process checks are not a
replacement for SAP acceptance.

The live Basic test uses the integration suite's normal SAP settings. Set
`SAP_SNC_TEST_CONFIG` and `SAP_X509_TEST_CONFIG` to existing test profiles to run the
corresponding live SSO checks. Missing profiles cause explicit skips; a skip does
not satisfy that acceptance case. Never put credentials or private keys into a
GitHub issue.

From the repository root, run the controlled process checks with:

```sh
uv run --project test/integration_py pytest -q test/integration_py/test_56_doctor.py -k 'not live'
```

With `SAP_HOST`, `SAP_PORT`, `SAP_CLIENT`, `SAP_USER` and `SAP_PASSWORD` supplied
through your test environment, and the available SSO profile variables set, run:

```sh
uv run --project test/integration_py pytest -v test/integration_py/test_56_doctor.py -k live
```

For the local disposable A4H trial, `SAP_SSO_SESSION_ORACLE=1` enables independent
HANA checks that repeated probes leave no additional HTTP security sessions.
`SAP_SSO_EXPECTED_USER` selects the mapped SSO user for that check. The oracle
requires local Docker access and reads session IDs only. Avoid concurrent SAP
work for that user while measuring session cleanup.
