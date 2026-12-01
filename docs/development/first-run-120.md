# First-run onboarding acceptance (#120)

Status: Linux walkthrough and live smoke pass; Windows live acceptance and final
review remain outstanding. This does not close #120 or the native SAP gates in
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

- Execute the marked PowerShell block on actual Windows against SAP, including
  its generated reports and changed-directory assertions. The test selects that
  block only on Windows; Linux success does not count for it.
- Complete external Claude review and address confirmed findings.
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
