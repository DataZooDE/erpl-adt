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

For an MCP client, `erpl-adt setup mcp --named-profile DEV` writes that launch
into the client's configuration; see the [MCP setup guide](mcp-setup.md).

The import currently stores the YAML `connection` section. It does not store
deploy repositories, tracing, log output settings or top-level timeouts. Supply
`--timeout` when connecting if the destination needs a longer timeout. An imported
profile always uses certificate verification; an `insecure` setting is not copied.
Use the original `--config` file when those additional YAML settings are needed.

Certificate, private-key, CA and SNC-library references must be absolute paths.
Neither the referenced files nor passwords are copied into the store. An SNC
profile uses the installed local provider and its existing credential setup.

## Enroll a Basic password in the OS store

On Linux, with an existing unlocked Secret Service keyring, set a password
environment variable in your shell and run:

```sh
erpl-adt profile enroll /absolute/path/dev.yaml --name DEV --password-env DEV_PASSWORD
erpl-adt --profile DEV profile effective --json
erpl-adt --profile DEV doctor
```

Enrollment reads the password from the explicitly named variable. Connection
settings follow normal flags, environment, then YAML precedence. Host, port,
HTTPS mode (including explicit `https: false` for HTTP), user and client must
be supplied; enrollment never guesses these fields. It creates a new
profile name, writes the credential to the OS store and verifies readback before
installing the profile. It does not contact SAP, select the destination, or change
the source YAML. Run `doctor` to verify actual SAP access. The source must describe
Basic authentication; import certificate or SNC profiles instead.

The profile JSON contains connection settings and a stable credential ID, never
the password. Other CLI and MCP processes resolve that ID through the same user's
OS store. Native passwords are bound to host, port, HTTP/HTTPS mode, user, client
and trusted CA path. TLS verification overrides are refused during enrollment.
Explicitly configured HTTP destinations remain supported; use HTTPS where it is
available.

Explicit password flags and password environment overrides still take precedence
over native credentials. `profile effective` shows `profile:DEV:native` when the
native source is selected, or the overriding source otherwise. Clear ambient
`SAP_PASSWORD`/`ERPL_ADT_PASSWORD` when you want the enrolled credential to be used.
The effective report does not open the OS store.

`profile remove DEV` removes the profile and its native credential. Removal of a
selected default is refused until `profile deselect` clears it. Native storage must be available; failure messages
identify incomplete cleanup rather than silently falling back to plaintext.
Enrollment is distinct from migrating an existing `.adt.creds`: it does not
remove any plaintext credential from an existing file.

Native enrollment and CLI/MCP resolution are validated on Linux, Windows and
both macOS targets. Legacy migration has additional acceptance gates described below.

## Migrate an existing Basic credential file

Preview the exact source file before applying the migration:

```sh
erpl-adt profile migrate .adt.creds --name DEV --json
erpl-adt profile migrate .adt.creds --name DEV --apply
erpl-adt profile effective --json
erpl-adt doctor
```

Preview reads the source and reports connection metadata without printing its
password, opening the native credential store, contacting SAP or writing files.
`--apply=false` also previews. Migration does not use connection environment
variables to reinterpret the source: the host, port, HTTPS mode, user and client
must be present in the file. Malformed JSON, duplicate keys, unknown fields,
invalid identities and disabled TLS verification are rejected. Relative CA paths
are resolved from the source file's directory.
Connection and selector flags are rejected rather than silently ignored; edit
the source settings deliberately before migration. Sources with multiple hard
links are refused because replacing one link would leave plaintext in the others.

Applying creates a new named profile and verifies its native password before
replacing the source with a reference containing the profile name and stable ID.
It does not select a global default. Existing names are refused. Other CLI and
MCP processes in that directory can continue using `.adt.creds`; `profile
effective` reports `profile.source: legacy_reference` and a native password
source. Normal explicit selector and default-profile precedence still applies.

Removing the profile breaks its references. Recreating the same name produces a
new ID and does not reconnect old references to the new destination. `logout`
removes only the local `.adt.creds` reference; `profile remove DEV` separately
removes the named profile and native credential. `login` refuses to replace a
reference with a plaintext password file. A project-local reference does not
authorize loading an SNC library; that still needs an explicit trusted source.

Migration locks the legacy file before the profile store and checks that the
source has not changed while the command is running. A separate preview command
does not reserve or freeze the source for a later invocation. A failure before replacement leaves
the source unchanged. If the reference may already have been installed, its
profile and native credential are retained and the error reports the credential
ID. Inspect the effective configuration and source before retrying an uncertain
write; do not delete the credential while a profile may still reference it.

