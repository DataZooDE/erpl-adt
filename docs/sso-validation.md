# SSO implementation validation

Issue #107 has two independent transport paths. The following evidence comes
from a controlled local A4H trial, not the reporting company's installation.

## Behavioral red/green evidence

| Slice | Reproduced failure | Green coverage |
|---|---|---|
| PEM HTTPS | Client-certificate-required TLS handshake failed; plaintext certificate configuration was accepted | Successful mTLS; missing, mismatched and untrusted credentials fail; no Basic header |
| Windows certificate selection | Certificate-store options were not handled | Protected-key TLS/session fixture passes on Windows; actual Secure Login provider acceptance remains open |
| Windows discovery | Real A4H returned HTTP 400 for a missing Accept header after successful CNG certificate authentication | Native transport supplies the default only when absent; wire-level fixture checks default and explicit vendor headers; Windows CI and the real CNG-to-A4H lifecycle pass |
| Session persistence | A certificate session accepted unrelated saved cookies | Origin/client/authentication/certificate binding rejects legacy and mismatched SSO sessions |
| HTTP session lifecycle | A failed operation prevented later independent work | Cleanup precedes recovery; failed mutations are not replayed |
| HTTPS resource URLs | Valid absolute same-origin URLs failed or unsafe origins were accepted | Same-origin normalization, cross-origin and downgrade rejection |
| SNC SSO | The RFC logon still supplied a password field; default-name acquisition failed | Password omitted, default credential acquired, real passwordless A4H logon |
| SNC protection | Negotiated flags and per-message privacy were not enforced | Weaker negotiation and missing confidentiality rejected; QoP validated |
| RFC transport | No ADT tunnel mapping or recovery contract existed | Real SAP request/response mapping; Unicode/binary bodies and stateful lifecycle |
| RFC reconnect | A changed mapped user could dispatch the next request | Reconnected identity checked before dispatch; no mutation under changed identity |
| Identity discovery | Generic JSON Accept produced real SAP 406 | SAP vendor JSON media type; non-200 identity responses rejected |
| CLI/MCP configuration | SSO flags rejected; YAML password_env ignored | Real-process flag/profile/saved-settings tests; Basic regression |
| Factory failures | Helper error lost; CLI returned 99 despite authentication exit_code 1 | Typed error retained across helper and CLI callsites |
| Option validation | Login saved incompatible SNC/HTTPS options; SSO flags entered password wizard | Invalid combinations rejected before save/connect; explicit SSO bypasses Basic wizard |

Compilation failures, invalid test fixtures and unavailable infrastructure were
not counted as behavioral red evidence. Tests were corrected and rerun where
initial fixtures did not reach the intended behavior.

## Follow-up review regressions

The external review findings are covered by additional red/green cases:

