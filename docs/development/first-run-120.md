# First-run onboarding acceptance (#120)

Status: Linux Bash/PowerShell and native Windows PowerShell 5.1 HTTP/HTTPS
walkthroughs pass. Final regression/CI gates and full interactive PowerShell setup
acceptance remain outstanding.
This does not close #120 or the native SAP gates in
#118. Work is isolated on `docs/first-run-120`, based on main `7b55614`.

## Red

The README's existing `login` followed by `doctor` was reproduced against local
A4H in a temporary home. Login used the password environment option, never a
command-line password. Login returned 0 and doctor returned 0 in the original
directory. Doctor returned 1 in an unrelated directory with the same fresh home:
the saved `.adt.creds` was project-local. The expectation that the connection
worked from either directory failed. The private temporary credential file was
removed with the temporary directory; no password was printed.

The new live integration test initially failed because the executable onboarding
guide did not exist. Its first run after writing the guide encountered a doctor
connection timeout. A separate read-only probe with the same profile then passed;
the unchanged walkthrough test passed on rerun. No assertion or timeout was
weakened to hide that failed observation.

## Green on Linux

The guide selects an absolute executable and YAML path and uses `password_env`
for the Basic test. `test_68_first_run.py` executes the guide's marked shell block
from two unrelated directories under a fresh home, with spaces in executable and
profile paths. It verifies:

- Installed/copied executable version output.
- Successful doctor, nonempty ADT discovery and a read of `CL_ABAP_RANDOM`.
- MCP initialization, discovery and object read through `setup verify-mcp`.
- Setup preview containing absolute launch paths and no password.
- No saved `.adt.creds`, no installed client JSON, unchanged source profile and
  no password in captured output or generated reports.

The shell-block test passed in 1.35 seconds against A4H. The smoke subset then
passed all 15 tests in 4.90 seconds. Commands, with the password supplied only in
the process environment:

```bash
cd test/integration_py
uv run pytest -q test_68_first_run.py -m 'not bw' --tb=short
uv run pytest -q -m 'smoke and not bw' --tb=short
```

The run used the existing built Linux executable
`/tmp/erpl-adt-proxy-117/build/erpl-adt`, reporting `2026.11.30-dev`, SHA-256
`de6a1092890e2947af2f0e91f138a1283197c9f2718cf6a18151f269c31a032a`.
It was copied into the isolated installation directory for the walkthrough.
This verifies the built-binary installation route, not a fresh download from
PyPI or an archive signature. The local disposable A4H test used HTTP on
localhost:50000; the public Basic example requires verified HTTPS.

## Remaining acceptance

- Native Windows operational-block acceptance passed on 2026-12-02; see the
  exact snapshot and artifact binding below. Full interactive PowerShell setup
  remains separate from the operational-block test.
- External Claude review and two follow-ups completed; confirmed findings were addressed.
- Run required final regressions before closure and link the implementation PR.
- The MCP verifier uses a real subprocess. It does not prove that an independently
  launched Claude Desktop GUI inherited the same credentials or environment.

The shared host live-suite lock was held for the real SAP tests. Tests from a
different host must be coordinated; a VM-local lock does not serialize host tests.

## Claude review corrections

External Claude review identified six areas to tighten: native-store launch
advice versus YAML launch entries, environment precedence, shell-state leakage,
PowerShell encoding, Bash versus zsh setup, and acceptance strength. The guide now
makes the launch methods distinct, captures effective configuration, names ambient
password overrides, scopes Bash settings to a subshell, and uses scoped UTF-8
console decoding plus BOM-free report writing on PowerShell. Bash is explicitly
required for the Unix password prompt. The README quotes search globs and reuses
the walkthrough's executable/profile variables.

The test was strengthened first and failed on the missing effective report. After
correction it passed with source assertions, a conflicting project-local credential
file that remains unchanged, the exact returned object name, and read-only probes
that expose stale host/password overrides. The documented YAML template is now
executed after substituting only the local test destination values. Its marker
was introduced after the corresponding test failed, then the full walkthrough
passed again in 1.32 seconds. The walkthrough is now separate from the health/
discovery smoke marker; the earlier 15-test smoke result included it.

The test checks the operational command blocks, not interactive password entry or
fresh package-index installation. TLS trust with the documented CA field and the
PowerShell blocks still require their own live acceptance. A Claude follow-up
review is running; issue #120 records these limits and remains open.

## Verified HTTPS and executable PowerShell follow-up

The guide's commands and YAML now pass against real A4H in Bash and PowerShell
7.7.0 on Linux, with both HTTP and verified HTTPS. The HTTPS case opens a bounded
local CONNECT tunnel to A4H, retains the certificate hostname and explicit CA,
and never changes DNS, the host trust store or SAP configuration. A separate
wrong-hostname run is rejected at the TLS stage and stops before discovery/MCP.
The failure stage proves TLS rejection; the mismatch reason follows from the
controlled setup, not from a dedicated hostname-only error code.

PowerShell exposed a real error-reporting defect: doctor failed correctly but the
helper threw before saving its JSON report. That missing-file assertion failed
red; after moving report writing before the saved-exit-code throw, all four
HTTP/HTTPS × Bash/PowerShell cases passed, including non-ASCII paths. The combined
health and first-run run passed **18 tests in 10.62 seconds**. This uses actual
PowerShell execution on Linux, not native Windows acceptance.

