# Import SAP GUI connections

`landscape` reads a local SAP GUI landscape XML file and creates a new erpl-adt
YAML profile. It does not connect to SAP during import. Run `doctor` afterwards
with the generated profile to check the actual connection.

This imports SAP GUI landscape settings, including those used to create an
Eclipse ADT project. It does not read Eclipse project metadata or Eclipse secure
storage. Project-specific overrides must be supplied explicitly.

## Platform coverage

The importer targets the same Linux, macOS and Windows builds as erpl-adt.
Current acceptance evidence covers Linux using SAP GUI for Java 7.80 converter
output and live A4H Basic/SNC connections. Importer process tests pass on Linux,
Windows x64 and both supported macOS architectures. Windows UTF-8 arguments and
file paths require Windows 10 version 1903 or newer (or Windows Server 2022 or
newer). The MSVC build opts into the UTF-8 process code page; system-wide locale
settings need not be changed. This does not change a terminal's output code page.
A Windows SAP Logon-generated enterprise landscape and native Windows SAP SSO
have not yet been verified; cross-platform fixture tests do not establish those
cases.

## Select a destination

Obtain a local copy of your SAP GUI landscape and list its destinations:

```sh
erpl-adt landscape list SAPUILandscape.xml
```

The filename is not significant; SAP GUI for Java also uses
`SAPGUILandscape.xml`. Each result includes a UUID, name and route type. Select by
UUID when names are duplicated. Names containing spaces must be quoted.

## SNC connection

```sh
erpl-adt landscape import SAPUILandscape.xml \
  --destination '<destination-uuid>' --output dev.yaml \
  --snc-library '/path/to/your/SNC/provider' --client 040

erpl-adt --config dev.yaml doctor
```

On Windows, quote the provider path if it contains spaces. The library must match
the architecture of erpl-adt and must be installed separately. The importer
preserves the SNC partner name and protection level; it does not copy a library,
private key or credential. Authentication uses the locally configured provider.
SNC protection levels 1, 2, 3 and 9 are supported. Value 0 and legacy -1 without
a partner name use the password-connection path below. Legacy -1 with a partner
is rejected because its authentication intent is ambiguous. Other protection
levels are rejected; the importer does not guess their meaning.
Direct SNC destinations currently require a standard GUI port `32NN`, from which
the instance number `NN` is obtained.

## Password connection

A GUI port is not an HTTP port. Supply the ADT HTTP or HTTPS port explicitly:

```sh
erpl-adt landscape import SAPUILandscape.xml \
  --destination '<destination-uuid>' --output dev.yaml \
  --http-port 44300 --https --password-env SAP_PASSWORD

erpl-adt --config dev.yaml doctor
```

Set `SAP_PASSWORD` in your process environment using your normal secret handling
before running `doctor`. The generated file contains the environment variable
name, never its value. HTTPS uses normal certificate verification; configure a
trusted CA in the connection profile when the server uses a private CA.

`--client`, `--user` and `--language` override the selected destination's values.
A missing client must be supplied. Password connections also need a user.
Languages use two-letter ISO codes such as `DE` or `EN`; clients such as `040`
retain their leading zero.

## Shared landscapes and unsupported routes

Local XML includes require an explicit directory boundary:

```sh
erpl-adt landscape list ./landscapes/local.xml --include-root ./landscapes
```

Use the same `--include-root` option when importing. Includes are resolved relative
to their containing file and must remain within that directory after resolving
symlinks. Remote URLs and network-share includes are refused. Missing files,
cycles, duplicate service UUIDs and size/depth limits produce errors. Obtain local
copies of centrally managed files rather than enabling remote fetching.

Message-server destinations with SNC can be imported; see [logon-group connections](message-server.md)
for configuration, DNS requirements and supported limits. SAProuter routes, custom SNC GUI ports and
secure-without-SSO connections are rejected instead of silently dropping routing
or authentication settings. Service references are resolved across the allowed local files. Explicit local
attributes override the referenced service, so a personal client or language can
coexist with centrally maintained SNC settings. Missing targets and cycles are
reported as errors.

Existing output files are never overwritten. Choose a new path and inspect the
result before replacing an existing profile. Source landscapes remain unchanged.
Passwords, SSO tickets, private keys and startup commands are not imported or
executed. Profile files still contain connection metadata, so handle them according
to your organization's policy.

## Automation and verification

Add `--json` to either command for structured output with `schema_version: 1`.
Import failures return a nonzero exit code and do not produce a usable profile.
A successful import proves that settings were translated, not that the SAP
connection works. After `doctor`, exercise discovery and an object read against
the intended system before adopting the profile.

CI runs the importer process tests on all four build platforms, using synthetic
fixtures, controlled SAP converter output and a local HTTP server. This checks
Unicode paths, profile serialization and local include handling in each native
binary. Fixtures and provenance are in `test/testdata/landscape`.

Real SAP acceptance is a separate gate; offline tests do not establish it. The
Basic and SNC acceptance cases have passed against local A4H on Linux using SAP
GUI for Java converter output. Native Windows SAP Logon and enterprise landscape
coverage remain unverified.

For repeatable live acceptance, set `SAP_LANDSCAPE_TEST_FILE` to a local landscape
and `SAP_LANDSCAPE_TEST_DESTINATION` to the selected UUID. Set either
`SAP_LANDSCAPE_SNC_LIBRARY` (keeping provider settings such as `SECUDIR`) or
`SAP_LANDSCAPE_HTTP_PORT` and `SAP_PASSWORD`. For HTTPS also set
`SAP_LANDSCAPE_HTTPS=1`. Local includes require `SAP_LANDSCAPE_INCLUDE_ROOT`.
The selected connection must provide access to `CL_ABAP_RANDOM`.

From `test/integration_py`, run:

```sh
uv run pytest -v test_57_landscape.py -k live_import
```

This creates a profile in a clean temporary directory, runs doctor, discovery and
an object read, and checks that the source and profile remain unchanged. It skips
when no landscape is supplied; a skip is not acceptance evidence. Set
`ERPL_ADT_BINARY` to test a particular build.