The current migration command accepts Basic credentials only. Certificate and
SNC settings remain importable through connection YAML. It does not create a
plaintext backup or remove backups made by other tools. Do not commit or attach
legacy credentials, key files, or interrupted `.profiles-*.tmp` files to issues.
Include `.adt.creds`, `.adt.creds.lock` and `.profiles-*.tmp` in project ignore rules.

Native-store migration followed by CLI/MCP requests to a controlled HTTP server
passed on Linux, Windows x64 and both macOS architectures at `2d4057a`
([CI evidence](https://github.com/DataZooDE/erpl-adt/actions/runs/46301193823)).
The Windows run also verified that first creation and replacement of a legacy
credential file both produce a protected current-user-only access list, even
under a broadly readable parent directory. The follow-up four-platform run at
`36982a2` also passed. Live A4H native enrollment and migration passed doctor,
discovery, object reads and credential removal. A fresh-home acceptance switched
between two SAP users through CLI and MCP and checked `sy-uname` and `sy-mandt`
returned by a temporary ABAP class. Named-profile deployment acceptance also
checks that local deployment records use the same destination as the SAP session.
The full SAP regression suite remains required before release.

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
`legacy`, or `default`. `ignored:environment:<variable>` marks an SNC setting of the
environment that is not used because the authentication is not SNC. Saved password references use `<source>:password_env`; OS credentials use `<source>:native`.
Password values are always redacted. A null password with
source `unset` or `not_applicable` means no Basic credential source was chosen.

`credential_reuse_allowed: false` means the destination or identity was changed
and the saved password reference cannot be used for that connection. Its source
is `blocked:<source>:password_env` or `blocked:<source>:native`, its password is null, and the reference is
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
is refused; run `profile deselect` or select another destination before removing it:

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

## Acceptance status

The branch has real A4H acceptance for named Basic and SNC profiles: doctor,
discovery and reading `CL_ABAP_RANDOM`. CLI and actual MCP subprocesses also
exercise flag, environment and selected-default selection against a controlled
HTTP peer. Separate native processes test concurrent writers and disk-sync errors.

Legacy-credential migration remains under validation for issue #114. Native
macOS and Windows acceptance are described below.
Plaintext passwords are currently refused on import; use `password_env` or SSO.
Current-head live migration, server-side user/client verification and full SAP
regressions remain pending. Native Windows SAP SSO acceptance is not claimed.

### Linux native-store developer acceptance

The Linux adapter uses the existing user's Secret Service over a local session
bus. It does not start a daemon, unlock a keyring, or write a plaintext fallback.
No session bus, unavailable service, locked keyring and denied access remain
explicit failures. Headless automation can continue using `password_env`.
GNOME Keyring and KDE's KWallet (`ksecretd`) both work; KWallet was verified with
version 6.32 (#134).
Linux enrollment, selection, CLI/MCP resolution and removal use this adapter.
The isolated Linux test also exercises the Basic migration command and subsequent
CLI/MCP authentication through its stable reference.

Run its isolated acceptance test with:

```sh
cmake --build build --target erpl-adt erpl_adt_native_credential_peer
uv run --no-project python scripts/ci/native_credential_smoke.py --peer build/test/erpl_adt_native_credential_peer
```

The test host needs `dbus-run-session`, `gdbus` and `gnome-keyring-daemon`.
An extracted daemon can be supplied with `--daemon /absolute/path/to/gnome-keyring-daemon`.
The script also checks actual CLI enrollment/removal and CLI/MCP authentication
against a local HTTP test peer using credentials retrieved from the native store.
The script creates private buses without service activation and temporary home
and keyring directories. It verifies persistence after restarting the daemon,
refused overwrites, removal, locked/unavailable/denied access, and persistence in keyring files without the planted plaintext secret. Without the optional
`--sap-config` flag it uses no SAP credentials; it never uses the desktop keyring. Build and release CI run it on Linux.

D-Bus is statically linked through the Linux-only vcpkg overlay; CMake rejects a
shared-library replacement and the acceptance test checks runtime dependencies.
The release includes the upstream notices in `DBUS-LICENSE`. No `secret-tool`,
GNOME executable or D-Bus shared library is required by the shipped client.
The running OS Secret Service itself remains necessary for native storage.

### Optional live SAP native-credential acceptance

With a Basic connection YAML and its password in `DEV_PASSWORD`, run:

```sh
uv run --no-project python scripts/ci/native_credential_smoke.py \
  --peer build/test/erpl_adt_native_credential_peer \
  --sap-config /absolute/path/dev.yaml --sap-password-env DEV_PASSWORD
```

This tests both enrollment and legacy migration in separate temporary directories
inside the isolated keyring. It removes the password environment variable before
running doctor, service discovery and a read of `CL_ABAP_RANDOM`, then removes
the profiles and credentials. Migration reads use the generated project reference
without an explicit profile selector. The test checks stable IDs, unchanged
destination settings and absence of plaintext or JSON-escaped passwords in its
working files; its temporary legacy file is removed even on failure. It makes no SAP mutations and does not modify the input YAML or the
desktop keyring. The password is passed through the inherited environment, not
command-line arguments or profile JSON. This supplements the local HTTP CLI/MCP
checks; it does not establish Windows/macOS native-store support.

### Windows native-store acceptance

The Windows adapter uses generic Windows Credential Manager entries named
`de.datazoo.erpl-adt.profile/<profile-id>`. Entries persist for the current Windows
user on this computer (`CRED_PERSIST_LOCAL_MACHINE`); they do not roam. The stored
payload binds the password to the profile ID and connection identity. Passwords
are not written to the profile JSON file.

The adapter does not display a credentials dialog. A Windows logon session that
cannot persist generic credentials returns an unavailable-store error instead of
falling back to a file. A missing entry, an access-denied error, and a conflicting
existing entry are reported separately. A profile's display name is never used as
the credential key. Enrollment owns a fresh random ID and holds the profile-store
write lock; existing credential targets are refused rather than updated.

Windows CI runs `scripts/ci/native_credential_platform_smoke.py` against the actual
Credential Manager. It checks cross-process persistence, duplicate rejection,
removal and size limits, then runs real CLI and MCP processes against a local HTTP
test server to verify native password resolution and changed-identity rejection.
It also exercises CLI enrollment, legacy migration and removal. It creates only random test IDs and
removes its test credentials afterward. This is native-store and CLI integration
coverage; it does not prove a connection to a live SAP system from Windows.

The Windows x64 checks passed at `2d4057a` in
[the four-platform CI run](https://github.com/DataZooDE/erpl-adt/actions/runs/46301193823).
The separate private-file acceptance checks first creation and replacement under
a broadly readable parent directory: both results must be owned by the current
user, have a protected user-only ACL, remain readable by the CLI, and leave no
temporary files. This evidence does not establish Windows SAP SSO.
See Microsoft's [generic credential and persistence documentation](https://learn.microsoft.com/en-us/windows/win32/api/wincred/ns-wincred-credentialw)
for the OS storage semantics.

### Recovering the only selected profile

`erpl-adt profile deselect` clears the saved default without deleting any profile
or credential. It needs neither a working credential store nor a SAP connection.
This also makes a broken default removable when it is your only profile:

```sh
erpl-adt profile deselect
erpl-adt profile remove DEV
erpl-adt profile enroll dev.yaml --name DEV --password-env SAP_PASSWORD
erpl-adt profile select DEV
```

Removal still requires access to the native credential store, if that profile
uses it. Missing or malformed entries can be cleaned up; locked, denied or
unavailable storage preserves the profile so cleanup can be retried. Deselecting
does not override `--profile` or `ERPL_ADT_PROFILE`. With no explicit selector,
normal configuration precedence resumes, including an existing legacy connection.

### macOS Keychain acceptance

The macOS implementation uses the current user's existing file Keychain through
Security.framework. It has no helper process or command that prints stored
secrets. Before background threads start, native-credential commands configure
noninteractive Keychain access once for that process. SNC, explicit-password,
configuration-only and help commands do not change that policy. The store checks
the policy before and after credential operations and refuses access if prompts
are allowed; it never unlocks a keychain or changes the user's search list.

Library hosts must explicitly call `ConfigureNativeCredentialRuntime()` before
threads or other Security.framework consumers, only if they accept permanently
noninteractive file-Keychain access for their process. The factory never makes
that policy change itself. Other in-process providers must not re-enable prompts.
The adapter does not provide isolation from arbitrary code executing as the same
OS user; profile payloads still bind credentials to the configured SAP identity.

Native macOS acceptance passed on both Mac targets at revision `2d4057a` in
[the four-platform CI run](https://github.com/DataZooDE/erpl-adt/actions/runs/46301193823).
CI uses disposable keychains to check
CRUD, locked storage, cross-process policy isolation, rejection without runtime
initialization, rejection after policy changes, and isolation from another
keychain and the default keychain. Actual CLI enrollment and migration, CLI/MCP
authentication, identity binding and removal also passed with the creating CLI
owning the item.
Access after replacing an unsigned/ad-hoc binary remains unverified; these checks
do not establish live SAP connectivity from macOS. Native migration against the
controlled HTTP peer is covered by the linked run.

Message-server SNC destinations preserve their complete four-field route. See
[logon-group connections](message-server.md) for import, precedence and diagnostics.
