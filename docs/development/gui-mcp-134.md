# #134: SAP access from MCP clients that start erpl-adt themselves

Issue #134 asked for proof that a client started independently of the setup terminal
gets the intended credentials, and for setup guidance that keeps passwords out of MCP
JSON. The owner chose to verify with the command-line clients Claude Code, Codex and
agy instead of clicking through Claude Desktop (2026-12-05).

## What the clients pass to an MCP server

Measured with a probe server that reports the environment and working directory it
was started with. Each client ran headless from a terminal with an extra marker
variable and a `SAP_PROBE134` variable exported.

| Client | Environment of the server | Working directory |
| --- | --- | --- |
| Claude Code 2.1.332 | full terminal environment, both variables present | the client's |
| agy 1.5.17 | full terminal environment, both variables present | the client's |
| Codex 0.174.0 | `HOME`, `LANG`, `LOGNAME`, `PATH`, `SHELL`, `TERM`, `USER` only | the client's |

Codex's `env_vars = [...]` on a server entry passes the named variables on. This was
confirmed with the probe; the values stay out of the configuration file. Without it, a
Codex-started server has neither a password variable nor `DBUS_SESSION_BUS_ADDRESS`,
which the Linux Secret Service needs.

## Findings fixed in this change

1. A missing credential made `mcp` exit at startup. A desktop client shows that only as
   "server failed". Now the server starts, and each SAP tool call returns
   `The MCP server has no SAP credential: ...` with the remedy. It tries again on every
   call (`DeferredCredentialSession`).
2. `setup` could not generate a named-profile launch, and it knew neither agy nor Codex
   nor any client's default configuration file.
3. `setup verify-mcp` passed on terminal variables the client would not have. It now
   lists them and offers `--clean-env`.
4. Named profiles with a stored password never worked on KDE: `ksecretd` (KWallet 6)
   answers `OpenSession("plain")` with an empty byte array, which was rejected, so the
   store was "unavailable". Found when the acceptance below ran against KWallet.
   Before the fix, `profile enroll` failed. After it, enroll, show and remove work.

## Acceptance against A4H

`scripts/ci/mcp_client_acceptance.py` (see its docstring) writes the entry with
`setup mcp --write`, runs each client headless with only `adt_discover` and
`adt_read_object` approved, and judges by the tool output in the client's own log.
`"changed_by"` and `CLAS/OC` count as a read; `MCP credentials` counts as a credential
error. Codex and agy configuration files are backed up and restored, and agy's tool
cache for the test server is removed. Their checksums were compared before and after.

Host: Arch Linux, kernel 7.3.5, KWallet 6.32 as the Secret Service. SAP: local A4H
trial. Branch `fix/gui-mcp-134`.

| Case | Claude Code | Codex | agy |
| --- | --- | --- | --- |
| YAML profile, password variable set in the terminal | read | read (through `env_vars`) | read |
| YAML profile, client started with only `HOME`, `PATH`, `USER`, `LOGNAME`, `LANG`, `TERM`, `SHELL` | credential error | credential error | credential error |
| Named profile, password in KWallet, no password variable anywhere | read | read | read |

No client log contains the password. The KWallet entry was removed with
`profile remove` at the end of the run.

Final run (2026-12-05): commit `691781b`, binary SHA-256
`9f3e2a202ecf84586c8812350a8900681758cdf8140a4e7a98621799dce7a98c`, Claude Code 2.1.337,
Codex 0.174.0, agy 1.5.22. All 9 client cases passed, judged from tool results only.
A tenth case also passed: `setup verify-mcp --named-profile ... --clean-env`, the check
the docs recommend. The Codex and agy configuration files had the same checksum before
and after the run.

One earlier run of the same cases had all three Codex cases exceed the 300-second limit,
and the `verify-mcp` case fail inside its 30-second limit. Run alone right afterwards,
the `verify-mcp` case passed. The complete rerun above passed all ten cases. The cause of
that one slow run was not identified.

## Crew review

Two rounds (usability, security, correctness and testing, on Claude, Codex and Muse).
These findings were confirmed and fixed with tests:

- Only a credential that can change at runtime is deferred, with a hint matched to its
  cause. Any other error still exits at startup, for example a named profile used for
  another destination.
- A deferred server keeps the destination and user it started with.
- `LogonUserName()` returns the configured user before the first session exists.
- An imported (not enrolled) named profile still needs its password variable: Codex's
  `env_vars` includes it, and `setup` warns.
- A terminal `SAP_PASSWORD` is refused when it would mask the profile.
- `XDG_CONFIG_HOME` is forwarded.
- `--clean-env` keeps the session bus.
- Codex conflict detection parses TOML key paths.
- The acceptance verdict reads only tool results.

## Not shown

- **Claude Desktop GUI**: not clicked. It starts servers from the same JSON shape as
  Claude Code. The desktop-like environment case reproduces what an app started from a
  menu passes on, but its exact environment on macOS and Windows was not measured.
- **Windows and macOS**: not run. This covers the Credential Manager and Keychain routes,
  the Windows `LOCALAPPDATA` forwarding for Codex, and Claude Desktop's default
  configuration paths. Those paths are the known locations of Claude Desktop, not
  checked on a machine here.
- **Other clients** (Cursor, VS Code and others) and **SNC or Kerberos** from a client:
  the SNC library and `KRB5CCNAME` must reach the server like any other variable. This
  was not tested.
- **Large answers**: Claude Code stores the `adt_discover` answer (about 190,000
  characters) in a file instead of showing it. That is the client's output handling,
  not a failed call.