| Failure reproduced before the fix | Regression coverage |
|---|---|
| `https: True` selected plaintext HTTP with Basic credentials | Real CLI TLS ClientHello matrix; invalid booleans reject before connecting; login uses the same typed parser |
| Saved credentials prevented explicit authentication-mode changes | Mode-switch matrix, explicit YAML replaces saved settings, incompatible explicit flags still reject |
| Implicit project profile could select an SNC native library | Library selection requires an explicit flag, environment setting or selected YAML profile |
| X.509 session-file reuse created an orphan logon | Real CLI lock plus repeated saved-session discovery counts issued and closed logons |
| SSO MCP could not initialize before SAP was available | Real MCP initialization, failed SAP call, offline local catalog call, backend recovery and healthy identity reuse |
| PEM replacement left the process using the old certificate | Real TLS peer fingerprints; old-context logoff precedes replacement; old cookies are not forwarded |
| Default-port/case variants of the same origin were rejected | Equivalent origins accepted; userinfo, foreign origins and downgrades remain rejected |
| Session-file write errors reported success and retained a leaked session | CLI returns a structured failure; stream-write failure preserves destructor cleanup |
| Refactor cached identity after stateful logoff | Real MCP lock/unlock, changed mapped user, then rejected mutation before dispatch |
| Refactor duplicated Content-Type | Real HTTPS mutation carries exactly one header; explicit mixed-case header takes precedence |
| A failed save of a loaded session retained logoff ownership | Loaded-session failure returns cleanup ownership to the process; atomic replacement preserves the old file until success |
| A transient PEM refresh failure discarded a healthy lock context | Injected refresh failure followed by the same certificate preserves cookies and stateful context |
| X.509 reconnect accepted a different user without `--user` | Real MCP tests pin the first mapped user across stateful logoff and terminal-error recovery |
| Saved Basic CA settings blocked explicit Windows certificate selection | Only inherited incompatible CA settings are discarded; explicit conflicts still fail |
| Source write succeeded before session persistence failed, without saying so | Real CLI test checks the completed write and an error explicitly warning that source was already written |
| Handler cleanup released an existing lock during a temporary PEM-file outage | Real MCP lock, auto-write and unlock failures preserve the original cookie/context and allow recovery with the restored key |
| CLI unlock deleted the saved session file without ending the SAP logon | Repeated object and BW CLI lock/unlock cycles close every issued logon |

`IAdtSession` remains a pure abstract boundary. Both HTTP implementations now use
one injected transport factory and exchange boundary, including certificate renewal.
Authentication-option validation is shared by login, CLI/MCP and deploy.

The follow-up Linux RFC-enabled build passed 1,891 C++ tests (14,452 assertions)
and 40 real-process authentication/profile/lifecycle tests. The new lifecycle
tests use portable subprocess readers and also run in Windows CI. The live SNC
MCP acceptance rerun passed with zero additional sessions remaining (12 existing
sessions before and after the test were left untouched). These are follow-up
results; the earlier full-suite and native Windows acceptance evidence below
belongs to the revisions named there. Updated full-suite and CI results are
recorded on the PR.

## Real SAP acceptance

`test/integration_py/test_55_sso_live.py` passed for both X.509 HTTPS and SNC RFC,
with SAP password variables removed from each child MCP process. Each path:

1. Authenticates in the configured SAP client and checks the mapped user.
2. Reads ADT and BW discovery and searches the ABAP repository.
3. Creates a disposable class, writes Unicode source, reads it, activates it and
   verifies the active source.
4. Repeats three rejected-write followed by successful-write/activation cycles.
5. Exits while holding an explicit lock; a new process successfully relocks and
   writes the same object.
6. Deletes the object and verifies its absence from a fresh process.

The optional independent HANA security-context oracle observed zero additional
sessions after both runs. For HTTPS it also observed the test's live session
before cleanup, proving the oracle could see the session being tested.

The local HTTPS server certificate required disabling server verification for
that live test. Offline mTLS fixtures separately exercise trusted and rejected
server certificates. The live SNC test used Linux CommonCryptoLib/PSE, with
QoP 9 and neither a username nor password as a logon credential.

## Real Windows native-key acceptance

A Windows 10 VM completed the same lifecycle against local A4H using the public
Windows executable from commit `062f1c7` and a non-exportable RSA key in the
Microsoft Software Key Storage Provider. The guest verified that private-key
export was rejected. No SAP password was passed to the MCP processes.

The first run authenticated successfully but discovery returned HTTP 400 because
WinHTTP omitted the default Accept header. The fix adds `Accept: */*` only when
no case-insensitive Accept header exists. Wire-level regression tests check the
default and preservation of explicit vendor media types. An independent agent
review found no further issues.

The corrected executable passed all 25 live MCP steps: ADT/BW discovery, ABAP
repository search, mapped DEVELOPER identity, Unicode source creation/readback,
activation, three rejected-write/recovery cycles, graceful process exit while
holding a lock, successful relocking from a new process, deletion and absence
verification. The independent HANA oracle saw zero sessions before the test,
one live test session, and zero afterward. Guest object and certificate/key
cleanup completed without errors. The temporary SAP user mapping, trust entry
and helper were also removed; a final session check still returned zero.