Binary: `/tmp/erpl-adt-tls-hostname-130/build/erpl-adt`, SHA-256
`c3f4db69029b6376d02c5b833054d10b7b35cb05c90ecd5c3d2899375ad7f41d`.
Portable PowerShell came from Microsoft's `PowerShell/PowerShell` release
`v7.7.0`; its archive matched `hashes.sha256`:
`c89d9c682d2c403dfe726f3df948e359675235a5bd6fab535776de69729ca0cb`.
It was extracted into a private tool cache, not installed system-wide.

For HTTPS acceptance, supply these nonsecret environment settings in addition to
`SAP_PASSWORD` and `ERPL_ADT_BINARY`:

```bash
export SAP_FIRST_RUN_TLS_HOST=a4h.wdf.sap.corp
export SAP_FIRST_RUN_TLS_PORT=50001
export SAP_FIRST_RUN_TLS_CA=/absolute/path/to/trusted-sap-ca.pem
# Optional controlled routing when the certificate name is not locally resolvable:
export SAP_FIRST_RUN_TLS_UPSTREAM_HOST=127.0.0.1
export SAP_FIRST_RUN_TLS_UPSTREAM_PORT=50001
uv run pytest -q test_68_first_run.py -m 'not bw' --tb=short
```

Run from `test/integration_py`. HOST is the certificate hostname, PORT the logical
HTTPS service port, and CA a trusted PEM bundle. UPSTREAM_HOST/PORT only tell the
local test tunnel where to connect; they do not replace TLS identity checks.
If all TLS settings are absent, HTTPS is explicitly skipped. Partial settings
fail instead of silently skipping. Missing shells are also explicit skips.
Those skips do not satisfy acceptance. Add `pwsh` to PATH to exercise PowerShell 7;
on Windows the test additionally selects `powershell.exe` for Windows PowerShell.

Final incremental Claude review found no blockers. Optional follow-ups applied:
label the CONNECT route accurately, document the TLS settings, reject partial
configuration and check the negative tunnel's method/authority/credential scope.
Native Windows execution, interactive setup and final closure gates remain open.

## Interactive Bash setup and paste regression

The Bash case now runs in an actual terminal, with inherited `ADT_*` values and
Bash startup hooks/functions removed. It pastes the documented setup block,
waits for the anchored silent password prompt with terminal echo disabled, enters
the password through the terminal, then executes the documented checks. The
transcript and generated files are checked for leakage using boolean assertions
that do not print the password when they fail. No password is passed in argv.

External review found that a separate `export` line could be consumed by `read`
when a user pasted the block without bracketed-paste support. The actual pasted
block reproduced that failure red before any real password was sent. Putting
read/printf/export together on the final line fixed it; all four HTTP/HTTPS ×
Bash/PowerShell cases passed again in 8.09 seconds. The README's password prompts
are also separate blocks from subsequent deploy/container commands.

Claude's focused follow-up confirmed the prompt oracle, environment isolation and
terminal cleanup changes, with no remaining required fixes. Small follow-ups
avoid signaling a reaped shell's old group and use a strict end-of-buffer prompt
anchor. Native Windows and interactive PowerShell setup remain unverified; the
PowerShell operational blocks still receive the password through their environment.

## Windows acceptance staging and PowerShell prompt check

The staged Windows kit contains the immutable guide/test snapshot at
`e59eeb2e86948321ea36f0ec59c2ee71faa6c6e1`. It verifies copied file hashes,
selects Windows PowerShell 5.1 HTTP and HTTPS cases, and coordinates with the host
live-SAP lock. The guest deletes its isolated environment and pytest base directory;
the host checks both reported case results and the exported JUnit report. External
Claude review found four launcher issues (exit-code retention, optional shell
selection, temporary-directory cleanup and request freshness). They were fixed;
the follow-up reported no remaining blockers. This is staging evidence, not a
completed Windows acceptance run.

A separate local PTY probe pasted the guide's PowerShell password prompt and
SecureString conversion lines into PowerShell 7.7.0 on Linux using a dummy password.
The exported value matched the entered value. The probe used a nonzero terminal
size, handled cursor-position requests, and required a standalone success line,
not an echoed command. No real SAP password or request was involved. This checks
that prompt fragment only; it does not establish Windows PowerShell 5.1 behavior,
full interactive path setup, or native SAP acceptance. Those gates remain open.


## Native Windows operational acceptance — 2026-12-02

Run `deab22bbb6ea48058277892ca9ae6853` passed both real A4H cases under
Windows PowerShell 5.1: HTTP and certificate-verified HTTPS, **2 passed,
2 deselected in 9.20 seconds**, exit 0. Deselected cases were PowerShell 7;
no skipped case was counted as accepted. The test executed CLI and MCP discovery
and object reads from two unrelated working directories with spaced/non-ASCII
paths, and checked configuration precedence, report contents and negative TLS
hostname rejection.

The host independently checked the manifest binding, expected test names and
exported JUnit results. Guest cleanup completed and the host SAP lock was released.
Documentation/test snapshot: `e59eeb2e86948321ea36f0ec59c2ee71faa6c6e1`.
Windows executable SHA-256:
`56f97f6e3fcb86abd9d2081ac5bd7a05fd1f0bf84cd459d0dd04ae2f1885bace`.
Manifest SHA-256:
`7c982db39cf0fa4c4a0706cc5aed30eab2aabb3e86ee3fc5361f8968da050545`.

The preceding run failed at doctor and its detailed reports were deleted by
cleanup; its root cause remains undetermined. Only the diagnostic export changed
before this successful rerun, not the tested product, guide or test snapshot.
The report-export correction received a Claude review with no blockers. This
success establishes the Windows operational walkthrough, not native Negotiate,
a GUI MCP client's environment, or full interactive PowerShell path setup.
