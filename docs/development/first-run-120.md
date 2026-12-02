# First-run onboarding acceptance (#120)

## Acceptance record

| Gate | Result |
| --- | --- |
| Linux Bash and PowerShell 7 CLI/MCP against A4H, HTTP and verified HTTPS | Passed all four walkthrough cases |
| Native Windows PowerShell 5.1 CLI/MCP against A4H, HTTP and verified HTTPS | Passed both cases; cleanup passed |
| Interactive Bash paste and silent password entry | Passed in a real terminal |
| Full PowerShell setup paste, including executable/profile paths | POSIX PowerShell 7 passed with and without PSReadLine; native Windows result is recorded in the PR acceptance ledger |
| Documented development artifact installation | Downloaded main Linux artifact; version and both required command help checks passed |
| Final full live regression | Command and artifact below; final counts and skip reasons are recorded in the PR acceptance ledger |
| Final external Claude review and CI | Follow-up review found no blocking defects; final-head CI is linked from the PR |

The [PR #132 acceptance ledger](https://github.com/DataZooDE/erpl-adt/pull/132)
records final native setup, full-regression and exact-head CI results. This table
is not a substitute for those closure gates; an unrecorded result is incomplete.

This change documents a **built-binary** first-run route. Published
`v2026.11.29.1` does not contain the required commands or later TLS correction.
The guide explicitly points to a successful development build and checks command
availability before requesting credentials. It does not claim PyPI release,
signed-package, GUI-client or HTTP Negotiate acceptance. GUI environment checks
are tracked in [#134](https://github.com/DataZooDE/erpl-adt/issues/134), signing in
[#119](https://github.com/DataZooDE/erpl-adt/issues/119), and Negotiate in
[#118](https://github.com/DataZooDE/erpl-adt/issues/118). The broken Docker example
was removed; restoration is tracked in
[#135](https://github.com/DataZooDE/erpl-adt/issues/135).

## Red/green history

1. In a fresh home, the former README `login` then `doctor` path succeeded only
   in the original directory: `.adt.creds` was project-local. Doctor failed from
   an unrelated directory. The explicit absolute YAML/executable route fixes
   that first-run ambiguity without persisting a password.
2. The new walkthrough test failed before the guide existed. A subsequent doctor
   timeout was recorded; an independent read-only probe and unchanged rerun
   passed. No assertion or timeout was weakened to hide that observation.
3. Stronger effective-configuration and YAML-template tests failed before their
   documented blocks existed. The corrected blocks pass, including a conflicting
   project-local credential file that must remain unchanged.
4. PowerShell originally threw on doctor failure before writing its diagnostic
   JSON. The missing-report assertion failed; saving the report before throwing
   fixed it.
5. Pasting Bash's separate `export` line let `read` consume command text as a
   password. A real terminal reproduced the failure before any SAP password was
   entered. Keeping read/printf/export together on the final line fixed it.
6. Pasting PowerShell's unwrapped password setup similarly consumed following
   command text. The regression reproduces that failure against a temporary
   copy of the old guide. Wrapping Read-Host through cleanup in `& { ... }`
   passes. `test/ci/test_first_run_prompts.py` executes the exact complete setup
   block with a dummy password, fresh home, spaced paths and executable lookup,
   with and without PSReadLine. Both tests pass on PowerShell 7.7.0/Linux; this
   is not a substitute for native Windows terminal acceptance.

External Claude reviews identified and drove corrections to environment
precedence, native-store versus YAML launch advice, UTF-8 PowerShell reports,
Bash versus zsh guidance, subprocess evidence, paste behavior and installation
compatibility. The final review result is recorded in the closure evidence.

## What the real SAP tests prove

`test/integration_py/test_68_first_run.py` executes the guide's marked command
blocks and YAML template, substituting only the controlled destination. It uses
fresh homes, spaced/non-ASCII installed executable and profile paths, and two
unrelated working directories. It verifies:

- Version output, effective configuration and successful doctor.
- Nonempty ADT discovery and an exact `CL_ABAP_RANDOM` read.
- Real MCP subprocess initialization, discovery and object read.
- Absolute executable/profile launch configuration without a password.
- No saved `.adt.creds`, no installed client JSON, unchanged source profile and
  decoy credential file, and no password in captured output/reports.
- Verified HTTPS using the documented CA field and rejection of a deliberately
  wrong TLS hostname before discovery or MCP operations.

The HTTPS test uses a bounded CONNECT tunnel to route the certificate hostname
locally, retaining TLS identity and explicit CA verification. It changes neither
DNS, host trust stores nor SAP configuration. HTTP is used only against the
local disposable A4H system. The user-facing Basic profile requires HTTPS.

The Bash case additionally pastes the setup into an actual terminal, requires
an anchored password prompt with echo disabled, and enters the password only
then. Inherited ADT variables and Bash startup hooks are removed. PowerShell
operational tests receive their password in the child environment; the separate
interactive regression uses a public dummy and makes no SAP request.

## Linux acceptance

The four HTTP/HTTPS × Bash/PowerShell cases passed in 8.09 seconds after the Bash
paste correction. An earlier combined health/walkthrough run passed 18 tests in
10.62 seconds. Binary SHA-256:
`c3f4db69029b6376d02c5b833054d10b7b35cb05c90ecd5c3d2899375ad7f41d`.
The binary includes main's TLS hostname correction (`7b55614`).

PowerShell 7.7.0 was extracted from Microsoft's release archive into a private
cache; its SHA-256 matched the published checksum:
`c89d9c682d2c403dfe726f3df948e359675235a5bd6fab535776de69729ca0cb`.

The documented main CI artifact from run `46640210777` was independently
downloaded on 2026-12-02. Its Linux binary reports `erpl-adt 0.1.0`; `--version`,
`profile effective --help` and `setup verify-mcp --help` all exit successfully.
SHA-256: `6f7b667d457b9ea960a53123533ea1a124f1094293bc12705a2148c8b022ab79`.
These are command-availability checks, not a second live SAP acceptance claim.

## Native Windows acceptance — 2026-12-02

Run `deab22bbb6ea48058277892ca9ae6853` passed the real A4H operational tests under
Windows PowerShell 5.1: HTTP and certificate-verified HTTPS, **2 passed,
2 deselected in 9.20 seconds**, exit 0. Deselected cases were PowerShell 7; no
skipped case was counted as accepted. Guest cleanup passed. The host independently
checked manifest binding, expected test names and exported JUnit results.

Documentation/test snapshot: `e59eeb2e86948321ea36f0ec59c2ee71faa6c6e1`.
The operational command blocks are unchanged since that snapshot.
Windows binary SHA-256:
`56f97f6e3fcb86abd9d2081ac5bd7a05fd1f0bf84cd459d0dd04ae2f1885bace`.
Manifest SHA-256:
`7c982db39cf0fa4c4a0706cc5aed30eab2aabb3e86ee3fc5361f8968da050545`.

The preceding run failed at doctor and its detailed reports were deleted during
cleanup; the root cause remains undetermined. Only diagnostic export changed
before the successful rerun, not the tested product, guide or test snapshot.
The export correction received external Claude review with no blockers.

## Reproduction

Run from `test/integration_py` with `SAP_PASSWORD` supplied privately in the
process environment and `ERPL_ADT_BINARY` pointing to the tested executable:

```bash
export SAP_FIRST_RUN_TLS_HOST=a4h.wdf.sap.corp
export SAP_FIRST_RUN_TLS_PORT=50001
export SAP_FIRST_RUN_TLS_CA=/absolute/path/to/trusted-sap-ca.pem
# Optional controlled routing; TLS still verifies the logical host above:
export SAP_FIRST_RUN_TLS_UPSTREAM_HOST=127.0.0.1
export SAP_FIRST_RUN_TLS_UPSTREAM_PORT=50001
uv run pytest -q test_68_first_run.py -m 'not bw' --tb=short
uv run pytest -q --tb=short
```

Add `pwsh` to PATH for PowerShell 7; native Windows also selects `powershell.exe`.
Absent TLS settings or shells are explicit skips and do not satisfy acceptance.
Partial TLS settings fail. Host tests hold the shared live-SAP lock; guest tests
must also coordinate with that host lock rather than relying on a VM-local lock.

From the repository root, run the dummy-only interactive regression:

```bash
uv run --project test/integration_py python -m unittest discover -s test/ci -p test_first_run_prompts.py -v
```