This verifies the native Windows CNG path against SAP, not SAP Secure Login
Client interoperability. As in the Linux live test, A4H's local server certificate
required disabling server-certificate verification; trusted/rejected server
certificates remain covered by the offline TLS fixtures.

## Independent review

Codex agents performed separate authentication/protocol, architecture/factory,
and lifecycle/test reviews. HTTPS was reviewed by the RFC owner; RFC C++ was
reviewed by the HTTPS owner; a third reviewer examined both paths' tests and
factory integration. Findings above were fixed with regression coverage.
A subsequent external review of `f9c704e` used Claude Code (Opus 5.5),
Qwen Code (Qwen 3.8 Max), and Muse (Spark 1.3). Claude completed its report.
Qwen inspected source but reached the time limit without a final report; Muse
stopped at its provider subscription quota. Neither incomplete run is counted
as an approval. Codex independently reproduced the actionable Claude findings
using isolated real CLI/MCP processes and dummy credentials.
Claude's final focused source review confirmed the original five follow-up fixes
and identified one remaining handler-cleanup edge case plus a pre-existing CLI
unlock leak. Both were reproduced and fixed, then independently cross-reviewed.
Portable atomic-save tests now cover replacement and rejected destinations; a
Windows-specific test denies replacement through an open file handle and checks
that the previous file survives and temporary files are removed.

## Regression results

The Linux RFC-enabled build passed 1,863 offline C++ tests and 12 real-process
authentication tests. The full existing SAP integration suite completed with
484 passed, 78 skipped and one expected failure (55 minutes). Skips include
unavailable trial-system capabilities and the two opt-in SSO tests, which passed
separately as described above. The expected failure concerns missing BW catalog
content. No unexpected failures remain in that run.

Windows public CI passed all 1,861 C++ tests, including the non-exportable-key
fixture, and 11 real-process authentication tests; the POSIX terminal test is
not applicable there. The fixture uses a software key provider and does not
establish compatibility with SAP Secure Login Client's provider.

[Public CI](https://github.com/DataZooDE/erpl-adt/actions/runs/46151149872)
passed on Linux, Windows and both macOS architectures at `e7d2035`. Private
RFC-enabled CI has passed all four platforms. The
[Windows run](https://github.com/DataZooDE/erpl-proto/actions/runs/46150901978)
passed 1,860 C++ tests and 111 Rust tests, including protected-key TLS/session
cleanup. It built `9c32dda`; the subsequent `e7d2035` change only corrected the
Python fixture's loopback address, leaving compiled sources identical between
those two revisions.

The [Windows regression run](https://github.com/DataZooDE/erpl-adt/actions/runs/46160020604)
passed 1,861 C++ tests and 11 CLI/MCP tests at `062f1c7`; its Linux job also
passed. Both macOS jobs were still running when this evidence was recorded.
An additional [RFC-enabled Windows run](https://github.com/DataZooDE/erpl-proto/actions/runs/46160398430)
for the same fix passed 1,860 C++ tests and 111 Rust tests. These results precede
the follow-up review changes above and remain separate evidence.

## Remaining acceptance gates

- Verify the actual Windows Secure Login provider against a controlled SAP
  system, including credential renewal/expiry and reconnect behavior. A local
  non-exportable-key fixture is useful coverage, but is not this acceptance test.
  The available Windows VM reaches A4H on HTTP, HTTPS and RFC, but has no
  detected Secure Login Client installation or current-user certificates.

The owner of erpl-proto approved linking the dependency into erpl-adt on
2026-11-28. The linking permission is resolved and is no longer a release
blocker. The dependency retains its own license; the private validation
workflow does not publish RFC binaries.

Keep the PR draft and issue open while the Secure Login Client gate remains outstanding. No
claim is made about HTTP Negotiate or the reporter's unknown browser mechanism.
