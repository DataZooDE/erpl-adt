# Reporting connection and tracing issues

Open a [bug report](https://github.com/DataZooDE/erpl-adt/issues/new?template=bug_report.yml)
with a small reproduction. For an RFC/SNC problem, start with read-only discovery;
do not reproduce a failing write repeatedly just to collect more logs.

## Capture a reproduction

Record the output of `erpl-adt --version`, your operating system and architecture,
the authentication mode (`basic`, `x509`, or `snc`), the time of the failure with its
time zone, and whether the same destination works in Eclipse or SAP GUI.
For SNC, also record the provider filename, its version and whether it is 64-bit.

In an explicitly selected YAML profile, add this **top-level** section alongside
`connection`:

```yaml
tracing:
  rfc_wire: true
  rfc_invoke: true
  rfc_abi: false
  rfc_stubs: false
```

These settings are available in releases containing PR #110. Older binaries
ignore this YAML section; update first, or use the environment switches below.
See [SSO configuration](sso.md) for the connection settings.

From PowerShell 7 or newer, reproduce once and save the exit code immediately:

```powershell
.\erpl-adt.exe --version
Get-Date -Format o
.\erpl-adt.exe discover services --config .\connection.yaml `
  1> .\discovery-output.txt 2> .\erpl-snc-trace.log
$LASTEXITCODE
```

On Windows PowerShell 5.1, use `cmd.exe` redirection to preserve native stderr
rather than converting it into PowerShell error records:

```powershell
cmd.exe /d /c ".\erpl-adt.exe discover services --config .\connection.yaml 1> discovery-output.txt 2> erpl-snc-trace.log"
$LASTEXITCODE
```

From a Unix shell:

```sh
erpl-adt --version
date '+%Y-%m-%dT%H:%M:%S%z'
erpl-adt discover services --config ./connection.yaml \
  > discovery-output.txt 2> erpl-snc-trace.log
echo "$?"
```

For MCP, use the same YAML profile when starting `erpl-adt mcp --config ...`.
Restart the MCP process after editing it and collect its **stderr** through the
client's log facility or stderr redirection. Do not combine stderr with stdout:
stdout carries JSON-RPC messages. Include the failing tool name and sanitized
arguments in the report.

`rfc_wire` records RFC protocol records and `rfc_invoke` records calls and
outcomes. They do not cover every early gateway or SNC provider negotiation step;
an early failure may produce only the application error. An empty trace is not
evidence that a connection succeeded. Maintainers may request `rfc_abi` for
field-access/conversion diagnostics or `rfc_stubs` for compatibility-call failures.
These switches do not add HTTPS tracing; for HTTPS, start with `-v` and the error
message. `-vv` adds HTTP details and can include error response bodies.

The matching environment switches are `SAPRFC_TRACE_WIRE`,
`SAPRFC_TRACE_INVOKE`, `SAPRFC_TRACE_ABI`, and `SAPRFC_TRACE_STUBS`. Their presence
enables them, even with a value of `0`. Explicit YAML `false` removes the matching
switch for this process; omitted YAML keys preserve inherited switches. Startup
applies the settings once, before connections and workers. Saved `.adt.creds`
files cannot enable YAML tracing. All four YAML values must be `true` or `false`;
unknown keys inside `tracing` are rejected.

For an older RFC-enabled binary, in a dedicated PowerShell 7 window:

```powershell
$env:SAPRFC_TRACE_WIRE = '1'
$env:SAPRFC_TRACE_INVOKE = '1'
.\erpl-adt.exe discover services --config .\connection.yaml `
  1> .\discovery-output.txt 2> .\erpl-snc-trace.log
$LASTEXITCODE
Remove-Item Env:SAPRFC_TRACE_WIRE, Env:SAPRFC_TRACE_INVOKE
```

After reproduction, set every enabled YAML switch to `false`, remove environment
switches you enabled, and restart any long-lived MCP process. Keep tracing off for
normal work; verbose protocol output can be large and has no built-in rotation.
Disabling tracing does not delete existing files or the MCP client's retained
server logs. Once diagnosis is complete, remove the trace, discovery output and
retained MCP logs according to your organization's retention policy.

## What to put in the public GitHub issue

Include the version/platform information, expected and actual behavior, a minimal
command or MCP tool call, the exit code, and a **reviewed, sanitized error excerpt**.
Describe whether tracing was enabled and which switches were used. If possible,
provide a synthetic reproduction that does not require access to your SAP system.

Do not attach raw traces, `.adt.creds`, private keys, PSE files, passwords, tickets,
cookies, tokens, or an unreviewed connection profile. Known sensitive fields are
redacted, but traces and discovery output can still contain payloads, internal
hostnames, user identities and business information. Redaction is not a guarantee
that a complete file is safe to publish.

If the trace cannot safely be reduced to a public excerpt, say that a confidential
trace is available. A maintainer will agree a private transfer channel with you
before you send it. Do not place a publicly accessible trace-download link in the
issue. A report does not require attaching a trace.

Maintainers should first triage the public reproduction, request only the relevant
time window through the agreed channel, and summarize findings in the issue
without reposting confidential payloads. Confirm a fix with a regression test and,
where access is needed, ask the reporter to rerun the same command on the fixed
version before closing the issue.
