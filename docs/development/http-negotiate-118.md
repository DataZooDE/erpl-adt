# HTTP Negotiate implementation and acceptance plan (#118)

Status: implementation in progress. Linux and native macOS CLI/MCP discovery and source reads,
doctor reporting, missing-ticket rejection and wrong-user rejection have passed
against real local A4H using explicit TLS-authenticated Negotiate. Default mutual
Kerberos rejects this SAP stack's missing final token. Native Windows
SAP acceptance and final merge gates remain outstanding. Same-process recovery
passed real A4H after server logoff plus explicitly injected supplemental-cookie
loss; natural timeout remains unverified. Controlled-peer tests are not a
substitute for the remaining native Windows gate.
The baseline CLI rejects a password-free Negotiate profile. This is the first
product RED; passing the realm tests below is not product or SAP acceptance.

## Repeatable read-only SAP acceptance

Configure a test SAP HTTPS endpoint for SPNEGO before running acceptance. The
runner does not modify SAP, import a service keytab, acquire a ticket or weaken
TLS verification. Use an existing Linux MIT ticket cache and a connection file
with `auth: negotiate`, `negotiate_server_auth: tls`, an exact `kerberos_principal`,
a trusted `ca_certificate`, and the expected `user` and `client`. See
[the SSO configuration guide](../sso.md#explicit-tls-server-authentication-development).
Keep configuration and credential caches private.

From the repository root:

```bash
uv run --no-project python scripts/ci/negotiate_sap_acceptance.py \
  --binary ./build/erpl-adt --config /private/sap-negotiate.yaml \
  --source-uri /sap/bc/adt/oo/classes/cl_abap_typedescr/source/main \
  --expected-source CL_ABAP_TYPEDESCR --wrong-client 040
```

Choose a real readable source and known nonsecret text from it. Choose a negative
client where this ticket must not log in: `040` is only an example, not a universal
negative client. The negative user name is `ERPL118_DOES_NOT_EXIST`; this must
not be the configured expected user. Before any network request, the script checks `profile effective --json` for
verified HTTPS with the explicit TLS Negotiate policy. It sends read-only ADT requests and
logoff, including deliberately unsuccessful authentication attempts. It takes the
shared live-suite lock and never deletes the lock file. Its JSON report contains
check names and booleans, phase/completion status, platform, run ID and binary and
effective-connection fingerprints. Fingerprints are not anonymization; retain the
report with private test evidence. Exit 1 means a check did not pass; exit 2 means
the runner could not complete (for example a busy lock or invalid configuration).
Extra stderr diagnostics make negative checks unverified rather than being
discarded; investigate possible cleanup warnings before retrying.

The eight checks cover doctor policy/identity reporting, CLI discovery and source,
initialized MCP discovery and source, an absent ticket cache, a wrong expected user,
and a wrong client. Wrong-client success means either an authenticated identity
mismatch or SAP's explicit authentication rejection (HTTP 401), not just any
nonzero exit. HTTP 401 proves SAP rejected that client; the controlled peer tests
the separate post-login client-mismatch guard. On real SAP, wrong-user rejection
exercises the post-login identity guard. Source content must match the supplied text; an empty discovery or
MCP error cannot pass. Configured proxy routing is supported. Connection environment
overrides are removed so the selected test configuration determines the destination.
The current runner is for Linux MIT caches; it does not establish native Windows or
macOS acceptance, ticket expiry/renewal, or server enforcement of channel binding.

The controlled HTTPS/Kerberos suite exercises the same runner, including deliberate
source-content mismatch. A local fixture passing this check is regression evidence
only; run the command against the real configured SAP endpoint for acceptance.

### Local A4H evidence (2026-12-01)

The repository runner passed all eight checks against A4H with verified HTTPS and
an isolated real Kerberos realm. The client-040 rejection was `authentication`,
HTTP 401; it was not a post-login client mismatch. The same run reconfirmed that
default mutual mode rejects this SAP stack's missing final token. The bounded
CONNECT tunnel carried no origin/proxy Authorization headers. Temporary SAP
profile, mapping, keytab and helper changes were restored, and all 14 post-cleanup
live smoke checks passed.

External review found no blockers. Follow-up controlled tests cover the HTTP 401
branch, accepted-client negative control, source-content negative control, session
cleanup, and preflight refusal of Basic/default-mutual configuration before network
access. These later harness checks do not replace outstanding real ticket expiry,
renewal and native-platform acceptance.

### Real ticket lifecycle follow-up

With a 20-second ticket in the isolated realm, the original MCP process continued
reading through its valid SAP session after the ticket expired. A new CLI login
was rejected with exit 1, authentication category, HTTP 401 and an explicit expiry
diagnostic. Reacquiring the ticket allowed a new CLI source read; the original
MCP process also continued reading and exited cleanly. The initial local assertion
incorrectly required a null HTTP status; the captured metadata establishes the
expiry rejection, and the assertion now permits the observed 401 challenge status.

This does **not** establish reauthentication in the same MCP process after its SAP
session itself expires. That behavior has controlled-peer coverage but still needs
real-SAP evidence. A4H reports `http/security_session_timeout=1800`; no timeout
setting was changed. Temporary SAP setup was restored, and all 14 post-cleanup
smoke checks passed. Native credential providers and final regression gates remain
outstanding.

## Isolated Kerberos infrastructure

On Linux with MIT `krb5kdc`, `kdb5_util`, `kadmin.local`, `kinit` and development
headers installed:

```sh
uv run --no-project --with gssapi==1.12.0 python scripts/ci/test_negotiate_realm.py
```

The fixture creates a private temporary realm and starts a KDC on a loopback high
port. It sets child-specific configuration/cache paths, generates random service
and client keys, and acquires a short-lived test ticket. It does not modify the
host's Kerberos configuration or SAP. The KDC, keytabs, credential cache, replay
cache and database are removed on exit, including partial setup failure.

Tests exercise actual Kerberos mutual authentication, the expected initiator,
no delegated credentials, wrong SPN, absent and expired tickets, reacquisition,
and cleanup. Client keytab fallback is deliberately disabled in GSSAPI: an absent
ticket must fail rather than be silently replaced. Test clock skew is one second and expiry checks wait beyond that margin; this is not a production configuration example.

## Implementation sequence

1. Add a shared, injected HTTP Negotiate exchange and per-handshake security
   context; drive it with failing protocol tests before implementing it.
2. Add Linux/macOS system GSSAPI and Windows SSPI providers. Require Kerberos,
   mutual authentication and no delegation. Verify the selected mechanism;
   SPNEGO alone does not exclude NTLM. Load optional Unix providers at runtime
   so Basic/X.509/SNC users do not acquire a mandatory Kerberos dependency.
3. Thread explicit authentication policy through the transport factory.
   Negotiate must never inherit Basic credentials from defaults or saved login.
   Generalize native WinHTTP beyond client certificates while preserving #117's
   proxy credential boundaries. Server tokens must never appear on CONNECT/407.
4. Integrate configuration, profiles, doctor, CLI, MCP, trace redaction and help.
   Verify missing providers, tickets and unsupported server challenges produce
   actionable errors. Document the identity of the MCP process and reuse the
   existing MCP HTTP access controls; do not imply per-client Kerberos identity.
5. Run actual CLI/MCP against controlled HTTPS Negotiate peers and a real
   Negotiate-protected A4H route, then required live smoke/full regression and
   four-platform CI. Obtain external Claude implementation review and resolve
   confirmed findings with red/green tests before a single PR is merged.

## Decisions and evidence needed before the transport API is final

- Channel binding must come from the verified TLS peer certificate and be an
  explicit provider input (`tls-server-end-point`). Test binding mismatch and
  establish SAP's behavior. Never replace certificate validation with Kerberos.
- Probe the SAP acceptor's final mutual-authentication token. Absence of that
  evidence is not permission to weaken mutual authentication.
- Resolve the SPN without untrusted reverse-DNS canonicalization. Specify how
  configured aliases, realms and an explicit SPN override are validated. IP
  literals must not silently become guessed principals.
- Keep redirects disabled. Test a cross-origin response and prove no forwarded
  credentials. Bound challenge rounds and coordinate authentication/CSRF retry
  budgets.
- Authenticate with a safe GET before mutations. Do not retry an uncertain
  mutation after a network failure. A stateful session's authentication loss
  must fail explicitly, without silently opening a replacement session or
  claiming the old lock was released.
- Reacquire current process credentials for a new handshake after renewal;
  never reuse AP-REQ tokens or security contexts across origins. Test a
  long-running MCP process across credential renewal.

## Real SAP acceptance prerequisites

The initial local A4H probe returned `401` with only a Basic challenge; its
profile contained no `spnego/` settings. No SAP configuration was changed.
Stage the exact SPNEGO library/profile settings, service key, principal mapping,
ICF logon configuration and any restart with rollback before requesting any
needed approval. Verify the hostname against the real TLS certificate and SPN.
A Basic-authenticated reverse proxy does not satisfy this acceptance criterion.

Windows acceptance also needs a controlled usable Kerberos identity and service
ticket. A local Windows account or successful certificate authentication is not
evidence that logged-in-user Kerberos works.

#112 remains separate: the importer is implemented and has controlled SAP GUI
converter/live A4H evidence, but representative enterprise landscape acceptance
is still outstanding. Do not close it based on the Negotiate work.

References:
- [SAP SPNEGO profile setup](https://help.sap.com/docs/SAP_Secure_Login_Client/8ac26ac20064447ba9e65b18e1bb747e/32f5b167230945d5a8f3218b5d4799e6.html)
- [MIT GSSAPI application development](https://web.mit.edu/kerberos/krb5-current/doc/appdev/gssapi.html)
- [WinHTTP authentication](https://learn.microsoft.com/en-us/windows/win32/winhttp/authentication-in-winhttp)

Read-only backend inspection also found `CL_SPNEGO_RUNTIME` and
`CL_SPNEGO_KERNEL` on A4H. The runtime checks that SNC is active and that the
kernel has loaded both the library and a non-empty keytab before offering the
challenge; it uses the SNC principal-to-user mapping. The inspected ABAP
wrapper's authentication result exposes a logon ticket, but does not establish
whether the HTTP response includes a final GSS token. That must still be
verified on the real configured route. Backend source is retained locally for
inspection, not copied into this repository.

## Protocol slice and current validation

The internal origin-challenge parser now handles repeated/combined
`WWW-Authenticate` fields, quoted realms and escaped quotes without treating
proxy challenges or parameter names as origin authentication. It bounds header
and token sizes, validates canonical base64, rejects raw NTLM tokens and refuses
repeated Negotiate challenges (including identical duplicates). Providers must
still restrict negotiation to Kerberos **before** processing a token: framing
checks cannot exclude NTLM wrapped inside SPNEGO.

The initial stub failed three cases. After implementation and Claude review,
74 assertions in six cases pass, including the review's auth-parameter regression.
The full local suite passes 1,974 cases / 15,423 assertions. This helper is not
yet connected to an authentication mode and does not make `auth: negotiate` work.

A temporary read-only ABAP audit confirmed that A4H's Kerberos library is not
loaded, its SPNEGO-disable flag is unset and DEVELOPER already has an SNC mapping.
The audit helper was removed and its absence verified. A proposed compatibility
experiment must preserve that mapping and the instance profile. Staged setup and
cleanup helpers have passed syntax checks only; authentication settings have not
been changed. Profile changes/restarts and keytab/user mapping changes await a
reviewed recovery procedure and explicit approval. Empty secure-store metadata
may remain after removing all temporary service keys; do not describe that as
byte-for-byte secure-store restoration.

## TLS channel-binding derivation

`DeriveTlsServerEndPoint` derives the binary certificate digest defined by
[RFC 5929 section 4.1](https://www.rfc-editor.org/rfc/rfc5929.html#section-4.1).
It hashes the original leaf certificate DER, selects the signature digest
(including RSA-PSS parameters), and substitutes SHA-256 for MD5 or SHA-1.
Undefined signature digests, malformed/truncated certificates, trailing data
and inputs over 1 MiB fail with a static authentication error. The result does
not include the `tls-server-end-point:` application-data prefix; the provider
adapter must add that prefix exactly once when constructing its GSS/SSPI input.

This helper performs no trust or hostname validation. Transport integration
must supply the peer certificate from a successfully verified HTTPS connection
and prevent tokens from being sent on a changed or unverified connection. A
certificate-verifier callback invoked before default TLS checks is not proof
that those checks succeeded. Deriving or sending a binding does not prove that
the SAP server enforces it.

Tests create in-memory signed certificates with SHA-256/384/512, MD5, SHA-1,
RSA-PSS and Ed25519 signatures; no private key is written to disk. The initial
stub failed the three positive cases. The initial implementation passed all four
cases (161 assertions); review regressions expand this to eight cases / 248 assertions. This remains an internal helper, not working Negotiate login.

External Claude review identified OpenSSL error-queue leakage on parse failures.
A regression reproduced it; scoped cleanup now removes this helper's errors
while preserving a pre-existing caller error. Follow-up coverage adds an
independently calculated fixed certificate vector, ECDSA, RSA-PSS default and
unusual parameters, and Ed448. Undefined signature digests (including EdDSA)
remain explicitly unsupported; diagnostics distinguish them from malformed
input. No implicit digest fallback is planned without a defined interoperable
binding specification.

The cross-platform transport contract will use the verified leaf's original
DER encoding. Windows may obtain native endpoint binding data from its TLS
stack; this helper is not yet wired to either transport, and native binding
selection/parity must be covered by Windows acceptance before claiming support.

The external Claude follow-up found no remaining blockers and independently
checked the fixed certificate's digest. Final local validation passes 1,982
C++ cases / 15,671 assertions, all six isolated Kerberos infrastructure tests,
and all 14 live A4H smoke checks. These are regressions for this internal slice;
real product Negotiate CLI/MCP acceptance remains outstanding.

## Shared Negotiate exchange

`NegotiateExchange` owns one injected security context for one origin handshake.
It accepts an initial bare origin challenge, encodes binary provider tokens,
processes continuation/final tokens and requires completed mutual Kerberos
without delegation before declaring success. At most four outgoing tokens are
allowed; a final successful response after the fourth token can still complete
mutual authentication. Initial unsolicited success, proxy responses, redirects,
challenge restarts, invalid/oversized tokens and ambiguous challenges fail
closed. Any failure or successful completion makes the exchange terminal and
releases the security context; a new handshake needs a new context.

This component neither sends HTTP nor retries requests. The transport must
provide responses only from the verified origin, enforce TLS/channel-binding
continuity, and run safe authentication GETs before mutations. It must not feed
407/CONNECT challenges into origin authentication, forward tokens on redirects,
replay uncertain writes or silently replace lost stateful sessions. Providers
must restrict the mechanism to Kerberos before consuming input and return only
sanitized diagnostic errors, never raw token content. The exchange checks the
completed mechanism and flags as an additional guard, not a substitute for
provider restrictions.

The initial stub failed five of six cases. A subsequent regression reproduced
premature processing of a server token on the initial challenge; this now fails
before invoking the provider, matching the initial-bare-challenge contract in
[RFC 4559 section 4.1](https://www.rfc-editor.org/rfc/rfc4559.html#section-4.1).
Tests also cover final mutual authentication, round/token boundaries, padded
and binary tokens, terminal behavior, provider cleanup and actionable errors.
Platform providers and transport/config integration remain unimplemented.


The exchange is specifically for a safe, protected probe such as ADT discovery
that is expected to answer 2xx after authentication. It is not a filter over
all application requests. Authenticated application 403/404/500 responses must
continue through normal SAP response/error classification. A failed probe must
retain its original HTTP status for diagnostics and service/authorization
classification by the transport/session integration. The exchange itself
returns authentication failure if this dedicated probe cannot complete.

External Claude review identified that an incomplete context needed distinct
`Unknown` and `Other` mechanisms: a known non-Kerberos selection is now rejected
before sending any continuation token. Regression tests also reproduce and fix
the misleading bare-401 rejection diagnostic; it now points to SPN, keytab and
user mapping and preserves HTTP status. Early mechanism checks supplement the
provider's mandatory Kerberos-only restriction; they do not replace it.

A follow-up Claude review suggested guarding against a provider incorrectly
claiming mutual completion on its first call. A regression reproduced that
acceptance; completion now requires that a server token was supplied. Parser
and provider errors also retain the probe HTTP status. The focused exchange
suite passes 14 cases / 217 assertions, including unknown-mechanism completion.
The real SAP final-token behavior remains unverified and is a required
acceptance gate; no weaker success policy is inferred from these mock tests.

Final validation after the review fixes: 1,996 C++ cases / 15,888 assertions and
all 14 live A4H smoke checks pass. External Claude's final review found no
regressions in the server-proof, status-preservation or mechanism checks.
These checks validate the internal exchange only; real product CLI/MCP
Negotiate acceptance and four-platform builds remain required before merging.


## Linux MIT GSSAPI provider

The Linux provider now loads `libgssapi_krb5.so.2` on demand, resolves required
GSSAPI entry points, acquires an SPNEGO credential and restricts its mechanisms
to Kerberos before consuming or emitting tokens. It imports the exact
`HTTP/hostname@REALM` principal rather than a host-based name, avoiding implicit
DNS canonicalization. Existing process tickets are required: the credential
store explicitly disables MIT's client-keytab acquisition fallback. Contexts,
credentials, names, provider buffers and the dynamic library have scoped
ownership; successful or failed contexts cannot be reused.

The provider sends `tls-server-end-point:` plus the verified certificate digest
as channel-binding application data. Address types and lengths are zero,
matching HTTP client conventions (including [curl's GSSAPI implementation](https://github.com/curl/curl/blob/master/lib/vauth/spnego_gssapi.c)).
The real acceptor tests exposed that using `GSS_C_AF_NULLADDR` (255) instead
changes the binding hash. Explicit mismatch tests verify actual rejection,
including Python GSSAPI's deferred SPNEGO error behavior. Tests do not establish
whether SAP enforces channel binding.

Build on Linux with MIT headers installed, then run:

```sh
cmake --build build --target erpl_adt_negotiate_peer
uv run --no-project --with gssapi==1.12.0 python scripts/ci/test_negotiate_provider.py --peer build/test/erpl_adt_negotiate_peer
```

The eleven real-provider tests cover mutual authentication and the expected initiator,
no delegation, wrong binding, wrong service principal, missing/expired tickets,
reacquisition and new contexts in the same process, optional runtime loading,
and invalid inputs. The missing-ticket scenario deliberately supplies a usable
client keytab: fallback must still fail. Tokens travel only through private
parent/child pipes and are not written to logs. CI runs this isolated realm
suite on Linux for builds and releases; it does not touch SAP or host Kerberos
configuration. The initial unavailable-provider stub failed all three initial
real-handshake tests before implementation.

At the provider milestone, the HTTP exchange was not yet connected. The later
session integration described below now wires it into Linux CLI/MCP.
macOS GSSAPI and Windows SSPI remain outstanding; neither platform is claimed
as working. Full product real-SAP CLI/MCP acceptance is still required.


Claude's provider review found weaknesses in the original test oracles. The
fixture now issues forwardable tickets and marks the service delegation-capable;
a positive control proves delegation would succeed, while the C++ provider must
still never delegate. Tests assert the acceptor's channel-bound flag, preserve
a mixed-case principal, exchange binary digests (including NUL bytes), and reject
a valid mutual proof from a different session. Expired-ticket checks also supply
a usable client keytab. Separate temporary mutation builds confirmed that removing
bindings, enabling delegation or switching to host-based import each makes the
positive real-provider test fail. The production source was not changed by those
mutation builds.

Common missing-credential, expired-ticket and unknown-service failures receive
fixed safe diagnostics. MIT's SPNEGO glue remaps minor error codes per process,
so native descriptions are resolved internally; unrecognized/localized descriptions
retain generic diagnostics and numeric codes. Provider strings and identities
are never copied into errors. Python GSSAPI is pinned to 1.12.0 in CI. The binary
binding input is bounded rather than restricted to only SHA-256/384/512 lengths:
RFC 5929 also permits other single signature digests, such as SHA-224 (28 bytes).
The transport is responsible for supplying the digest derived from verified TLS.


The follow-up review confirmed no remaining insecure acceptance path. Additional
checks now inspect the initial SPNEGO mechanism list (exactly Kerberos), destroy
the old context/library handle before creating a replacement, and distinguish
KDC network failure from credential failure. An unreachable-KDC regression failed
before adding its VPN/network diagnostic and then passed. Stable major codes get
fixed reasons; remapped minor numbers are explicitly labeled process-local.
Both explicit delegation and the KDC's delegation-policy path have positive
controls, while the production provider permits neither.

Validation after provider review fixes: eleven isolated real-provider tests,
six realm-infrastructure tests, 1,996 C++ cases / 15,888 assertions, and all 14
live A4H smoke checks pass. Workflow linting passes. This proves the Linux
provider component, not HTTP Negotiate product or SAP acceptance. A draft PR
can collect cross-platform build evidence while the remaining platform and
transport integration is implemented; it must not be merged on these checks alone.


### Configuration integration (in progress)

Negotiate uses an explicit, case-preserving `HTTP/hostname@REALM` service principal.
Set it with `connection.kerberos_principal`, `--kerberos-principal`, or
`ERPL_ADT_KERBEROS_PRINCIPAL` (`SAP_KERBEROS_PRINCIPAL` is an alias). HTTPS with
certificate verification is mandatory. Password/password-environment resolution
is disabled, and certificate/SNC settings cannot be mixed into this mode.
Login and named profiles retain the principal; `profile effective --json` exposes
it with its provenance. A host, port or HTTPS override requires a principal at
that precedence or higher, preventing reuse of another destination's identity.
The legacy deploy merge clears an inherited principal when the destination is
overridden without a replacement; subsequent validation rejects that configuration.

These were configuration checks, not SAP acceptance. The temporary transport guard
was subsequently replaced by the real CLI/MCP/doctor HTTPS Kerberos test described
below. Unsupported platform providers still fail without sending a token.

Configuration review evidence: the initial destination-override regression failed
four assertions; after the fix all eight configuration cases (57 assertions) pass.
The real CLI regression first failed because effective configuration omitted the
principal; a separate doctor regression reproduced the false SAP-authentication
failure message. Both now pass. The complete profile CLI suite passes 113 tests
with one platform skip, all 2,004 C++ cases / 15,945 assertions pass, and all 14
live A4H smoke checks pass. Claude's read-only follow-up found no remaining
correctness or security failures in this slice. These checks do not replace the
outstanding Negotiate transport and SAP acceptance requirements.

### Verified TLS binding at the transport boundary

The HTTP transport request can require a verified `tls-server-end-point` binding
and pin an expected binary digest. A successful response exposes the verified
digest. Plain HTTP, disabled verification and an empty expected pin are rejected
before sending. On a new connection, the certificate callback checks the pin but
returns `NoDecisionMade` so httplib still performs its normal trust and hostname
checks. A candidate digest becomes usable only after those checks succeed; failed
exchanges clear both candidate and verified state and close the connection.

Pin checks happen before sending and during the handshake. They deliberately do
not rely on the header-writer return value, which httplib ignores for clients.
`Send` is serialized so another request cannot alter the callback's pin policy.
Binding-required exchanges enable connection reuse for the authentication rounds.
TLS renegotiation is disabled. Native WinHTTP currently rejects binding-required
requests before sending; its implementation remains outstanding.

Real local HTTPS tests use fresh certificates and cover verified digest values,
trust/hostname failures, disabled verification, empty/wrong pins, a different
trusted certificate on reconnect, and recovery after a failed handshake. The
replacement-certificate test first proves that the replacement is independently
trusted, so rejection cannot pass accidentally through an ordinary trust failure.
These transport checks alone did not enable Negotiate CLI/MCP authentication;
the session integration below completes the Linux path to a controlled HTTPS peer.

Review-driven regressions also cover a successful unbound read after reconnecting
from RSA to a trusted Ed25519 certificate, followed by a bound request with the
old pin on the reused connection. The test initially exposed a leaked test header;
resetting verified state at the start of every handshake makes it fail closed.
A separate recovery regression reproduced the stale candidate and inconsistent
error mapping before their fixes. All five TLS transport cases / 254 assertions,
the complete 2,009-case C++ suite / 16,199 assertions, and 14 live A4H smoke checks
pass. The final external Claude review found both follow-up findings fixed and
no blockers in this boundary slice. Native Windows binding and product Negotiate
CLI/MCP/SAP acceptance remain outstanding.


### Linux session and actual CLI/MCP integration

`AdtSession` now performs a bounded safe systeminformation GET exchange, with a
fresh injected security context factory and the shared cookie jar. No Basic
credentials reach the transport. Every authentication round and later application
request is bound to the verified initial certificate. Application 401 responses
are terminal and do not replay reads or writes. Explicit recovery between independent
stateless operations creates a fresh context and invalidates the identified-session
cache. Stateful contexts remain latched, including residual context cookies after
failed cleanup. Non-401 failures must successfully log off live logons before
cookies are discarded. Negotiate session-file import/export is explicitly rejected.

The configuration factory always wraps Negotiate in `IdentifiedSession`, which
checks SAP client/user and retains the first verified user across recovery. Bare
low-level `AdtSession` does not supply a guessed SAP user. Kerberos provider errors
retain their meaning instead of being rewritten as X.509 certificate failures.

Run actual CLI, MCP and doctor acceptance against the private local fixture:

```sh
uv run --no-project --with gssapi==1.12.0 --with cryptography==50.0.2 python scripts/ci/test_negotiate_http.py --binary build/erpl-adt
```

The fixture combines real MIT Kerberos, verified HTTPS, SAP-shaped logon cookies,
identity/discovery documents and logoff. It verifies the client identity, channel
binding and absence of delegation, and checks verbose process output for token
leaks. Negative cases cover a missing ticket with an available client keytab and
ambient password, wrong acceptor channel binding, and a mismatched SAP user that
must fail before discovery and still log off. Linux build/release CI runs this
suite. This is controlled-peer acceptance, not proof of SAP Negotiate interoperability.


Session integration validation: 11 focused session cases, the complete 2,020-case
C++ suite / 16,378 assertions, 163 doctor/profile process tests, five actual
CLI/MCP/doctor HTTPS Kerberos scenarios, and all 14 live A4H smoke checks pass.
Workflow linting passes. Real-peer regression initially failed at the development
transport guard. Review-driven tests then reproduced abandoned live logons,
unsupported session export, stuck transient cleanup and network access before a
missing-provider failure; each was fixed. The final external Claude review found
no remaining correctness/security blockers in this integration slice.

The fixture assigns a random cookie per completed context and records a logout
only when that cookie identifies a live session. It checks all issued sessions
were logged off once. Two MCP tool calls share one handshake. Provider availability
is checked before transport construction, without acquiring credentials or making
network requests. Authentication probes now have method/status logs and redacted
request headers. If stateful cleanup keeps failing, recovery deliberately retains
the context rather than inferring a lock release from HTTP 401; an operator must
restart the client and verify outstanding SAP locks. Do not equate any of these
controlled-peer results with the pending real-SAP Negotiate DoD.

### Running-process credential renewal acceptance

The controlled HTTPS suite now also drives one interactive MCP process through a
real twenty-second Kerberos ticket expiry, explicit server-session expiry, a failed
independent operation with expired credentials, and credential-cache renewal.
Subsequent discovery calls succeed in the same process. A separate case removes
the configured expected user, authenticates once, then changes the server mapping
after session expiry: reauthentication is rejected before discovery, proving the
first verified SAP identity stays bound across recovery. The replacement session
is logged off immediately on rejection. An unknown HTTP service principal fails before any authentication
token is sent to the HTTPS peer.

External Claude review found that a rejected mapped identity retained its SAP
logon until MCP exit. The new immediate-logoff assertion reproduced this failure
(red: zero logoffs while the process remained alive). `IdentifiedSession` now ends
a rejected stateless logon immediately, preserving stateful contexts and retaining
failed-cleanup state for conservative recovery. The regression passes, rejects a
second incorrect mapping, and recovers after the mapping is corrected in the same
process. Both MCP stdout and verbose stderr are checked for authentication tokens
and session-cookie values. Valid SAP sessions also remain usable after the Kerberos
ticket expires; credential-cache reacquisition is required only for a new logon.
This tests fresh `kinit` acquisition, not the separate `kinit -R` renewal operation.

A failed-logoff scenario checks that the live rejected session is retained,
application requests remain blocked, and cleanup is retried before a fresh logon.
A second red/green regression reproduced stale Basic/X.509 session cookies and a
duplicate destructor logout after explicit logoff. Successful logoff now clears
security state in every mode while preserving Basic/X.509 routing cookies.
X.509 process tests check cleanup failure guidance survives alongside certificate
mapping guidance, and successful rejection logs off exactly once.

The A4H smoke checks use the existing authentication route and do not establish
SAP Negotiate interoperability. Cross-origin redirect acceptance, platform providers,
real SAP Negotiate discovery/read and the full release gates remain outstanding.

Final slice validation: nine real HTTPS/Kerberos scenarios, 2,021 C++ cases /
16,389 assertions, 21 X.509 lifecycle process tests, and 17 live health/discovery
tests pass. External Claude follow-up found no production correctness/security
blockers. Its last test-harness finding was reproduced: failed destructor cleanup
adds a warning after the JSON error. Parsing the JSON error separately fixes the
assertion while preserving the expected cleanup retry. Full issue/release DoD
remains outstanding as listed above.

### Redirects, service-principal mismatch and source reads

Controlled HTTPS acceptance now covers a registered SPN whose ticket cannot be
decrypted by the server keytab. The test verifies the requested service ticket in
the private cache, the absence of a ticket for the configured good principal, the
acceptor's missing-keytab failure, and no application dispatch or token disclosure.
Both CLI and MCP refuse to follow a 302 from authentication or discovery to a second
trusted HTTPS origin. A real login to the target is the positive control. The
fixture counts TCP accepts before TLS and requires the source to issue both 302s;
the discovery case additionally requires completed Kerberos authentication.

Claude review exposed a false positive in the initial redirect fixture: peers with
identical issuer names made the second trust root ambiguous, so the client failed
before receiving a redirect. The strengthened assertions failed, then unique issuer
names made the actual redirect cases pass. This is a test-fixture red/green fix,
not a claim that product redirect behavior changed. Exact CRLF ABAP source and
`Accept: text/plain` are now exercised by actual CLI and MCP reads.

Native Windows CI at `ad94d7d` failed three TLS-binding positive cases. Those peers
listen only on IPv4, while the tests used `localhost`. The downloaded Windows binary
under Wine failed to connect through `localhost` but reached verified HTTPS through
`127.0.0.1`. Fixtures now address the actual bound IPv4 listener and its certificate
IP SAN. Negative trust/name tests use independent matching/unmatching SANs and require
a TLS failure, so connection failure cannot satisfy their assertions. Native Windows
CI must still confirm the fix; Wine evidence is not Windows platform acceptance.

Validation for this slice: 11 controlled HTTPS/Kerberos scenarios, five focused TLS
binding cases / 258 assertions, and 14 live A4H smoke checks pass. Final external
Claude review found no correctness/security blockers in the test changes. These
redirect cases guard the current no-redirect-following policy; they do not prove
that redirects are followed within an origin. Full native-platform CI and real SAP
Negotiate acceptance remain required before merging the draft.

### Live SAP compatibility experiment and TLS identity follow-up

The approved local A4H experiment enabled SPNEGO temporarily, imported a private
realm's service key and mapped its initiator to DEVELOPER/client 001. The probe
received 401 then 200, parsed ADT discovery XML and verified that SAP identity.
However, the 200 response contained no final Negotiate token, and the initiating
GSS context did not complete. Channel-binding enforcement by SAP is unverified.
Actual CLI discovery/source returned authentication errors on HTTP 200; MCP checks
did not pass. This does not satisfy the product E2E requirement.

Read-only inspection of this system's `CL_HTTP_SERVER_NET`, `CL_SPNEGO_RUNTIME`
and `CL_SPNEGO_KERNEL` confirms that the exposed authentication path returns logon
status and an SAP logon ticket, without an ABAP output parameter for a final GSS
token. This supports the observed compatibility limitation; it does not prove that
all SAP releases or kernel configurations behave identically. No mutual-authentication
requirement was relaxed. Temporary profile, keytab, mapping and helper changes were
restored, and 14 post-experiment smoke tests passed.

The same experiment exposed #130: the bundled HTTP library compared DNS certificate
names case-sensitively. A lowercase configured hostname failed against A4H's mixed-case
SAN. Exact certificate spelling passed TLS and isolated the Negotiate failure.
The independent fix in PR #131 configures DNS/IP identity verification in the TLS context,
retaining chain verification and the channel-binding checks. DNS names ignore case;
a DNS SAN takes precedence over Common Name; IP destinations require an IP SAN.
For compatibility, Common Name remains usable for DNS destinations when no DNS SAN
exists. Only whole-label wildcards are accepted. Bracketed IPv6 uses the parsed
address, and ambiguous decimal numeric hosts are rejected before connecting.

Regression coverage uses actual CLI/MCP processes over CONNECT with matching and
mismatching DNS, IPv4 and IPv6 identities, trusted/untrusted certificates, wildcard
boundaries and Common-Name-only certificates. A direct HTTPS C++ case guards the
same verification path without a proxy. The controlled peer does not substitute for
SAP: real A4H CLI/MCP discovery and source reads separately passed through verified
HTTPS using the lowercase name and unchanged mixed-case server certificate.

A follow-up private-realm experiment tested first-token completion independently
of SAP. Raw Kerberos with integrity requested and mutual authentication omitted
completed immediately; SPNEGO remained incomplete. Both mechanisms remained
incomplete when mutual authentication was requested. An initial Python probe used
an empty flags list, which did not reliably express the intended non-mutual case;
the explicit integrity flag corrected that probe. This is mechanism evidence only:
SAP acceptance of raw Kerberos and a safe explicit compatibility policy remain
unimplemented and unverified. The product still requires mutual authentication.

### Cleanup after a rejected final response

A controlled HTTPS/Kerberos acceptor now reproduces SAP's successful login response
without the final token. Both real CLI and consecutive MCP tool calls failed the
cleanup assertion before the fix: the server issued a security session, the client
correctly rejected authentication, but the session remained open.

The session now retains a separate cleanup-only TLS binding and response cookies
when it rejects a 2xx authentication response from the verified endpoint. This
does not authenticate the connection. Only a GET to the same origin's ICF logoff
service can use that binding; application requests remain blocked. Recovery logs
off before starting a fresh handshake, and destruction retries failed cleanup.
The original executable used by the full SAP regression was kept unchanged while
the fix was tested through separately linked artifacts.

The 13 controlled HTTPS/Kerberos process scenarios pass, including both new cleanup
cases. These fixtures verify real protocol/process behavior, but the rejected-login
cleanup still needs a repeat against the temporarily configured SAP experiment.

### Explicit raw-Kerberos provider experiment

The provider now has an internal, explicitly selected one-token Kerberos mode.
Its red test required first-step completion and failed against the existing SPNEGO
path. With the new mode, the real MIT acceptor verifies the exact initiator and
service identities, channel binding and absence of delegation; the initiator
completes without claiming mutual authentication. Missing tickets (even with a
client keytab configured), a wrong SPN and a wrong channel binding still fail.
All 13 provider scenarios pass, including the existing mutual-SPNEGO regressions.

This is not yet a user-facing compatibility option. The HTTP session still selects
mutual SPNEGO and rejects non-mutual completion. Explicit trust and expected SAP
identity validation, policy/reporting integration, real SAP raw-token acceptance
and native platform support remain required. Sending a binding does not establish
that SAP enforces it. The provider tests use an acceptor that explicitly enforces
bindings, and cannot prove that behavior for SAP.

### Explicit exchange policy

The shared exchange now accepts the one-token provider only under an explicit
internal policy. The initial failing test reproduced rejection of that completed
context; green tests require Kerberos completion without delegation or a mutual
claim before sending its token. A subsequent 2xx without a token succeeds with
`mutual_authenticated=false`; another challenge, a proof token or a redirect
fails terminally. Both an absent and a bare final Negotiate header are valid.
The default mutual policy and its server-proof requirement are unchanged.

External review found no correctness blocker. The production change passed the
full 2,026-case C++ suite / 16,570 assertions and all 13 controlled HTTPS/Kerberos
process scenarios. Added review follow-ups cover empty initial output and bare
challenge/header handling. Separate artifacts preserve the binary still in use
by the full SAP regression.

The session factory still selects the mutual default for both provider and
exchange. Before exposing this policy, config/profile resolution must require a
verified HTTPS destination, explicit CA trust and an explicit expected SAP user;
destination overrides must not inherit the previous policy or identity. The
session must select both modes together, verify the resulting proof classification,
and preserve mapped-user checks before application requests. Doctor/JSON/MCP
must report TLS server authentication without claiming mutual Kerberos or SAP
channel-binding enforcement. Actual SAP raw-token acceptance remains a gate.

## Native macOS provider: implementation decision

The Linux credential-acquisition call is not portable unchanged. Apple's published
Heimdal implementation can acquire a TGT from a keytab when its default cache is
missing; `GSS_C_CRED_NO_UI` alone does not establish a cache-only policy. The native
implementation must not call that default acquisition path.

Use the public GSS credential iterator restricted to Kerberos, identify the default
cached credential with `GSS_C_CRED_GET_DEFAULT`, and retain only that credential.
Release every unselected handle. Refuse missing, expired or ambiguous defaults;
never select an arbitrary identity from the collection. Iterator callbacks need
owned state and bounded completion handling, including late-callback cleanup.
Use the block callback API rather than introducing a `void*` callback into project
code. Reacquire from the cache for every new context so renewal can be observed.

Keep the shared exchange, exact service-principal import, verified TLS endpoint
binding, no-delegation checks and explicit mutual/TLS policies. Native SPNEGO must
be constrained by the Kerberos-only credential; acceptance must inspect the real
exchange and reject a mechanism switch before emitting a non-Kerberos token.
The platform runtime is the system GSS framework, not a bundled Kerberos library.

Red/green sequence: native framework preflight on both macOS CI architectures;
cache-only selection tests; native real-ticket provider exchanges against an
isolated MIT realm; CLI/MCP HTTPS acceptance; then real SAP acceptance. Native tests
must use a private cache and preserve existing user credentials. Merely making the
preflight or compiler pass is not the native SSO DoD.

Primary references inspected:
- [Apple default credential acquisition](https://github.com/apple-oss-distributions/Heimdal/blob/main/lib/gssapi/krb5/acquire_cred.c)
- [Apple cached credential enumeration](https://github.com/apple-oss-distributions/Heimdal/blob/main/lib/gssapi/krb5/iter_cred.c)
- [Apple default-cache credential query](https://github.com/apple-oss-distributions/Heimdal/blob/main/lib/gssapi/krb5/inquire_cred_by_oid.c)
- [Public iterator declarations and ownership contract](https://github.com/apple-oss-distributions/Heimdal/blob/main/lib/gssapi/gssapi/gssapi_protos.h)

Windows remains a separate SSPI implementation and acceptance track. Its API's
returned context flags, not requested flags alone, determine mutual-authentication
success ([Microsoft context requirements](https://learn.microsoft.com/en-us/windows/win32/secauthn/context-requirements)).

### Native architecture verification

The earlier job named `Build (macos-x86_64)` used the `macos-15` arm64 runner and
did not pass its matrix triplet to CMake. The saved log for
[job 142600378644](https://github.com/DataZooDE/erpl-adt/actions/runs/46635335462/job/142600378644)
shows `arm64-osx` dependencies. Earlier statements that four CI jobs passed do not
prove Intel macOS execution. CI now selects `macos-15-intel` for x86_64, passes the
matrix triplet explicitly and checks the runner architecture before building.
The lightweight native-provider gate checks and compiles explicitly for both
architectures; it is a preflight gate, not successful SSO acceptance.

### Native macOS credential boundary (review follow-up)

The follow-up Claude source review recommends the native Kerberos mechanism
rather than Apple's SPNEGO wrapper. Both policies must remain explicit: mutual
mode requires a verified server reply; TLS mode requires the existing pinned
trust and SAP identity checks. Raw Kerberos interoperability is a separate native
acceptance requirement, not established by Linux results. There is no automatic
fallback to another mechanism or policy.

Do not use ordinary `gss_acquire_cred` on Apple: its implementation can fall back
to a keytab. The planned provider enumerates existing Kerberos credentials,
selects exactly one current default credential, checks its lifetime and mechanism,
and releases all unused handles. Enumeration callbacks need bounded waiting and
safe late-callback ownership. Before returning a token, verify the context's
initiator identity against the selected credential because Apple's native plugin
hook can replace credentials. No cache renewal, default switching or keytab
acquisition is permitted.

The fast native workflow now also requires a fresh runner without tickets to
produce a missing-credentials authentication error in both policies. Unsupported-platform
errors do not satisfy this test. This is a red implementation gate, not evidence
of successful SSO. Native positive acceptance still needs an actual cached ticket,
a controlled Kerberos acceptor, and real SAP reads. Apple's process-local failure
cache also requires ticket-renewal tests in a persistent MCP process.

The empty-runner gate does not prove refusal of a usable client keytab or correct
selection among multiple macOS caches. Those require a controlled KDC with a real
client keytab and multiple ticket identities. Setting `KRB5CCNAME` alone does not
establish which cache Apple's enumeration API selects. Keep those positive and
negative credential-selection scenarios as separate acceptance requirements.


### Native implementation checkpoint (2026-12-01)

The first Apple GSS implementation is present. Native arm64 and x86_64 SDK
compilation, mechanism preflight and both missing-ticket cases passed in run
46653848058. This is not successful native SSO acceptance. The stronger controlled
MIT acceptor run 46654229296 fails during the initial native token step; diagnostic
and negative scenarios are being added to resolve that failure. Linux regression
at this checkpoint passed 2,033 cases / 16,758 assertions.

The external Claude implementation review confirmed the context identity check
can run before an incomplete mutual context emits its initial token. Outstanding
review concerns include plain-path cache aliases and default-cache switching in
persistent processes; these need native tests and a fix before readiness. Native
credential creation already reaches the first Step in the controlled acceptance,
so the review's concern that the initiator-usage check might reject every login is
not borne out by that run. Raw Kerberos wire compatibility still needs live SAP
acceptance on native platforms.

The 1,870-second Linux A4H idle observation did not force SAP to reject its existing
session. Ticket expiry/new-login rejection and ticket renewal/read access passed,
but same-process reauthentication after SAP session expiry remains unproven. Do
not interpret successful reads after that idle period as proof of reauthentication.

That idle experiment's cleanup completed without errors: SAP mapping and profile
restored, temporary keytab cleanup complete, profile SHA-256 matching the baseline.
The post-cleanup live smoke suite passed all 14 cases. The negative controlled-realm
fixture with a usable client keytab also passes on Linux; its native Apple result
is still pending.

### Native interoperability and cache alias findings

Run 46656174723 verifies the plain-path FILE cache fix on actual Intel and Apple
Silicon. The preceding run 46655783264 reproduced that failure for the plain-path
form while the FILE-prefixed form worked. Selection now queries the existing
credential's full cache name for that alias; it does not change `KRB5CCNAME`,
acquire credentials, or change the default cache. Usable-keytab refusal also
passes on both architectures. Persistent default-cache switching remains open.

The controlled MIT acceptor still rejects a correctly bound Apple token. External
Claude source review traced this to Apple's private type-0 authenticator checksum
extension: Apple encodes a 16-bit little-endian tag/length, while MIT interprets
extensions as 32-bit big-endian tag/length and returns `KG_BAD_LENGTH`. In mutual
mode that becomes a Kerberos generic error token. Apple's public context options
do not suppress that extension while preserving bindings; SPNEGO carries the
same checksum. Do not remove channel bindings or patch the acceptor to pass.

A separate diagnostic job step exercises the native Apple acceptor against the
same disposable MIT KDC. It does not replace the failing MIT interoperability
step or establish SAP acceptance. SAP's handling of this native token format
still requires measurement from macOS.

### Windows SSPI implementation checkpoint

The Windows preflight was red on a real MSVC runner in run 46657628450, with the
provider-not-implemented error after successful compilation. The first SSPI
implementation now explicitly selects the system Kerberos package, uses current
Windows security-context credentials, passes bounded TLS channel-binding buffers,
and owns its context/credential handles with RAII. It never requests delegation
or selects the Negotiate package's NTLM fallback. System32-only module loading
keeps the SSPI function table alive for each context.

Run 46659191708 passed Windows compilation, provider availability and the initial
unusable-logon check. External Claude review identified that the latter accepted
any SSPI failure: it now only accepts missing-credential, missing-authority,
unknown-target and denied-logon statuses, with the failed API phase and hex status
in diagnostics. The review also corrected premature attribute queries: negotiated
package and flags are queried only after successful context completion, while a
continuing exchange reports an unknown mechanism. Mutual success requires a server
token and both returned and queried mutual flags. Native CI must verify this
reviewed version; no positive Windows Kerberos login is claimed yet.

Windows uses the current process/thread security context, including when launched
as a service. It does not import a Linux FILE cache. Explicit SAP user/client
checks still apply to the TLS policy. Native handle/flag/buffer contract tests,
controlled realm logon, renewal, actual CLI/MCP SAP reads, and final review remain
required before Windows acceptance is complete.

Microsoft API contracts:
- https://learn.microsoft.com/en-us/windows/win32/secauthn/acquirecredentialshandle--kerberos
- https://learn.microsoft.com/en-us/windows/win32/secauthn/initializesecuritycontext--kerberos
- https://learn.microsoft.com/en-us/windows/win32/secauthn/querycontextattributes--kerberos

### macOS provider replacement decision

The external MIT/CCAPI design review recommends replacing the Apple GSS context
with the existing shared MIT policy implementation, statically linked on macOS.
MIT's modern `API:` cache backend reads the native KCM/XCACHE collection through
Kerberos.framework and queries the current primary through GSSCred. This preserves
platform credential use while avoiding Apple's incompatible authenticator-checksum
extension. It must be verified on actual runners and real SAP, not inferred from
source review. The Apple acceptor diagnostic also failed to reject mismatched
bindings, so it is not a suitable substitute for the failing MIT acceptance gate.

Implementation sequence:

1. Keep the existing failed native exchange evidence; use the same MIT acceptor
   to verify the shared MIT provider on actual Intel and Apple Silicon.
2. Add static macOS MIT linkage and its NOTICE. Remove Apple GSS linkage/provider;
   verify imports contain no dynamic `gss_*`, `krb5_*` or `profile_*` symbols and
   no GSS.framework. System CCAPI symbols from Kerberos.framework are expected.
3. Preserve the empty-client-keytab credential store. Test explicit FILE paths,
   including colon-containing absolute paths, without changing global environment.
4. Exercise native `API:` credentials with two identities, `kswitch`, expiry and
   renewal in the same process, and no credentials with a usable ambient keytab.
   Verify the principal and cache count remain unchanged after service-ticket use.
5. Keep MIT's existing realm-aware selection semantics consistent with Linux;
   document native cache selection and pin cross-realm behavior with tests.
6. Run CLI/MCP HTTP acceptance, real SAP reads, final regression and Claude review.

The baseline vcpkg port uses MIT 1.22.1. Evaluate the upstream fork-safety correction
`e7a22fc32d` before shipping that version with native cache access. Managed macOS
Kerberos configuration/SSO-extension enrollment remains a real-world acceptance
concern; source review does not prove a managed-Mac login.

The reviewed SSPI availability and narrowed no-ticket checks passed on Windows in
run 46659665960. All 2,033 Linux unit cases / 16,758 assertions passed after the
SSPI changes. These results do not prove a positive Windows Kerberos login.

### Static MIT replacement: native red/green evidence

The shared MIT implementation replaces Apple GSS on macOS. Run 46662654018 passed
on both actual arm64 and x86_64 runners: the pinned static port built, the final
peer imported no dynamic GSS/Kerberos implementation, and real mutual/TLS exchanges
with a separate MIT acceptor passed. The Linux-only dynamic-loader case is not
applicable to static macOS; all other 12 provider cases and both FILE-cache cases
passed. This resolves the earlier Apple-extension failure without dropping channel
bindings or weakening the successful-exchange assertions.

The shared absolute-path fix reproduced the colon case on Linux before passing
it through the `ccache` credential-store entry as `FILE:<path>`. The environment
is not changed, and the empty client-keytab store remains mandatory. The exact
committed two-case cache script, all 13 Linux provider cases, all 24 controlled
HTTPS CLI/MCP cases, 2,033 unit cases / 16,758 assertions, four wheel-notice cases,
and 14 live A4H smoke cases passed locally after the change.

Initial native port builds exposed an Autoconf 2.72 incompatibility; the upstream
MIT correction is now included with the fork-safety backport. The full macOS build
also reproduced the missing-autoconf dependency; main build and release workflows
now install the required tools. vcpkg's `vcpkg_fixup_pkgconfig` explicitly merges
private static dependencies into its .pc files; CMake additionally verifies that
all five MIT libraries resolve to archives and that the native cache framework is
present. The binary audit rejects non-system dylibs. Optional PKINIT/system-verto
probing is disabled for this existing-ticket client build.

Run 46664533211 passed the native cache test on both architectures. It creates
two identities using Apple's kinit and switches the
primary with kswitch. It requires the already-running process and a new process
to authenticate as the selected identity, checks cache identities/counts, then
removes only the test principals and proves a usable ambient keytab cannot recreate
tickets. It refuses to modify a runner with preexisting native caches. These
results prove native API:/KCM selection and same-process identity switching with
the controlled MIT acceptor, not SAP acceptance.

A separate native expiry/reacquisition test is staged for review and execution.
It authenticates with a ten-second ticket, confirms expiry with native klist in
that same cache, requires the existing process to reject it despite an available
client keytab, and then
requires successful authentication after explicit kinit acquisition in that same
process. This is ticket reacquisition, not renewable-ticket `kinit -R` coverage.
A separate pending test explicitly requests a renewable native ticket and invokes
`kinit -R` without supplying a keytab or password. It checks the TGT expiry in
Apple's JSON output increased, waits past the original ticket lifetime, and then
authenticates through the same provider process. Neither pending test is counted
as passing until executed on the native runners.
Native renewal, real SAP from macOS, positive Windows realm/SAP acceptance and
final regression/review remain outstanding. PR #129 must remain draft.

Run 46669317796, arm64 job 142719861490, subsequently passed all three native
cache cases: identity switching, natural expiry/reacquisition, and actual
renewable-ticket renewal. The renewal test verifies a TGS issue retaining the
original authentication time with no AS request, then authenticates in the same
process after the original ticket's recorded expiry. Intel job 142719861321 also
passed all three cases. This is native provider evidence, not real SAP.

### Windows contract-test seam review

External Claude review recommends a private injected SSPI interface, with methods
matching the seven Windows SDK calls used here. The production implementation
continues loading System32's secur32.dll and forwarding to its function table.
Per-test fake objects can then record binding bytes, exact call arguments and
handle ownership without static or thread-local mutable callback state. Plain C
function-table callbacks have no user-data argument for the acquisition/package
queries, so they cannot provide that isolation on their own.

Required cases cover final-only package/flag queries, both authentication policies,
binding on every step, exact target, rejection of delegation or invalid buffers,
bounded tokens, secret-free failures, and exactly-once cleanup on completion,
failure and abandonment. This remains supplementary contract coverage; positive
Windows Kerberos and real SAP acceptance are separate required gates.

The private SSPI seam and first contract suite passed native MSVC `/W4 /WX` and
execution in job 142719860640 (head f5ef715). The suite is also registered in
normal Windows CTest. Claude's implementation review found no production
regression, but requested stronger negative cases. Those additions are committed
at 53e7da7 and await native execution and follow-up review. Local Wine-header
compilation is supplementary only; Wine execution failed and is not green
evidence. The public provider API and System32-only loader are unchanged.

### Native contract results and local VM preflight (2026-12-01)

Native run 46670924676 passed all three platform jobs. Windows job 142725604635
passed the expanded SSPI contract cases, including terminal-state behavior after
failure. This supersedes the pending-execution note above; it remains contract
coverage, not a positive Windows SAP login.

The local Windows VM is running. VirtualBox's detached control-service view was
not a reliable source of its power state. A harmless clipboard-pasted PowerShell
marker was executed and visually checked before running a read-only preflight
through the existing shared folder. Direct synthesized text input was unreliable;
clipboard paste plus physical key events succeeded. No realm configuration,
registry writes, certificate changes or reboot were performed.

The report at 2026-12-01T15:18:29Z confirms 64-bit Windows, PowerShell
5.1.19041.6456, ksetup, Python and uv present, no domain membership, and no existing
`ERPL118.TEST` realm registry entry. The current shell is not elevated. This
removes manual command entry as a blocker, but does not prove that the guest can
reach the test KDC or that SSPI can authenticate to it. Stage setup and scoped
cleanup before adding the temporary realm; positive native Kerberos, real SAP,
and expiry/renewal acceptance remain required.

A subsequent guest-to-KDC connectivity probe was aborted before execution because
extra keyboard input appeared in the guest command line. The staged command was
cleared, the loopback relay container was removed, and the isolated realm exited
through its cleanup context. The route report explicitly records `aborted: true`;
its `tcp88: false` is not a measured network failure. Do not count this probe as
connectivity evidence or use interactive VM input while the desktop is in use.

### Split logon-session acceptance runner

The callable `run_acceptance` API now takes `phase='positive'` or
`phase='missing-ticket'` for a host orchestrator that holds the live SAP suite
lock. Windows must run these in distinct credentialed/uncredentialed logon
sessions. The negative phase preserves the supplied credentials: it must fail
when a credentialed caller can discover services. It accepts only explicit
provider no-credential statuses, not arbitrary pre-HTTP authentication failures.

Each phase reports its scope, binary SHA-256, canonical effective-connection
SHA-256 and platform. Match these when pairing reports. Split reports always say
`complete: false`; a successful positive phase alone is not SAP acceptance.
The existing CLI retains its host-local full-suite locking and is not yet a
Windows guest orchestration interface. `phase='full'` refuses Windows before
launching a process because changing `KRB5CCNAME` cannot remove SSPI credentials.

Red/green coverage first reproduced the missing split-phase API, then exercised
actual CLI/MCP processes against the controlled MIT/HTTPS peer: seven positive
checks, a credentialed negative that must fail, an absent-cache negative that
must pass, wrong-SPN rejection, matching report fingerprints and a changed
fingerprint when the principal changes. All 26 controlled HTTPS cases passed
after the stricter oracle. These are Linux execution results, not native Windows
logon or SAP evidence.

Claude's follow-up requested executable pairing rather than relying on a caller's
manual comparison. `verify_pair(positive, missing)` now requires both exact
scopes/check sets, every result true, matching fingerprints/platform and a shared
fresh 32-hex-character run ID supplied by the host orchestrator. It rejects
incomplete, failed, mismatched and stale-run reports before returning
`complete: true`. Tests use real phase reports and independently alter every
pairing field, remove a required check and substitute a failed/wrong-scope report.
Connection hashes are comparison metadata, not anonymization; retain them with
the test evidence rather than treating them as public-safe by construction.

Final external Claude review of pairing found no correctness defect producing a
false complete result and independently ran the two new focused tests. The full
26-case controlled HTTPS suite passed again. The host orchestrator must generate
a new random run ID for each run; this API validates format and equality, not
historical uniqueness. Native Windows/SAP acceptance is still outstanding.

### Full live SAP regression after the shared MIT provider change

The full Python integration suite against local A4H completed with exit code 0:
918 passed, 103 skipped, 1 xfailed in 3772 seconds. Raw local evidence is retained
at `/tmp/negotiate-118-mit-full-sap.log`. The suite held the shared live-SAP lock
throughout. This is the ordinary SAP regression, not positive Windows/macOS
Negotiate-to-SAP acceptance. Skipped and expected-failure cases are not counted as
verified functionality.

### Windows isolated-logon launcher (staged, native execution pending)

`windows_netonly.run_netonly` uses `CreateProcessWithLogonW` with
`LOGON_NETCREDENTIALS_ONLY`: the child retains local permissions but has a distinct
network logon session. Credentials are API arguments, never command-line arguments
or environment entries. The API buffer is cleared after creation; the caller's
Python string is not claimed to be securely erasable. No domain/realm setup or
profile loading is performed, and creation does not validate network credentials.

The child starts suspended, enters a job with kill-on-close, then resumes. Its
process tree is terminated on timeout, failure or completion. Native tests verify
a different authentication ID, unchanged parent/local user, argument roundtrip,
actual exit code, and descendant termination after timeout. The native workflow
will execute these on Windows; local Linux execution only passed argument
validation and explicitly skipped both native tests. Do not count this as Windows
acceptance until those native gates execute successfully.

External Claude review checked the launcher ABI, handle cleanup, test oracles and
workflow and found no blocking defect. Follow-ups applied: reject UPN plus a
separate realm (red then green validation), remove ignored CREATE_NO_WINDOW,
sort the environment by uppercase keys, filter hidden drive variables in tests,
and prove the valid validation baseline reaches the native-platform guard.
The local VM stopped accepting automated input during the agreed idle window;
a manual invocation of the staged test script was requested. No native launcher
pass is claimed until its report arrives.

### Staged Windows application artifact

The artifact `erpl-adt-windows-x64` (15503060035) from successful Windows job
142725911645 in run 46670924951 was downloaded for the VM acceptance run. The job
and run were checked against head `13134813730caa17b4031a73fe41e9005742e11d`.
The 82,107,392-byte executable has SHA-256
`56f97f6e3fcb86abd9d2081ac5bd7a05fd1f0bf84cd459d0dd04ae2f1885bace`.
PE inspection confirms x86-64 and lists only Windows system DLLs as direct
imports. This does not inventory optional dynamically loaded providers and is
not evidence of successful native SAP authentication. The binary and provenance
record are staged in the host's shared cache; native execution is pending.

### Cross-component Claude review and evidence clarification

An external Claude Opus review of the complete branch examined credential
lifecycle, reauthentication, platform behavior, configuration and user guidance.
The SSO guide now labels controlled-peer versus real-SAP evidence per platform,
states that successful real-SAP mutual authentication remains unproven, and
explains the raw Kerberos versus SPNEGO wire-format difference. The README marks
native Windows/macOS SAP acceptance as pending. The runner report description
also includes its current fingerprints and phase metadata.

The recommendation to replay a stateless GET automatically was not adopted:
application requests intentionally are not replayed on an authentication failure.
The existing session tests and controlled HTTPS lifecycle tests assert that
contract, including explicit recovery on a later independent operation and no
replacement of a failed stateful context. The guide now explains the first-call
failure and scopes retry advice to stateless sessions, while explicitly noting
that recovery after actual SAP session expiry remains unobserved. The suggested
Linux-runtime diagnostic defect was not confirmed: the message already qualifies
that instruction with “On Linux”. Windows continues to select the Kerberos SSP;
native positive interoperability remains an acceptance gate, not a Linux-derived
claim.

Claude's follow-up accepted the evidence and platform corrections and identified
two smaller documentation issues: distinguish implemented recovery from observed
SAP behavior and make stateless-only retry advice explicit. Both were corrected.
The targeted existing session suite passed: 15 cases, 351 assertions. These
changes only correct documentation; no new runtime behavior or native acceptance
is claimed. Final CI and the outstanding native SAP gates still apply.

### Native Windows launcher verified on the reviewed head

Native job 142797222773 in run 46690766128 passed at
`02829605c776c856c9cde9ea62fa0f414e967926`. Its actual Windows execution ran all
three launcher tests in 10.458 seconds, including separate logon-session identity,
argument/exit-code roundtrip and descendant cleanup after timeout. SSPI contract,
provider availability and unusable-logon rejection checks also passed. Local log:
`/tmp/negotiate-118-native-launcher-green.log`. This supersedes the earlier
“native execution pending” launcher status, not the missing positive Kerberos/SAP
acceptance. The local VM has not produced a launcher report.

The VM staging plan still needs a controlled realm/KDC route, positive SSPI
exchange, SAP orchestration and cleanup. Microsoft documents a restart after
`ksetup /addkdc` and describes its KDC argument as a fully qualified hostname:
<https://learn.microsoft.com/en-us/windows-server/administration/windows-commands/ksetup-addkdc>.
The earlier scratch plan's claim that an IP address is documented was too broad.
Guest routing, hostname resolution and use of the realm mapping must be measured;
no silent assumption of port syntax or reboot-free activation is acceptable.
No guest realm/registry changes, reboot or new SAP SPNEGO setup have been performed
for this Windows run. The old Linux-only setup helper cannot yet be treated as a
Windows acceptance orchestrator.

### Native Mac staging on the development machine (2026-12-02)

The reviewed `c281e232f7fee2eabcef424de6d459b61f9c493e` Apple Silicon CI artifact
was exercised on a real macOS development machine. Apple's `kinit` created a
native `API:` cache in an isolated test realm, and `kgetcred` acquired the HTTP
service ticket. The actual CLI and MCP then passed all eight paired acceptance
checks against the controlled HTTPS/Kerberos peer. The peer confirmed session
cleanup; the bounded CONNECT route carried no origin/proxy Authorization header.
The artifact SHA-256 was
`a00b8176fba72d583f4bdb2279f029e2b3d1d95542469caba9465bff87c25c62`.
This remains controlled-peer evidence, not native macOS-to-SAP acceptance.

The coordinator uses Tailscale SSH with loopback-only reverse forwards, private
per-run configuration and a disposable client keytab. It does not change machine
Kerberos configuration, DNS or trust stores, and refuses preexisting native
caches. Apple Kerberos uses an explicit TCP KDC route; the product's MIT provider
uses its separately staged MIT configuration. Cleanup targets only the temporary
principal and removes the private staging directory after cleanup is confirmed.

The interruption tests found that disconnecting this machine's SSH client does
not terminate the remote process. The remote bounded watchdog still completed
cleanup. Review then found that Python can swallow `InterruptedError` from a
signal while capturing subprocess output. The real-Mac regression failed first;
a dedicated interruption exception made the one-second alarm interrupt the
captured child and confirmed cache cleanup. Reports bind run ID, platform and
binary hash; a zero SSH exit status alone is not a pass.

### Targeted server-session invalidation probe

The test-only `erpl_adt_negotiate_sap_session_peer` uses the production
`McpServer`, tool registry and `AdtSession`. A transport decorator keeps this
probe's server-issued security cookie in memory. A separate verified TLS
connection sends that cookie to SAP's logoff endpoint, leaving the original
client session untouched. The probe requires the next MCP read to receive HTTP
401 without replay, then verifies a new Kerberos exchange, a new server cookie
and discovery/source reads through the same MCP server. An independently opened
session must remain usable, and both sessions must log off at the end.

Five controlled HTTPS/Kerberos tests passed, including a server that ignores
logoff, incorrect source content and the explicit TLS policy without a final
mutual-proof token. The existing 26 controlled HTTP tests also passed. External
Claude review accepted the probe and its private SAP callback after the healthy
baseline, unrelated-session and final-cleanup assertions were added. There are
no production implementation changes in this follow-up.

The approved live A4H run on 2026-12-02 passed 13 of 15 assertions. Logoff,
new session issuance, subsequent reads, isolation from a second session and final
cleanup succeeded. However, the stale session was not rejected with HTTP 401 and
there was no new Kerberos exchange. The run therefore failed its acceptance gate.
A retained supplemental SAP SSO credential is a possible explanation; that
mechanism has not yet been independently established. Successful later reads alone
do not prove reauthentication. The gate remains open.

This probe targets forced server-side invalidation of its own session, not natural
idle-timeout expiry, the CLI's `IdentifiedSession` wrapper, or recovery of a
stateful SAP lock transaction.


### Native macOS to real SAP acceptance (2026-12-02)

The Apple Silicon artifact from CI run `46815308243`, source commit
`0a3dbbea92c85b236e9916566372136b1fd15c98`, passed all eight paired checks
against real local A4H: doctor, CLI discovery/source, initialized MCP
discovery/source, wrong-user rejection, wrong-client rejection and missing-ticket
rejection after destruction of the temporary native cache. Apple `kinit` and
`kgetcred` supplied the `API:` cache used by the product's static MIT provider.
Artifact SHA-256:
`3f5e043fb2974bd80fedf8c94f0ba20d87f32553751859f8f77a728026b25016`.

TLS verification stayed enabled with the explicit TLS server-authentication
policy. The fixed CONNECT route verified the SAP authority and carried no origin
or proxy Authorization header. Native cache cleanup and restoration of the SAP
profile, user mapping and temporary keytab were verified. All 14 post-cleanup
live smoke tests passed. No machine-wide Mac Kerberos, DNS or trust changes were
made. This closes native macOS SAP read acceptance, not Windows acceptance,
server channel-binding enforcement, or the real-SAP reauthentication gate above.

### SAP session diagnostic: supplemental cookie presence

A follow-up real A4H run retained the failed 13/15 result and recorded only
fixed cookie categories as booleans. A nonempty `MYSAPSSO2` was present before
logoff and on the first subsequent application request, along with the security
session cookie. No `sap-contextid` was present. This establishes cookie presence;
it does not establish that the supplemental ticket was valid or caused SAP to
accept the request. The HTTP 401/new-Kerberos-exchange gate remains open.

The diagnostic is test-only and does not change outgoing requests or any of the
15 acceptance assertions. External Claude review caught deletion cookies being
counted as present and final cleanup contaminating the baseline. A failing
regression reproduced the deletion case; the fix excludes empty values and
freezes the baseline before logoff. Nine controlled probe tests now pass,
including a final-logoff cookie that must not alter the baseline, and all 26
controlled HTTP tests passed. Follow-up review found no remaining blockers for
this diagnostic. The live probe SHA-256 was
`9d0db5cfb2601e0173dc88a446048203bec13c0639cac17e93c73ab828ac2f00`.
SAP profile, mapping, helper and temporary keytab restoration completed without
errors; all 14 post-cleanup live smoke tests passed.


### Real SAP recovery with explicit supplemental-cookie loss (2026-12-02)

The `--drop-sso-after-logoff` test-only variant passed against real local A4H.
Before logoff, an independent verified TLS discovery request proved that the
original security cookie alone worked: no Authorization header or supplemental
SSO cookie was supplied, and SAP returned service XML without issuing a replacement
security cookie. The probe then logged off that session and removed only
`MYSAPSSO2` from exactly one subsequent application request, retaining the original
security cookie byte-for-byte.

All 15 original acceptance assertions and all four fault-injection controls
passed. Real SAP rejected the stale session with HTTP 401; the failed application
request was not replayed. A later independent operation through the same
production `McpServer`/`AdtSession` completed a new Kerberos exchange, obtained a
new SAP security cookie, and read discovery and real class source. The unrelated
session remained usable, and both test sessions logged off successfully.
Verified TLS and the fixed proxy authority checks stayed enabled. Probe SHA-256:
`6dbcb7f4a674c702b5cef7481becbcc468e520d670f2afc60750f3329fab269c`.

External Claude review identified a possible false pass if a server required
both cookies even before logoff. A new controlled case reproduced that false
pass; the independent security-cookie-only baseline closed it. Fourteen
controlled probe tests, all 26 controlled HTTP tests and eight private scope tests
passed, and the external follow-up review found no remaining blockers. The
private runner records `session_variant: injected-sso-cookie-loss` separately
from the unmodified run.

This proves recovery after real server logoff plus injected supplemental-cookie
loss. It does **not** prove natural idle-timeout expiry, recovery through the CLI's
`IdentifiedSession` wrapper, or recovery of stateful locks. The unmodified run
still passed only 13/15 assertions because SAP continued access without a new
Kerberos exchange; the injected result does not relabel that run as successful.
SAP profile, mapping, helper and temporary keytab restoration completed without
errors after this run.
All 14 post-cleanup live smoke tests passed after waiting for the shared SAP test
lock; no concurrent suite was interrupted.

### Native Windows SAP acceptance and credential lifecycle (2026-12-02)

Native Windows acceptance passed against local A4H using the `550dac7` Windows
CI binary (SHA-256
`76a9cb260e44477070c31609c87c9fa04bd200a5e0a6b53d358cbfc4494ff66b`).
Run `f08726bf302d622752eeac8c5dabf9d9` passed all eight paired checks: doctor,
CLI discovery/source, MCP discovery/source, wrong user, wrong client, and missing
credentials in the separate original Windows logon session. Verified HTTPS and
the explicit TLS server-authentication policy remained enabled.

All seven positive checks passed again after 91.266 seconds in the same isolated
logon session with a 60-second, nonrenewable test TGT. KDC evidence confirmed fresh
TGT and HTTP service-ticket issuance; this was not inferred merely from successful
SAP reads. The parent logon session was unchanged and guest temporary files were
removed. A preceding native KDC-only rehearsal also verified initial and fresh
post-expiry ticket acquisition before any SAP configuration changes.

The first SAP runs exposed an acceptance-oracle defect, not a product failure:
Windows reported `SEC_E_NO_CREDENTIALS` (`0x8009030e`) during the initial
`InitializeSecurityContext` step, after the origin's HTTP 401 challenge. The
runner previously accepted that provider error only before an HTTP response.
A failing regression reproduced it. The corrected oracle accepts HTTP 401 only
with the existing exact SSPI missing-credential codes, authentication category,
and exit code 1. Generic 401, KDC, SPN, logon-denied and proxy errors still fail;
GSS behavior is unchanged. The final native run used acceptance-helper SHA-256
`a34dd4cae81f445cee3f1a26850e6b547881ae78c12d35f3fd8b2dd8d0bd49e7`.

All 35 error-matrix cases and 27 controlled HTTP tests passed. External Claude
review and follow-up found no blockers; the follow-up independently ran the
matrix and 11 acceptance/missing-credential tests. No production code changed.

Final cleanup is verified. SAP profile and mapping were restored, the temporary
keytab was absent, and all 14 post-restoration smoke tests passed. Windows cleanup
completed at 14:00:11 UTC; the second reboot occurred at 14:00:45 UTC. Independent
readback at 14:02:15 UTC confirmed the temporary realm was absent, the cleanup
journal was complete, no temporary directories remained, and hosts-file bytes
matched the original SHA-256. Native Windows acceptance and cleanup gates are
complete. Natural SAP idle expiry and server-side channel-binding enforcement
remain unverified, as documented above.
