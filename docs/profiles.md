# Named SAP destinations

Named profiles keep connection settings in one user-level store so CLI and MCP
commands can use the same destination from different working directories.
Importing settings does not contact SAP or select the destination automatically.

```sh
erpl-adt profile import /absolute/path/dev.yaml --name DEV
erpl-adt profile list
erpl-adt profile show DEV --json
erpl-adt --profile DEV doctor
erpl-adt --profile DEV discover services
erpl-adt --profile DEV mcp
```

The import currently stores the YAML `connection` section. It does not store
deploy repositories, tracing, log output settings or top-level timeouts. Supply
`--timeout` when connecting if the destination needs a longer timeout. An imported
profile always uses certificate verification; an `insecure` setting is not copied.
Use the original `--config` file when those additional YAML settings are needed.

Certificate, private-key, CA and SNC-library references must be absolute paths.
Neither the referenced files nor passwords are copied into the store. An SNC
profile uses the installed local provider and its existing credential setup.

## Selection and overrides

Destination selection follows this order:

1. `--profile NAME`.
2. `ERPL_ADT_PROFILE`.
3. A default deliberately selected with `erpl-adt profile select NAME`.
4. The existing project-local `.adt.creds` workflow when no named destination is selected.

**Selecting a default applies across directories and takes precedence over a
project-local `.adt.creds`.** Use `--profile` in scripts to make their intended
destination explicit. Importing another profile does not change the default.
A missing or malformed selected destination is an error, never a fallback to
another system.

An explicit `--config FILE` bypasses the ambient named selection and profile
store. Combining explicit `--config` and `--profile` is an error.

Within the chosen connection, flags override connection environment variables,
which override the saved settings. This includes `SAP_HOST` and `ERPL_ADT_HOST`:
check the invoking shell's environment when a destination behaves unexpectedly.
For passwords, explicit `--password` or `--password-env` wins over
`ERPL_ADT_PASSWORD`/`SAP_PASSWORD`, which win over a saved `password_env` reference.

Changing the host, port, HTTPS mode, trusted CA path, SAP client or user does not authorize reuse
of the named destination's password reference. The command fails before sending
a request unless an explicit credential source is supplied for the changed
destination. Disabling TLS verification also requires that explicit choice.

```sh
erpl-adt --profile DEV --client 100 --password-env CLIENT100_PASSWORD doctor
```

`profile list` and `profile show` never resolve password environment variables.
They show the reference name, not its value. Treat their connection metadata as
internal system information when sharing diagnostics.

## Inspect effective configuration

```sh
erpl-adt profile effective --profile DEV --json
erpl-adt profile effective --config /absolute/path/dev.yaml --json
```

This resolves the same connection settings as CLI and MCP, but does not contact
SAP, load an SNC provider, or look up a referenced password. The `connection`
object contains the resolved values, and `sources` identifies each field's
origin: `flag:<name>`, `environment:<variable>`, `profile:<name>`, `config`,
`legacy`, or `default`. Saved password references use `<source>:password_env`.
Password values are always redacted. A null password with
source `unset` or `not_applicable` means no Basic credential source was chosen.

`credential_reuse_allowed: false` means the destination or identity was changed
and the saved password reference cannot be used for that connection. Its source
is `blocked:<source>:password_env`, its password is null, and the reference is
omitted from the effective connection. Inspection
still succeeds so you can see the conflicting settings. A true value does not
prove that a password is available or accepted by SAP: run `doctor` for that.
An unset referenced password variable therefore does not prevent inspection.

An explicitly empty `--password-env` is rejected; it never falls back to a saved
password. Logon language and SNC system-number/protection defaults are shown
explicitly. The timeout shown is the normal CLI/MCP timeout; `doctor` uses its
shorter diagnostic timeout unless overridden.
This report describes configuration; it does not establish server reachability,
provider availability or SAP permissions.

## Storage and changes

Default storage locations:

| Platform | File |
| --- | --- |
| Linux | `$XDG_CONFIG_HOME/erpl-adt/profiles.json`, or `~/.config/erpl-adt/profiles.json` |
| macOS | `~/Library/Application Support/erpl-adt/profiles.json` |
| Windows | `%LOCALAPPDATA%\erpl-adt\profiles.json` |

`ERPL_ADT_PROFILE_STORE` overrides the file location and must be an absolute path.
This is useful for isolated automation and acceptance tests. Profiles have stable
IDs independent of their position in the JSON document.

Existing names are never overwritten by import. Removing the selected default
is refused; select another destination before removing it:

```sh
erpl-adt profile select QAS
erpl-adt profile remove DEV
```

Writers use an OS lock around the entire update and replace the document
atomically. A busy-store error means another writer holds the lock; retry after
it finishes. The `.lock` file stays on disk intentionally. Its presence does not
mean a writer is active, and deleting it can defeat mutual exclusion.

Malformed JSON, duplicate keys, unexpected fields and oversized documents are
refused. Failed writes before replacement preserve the existing file. A directory
synchronization failure after replacement is reported separately: reread the
store before retrying because the replacement already happened.

## Acceptance and remaining implementation

The branch has real A4H acceptance for named Basic and SNC profiles: doctor,
discovery and reading `CL_ABAP_RANDOM`. CLI and actual MCP subprocesses also
exercise flag, environment and selected-default selection against a controlled
HTTP peer. Separate native processes test concurrent writers and disk-sync errors.

OS credential-store integration and explicit legacy-credential migration are
still under implementation for issue #114.
Plaintext passwords are currently refused on import; use `password_env` or SSO.
These completed checks do not establish the unfinished features or native Windows
SAP SSO acceptance.

### Linux native-store developer acceptance

The Linux adapter uses the existing user's Secret Service over a local session
bus. It does not start a daemon, unlock a keyring, or write a plaintext fallback.
No session bus, unavailable service, locked keyring and denied access remain
explicit failures. Headless automation can continue using `password_env`.
The adapter currently exists below the CLI; migration and native profile selection
are not wired yet, and Windows/macOS adapters remain unfinished.

Run its isolated acceptance test with:

```sh
cmake --build build --target erpl_adt_native_credential_peer
uv run --no-project python scripts/ci/native_credential_smoke.py --peer build/test/erpl_adt_native_credential_peer
```

The test host needs `dbus-run-session`, `gdbus` and `gnome-keyring-daemon`.
An extracted daemon can be supplied with `--daemon /absolute/path/to/gnome-keyring-daemon`.
The script creates private buses without service activation and temporary home
and keyring directories. It verifies persistence after restarting the daemon,
refused overwrites, removal, locked/unavailable/denied access, and persistence in keyring files without the planted plaintext secret. It never uses SAP credentials or
the desktop keyring. Build and release CI run it on Linux.

D-Bus is statically linked through the Linux-only vcpkg overlay; CMake rejects a
shared-library replacement and the acceptance test checks runtime dependencies.
The release includes the upstream notices in `DBUS-LICENSE`. No `secret-tool`,
GNOME executable or D-Bus shared library is required by the shipped client.
The running OS Secret Service itself remains necessary for native storage.
