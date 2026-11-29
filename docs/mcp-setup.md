# Configure an MCP client

`erpl-adt setup mcp` generates a launch configuration for Claude Code or Claude
Desktop from an installed executable and an existing SAP YAML profile. It does
not contact SAP or change the profile. Preview is the default; writing requires
`--output` and `--write`.

## Prepare the connection

Keep the executable and profile at stable locations. Use absolute paths inside
the profile for certificate files, private keys, CA bundles, SNC libraries and
`log_file`: a GUI client can start its server from a different working directory.
Setup rejects relative values for these fields rather than silently changing
what they refer to.

For password authentication, use `connection.password_env` to name an environment
variable. Setup does not copy that variable's value into the generated JSON.
Supply it to the process launching your MCP client. A terminal export does not
necessarily reach an already-running desktop application. SNC likewise needs
its provider and any required provider environment available to that process.

Check SAP access first:

```sh
erpl-adt --config /absolute/path/sap.yaml doctor
```

## Claude Code

Preview the generated entry for your project's `.mcp.json`:

```sh
erpl-adt setup mcp --client claude-code \
  --executable /absolute/path/erpl-adt --profile /absolute/path/sap.yaml \
  --output /absolute/path/project/.mcp.json
```

After reviewing the JSON, repeat with `--write`. Output includes only the
generated launch settings, so existing client secrets are never printed.
Existing unrelated MCP servers
and top-level settings are preserved. A conflicting `erpl-adt` entry is refused;
choose another `--name`, or explicitly use `--replace-server` to replace its
command, arguments and transport type. Additional fields such as `env` are
preserved but omitted from preview output.
Writing an identical entry is allowed. Malformed existing JSON is refused.

## Claude Desktop

Use `--client claude-desktop` and select the client configuration file through
Claude Desktop's developer settings. Pass that file as `--output`, preview the
merge, then repeat with `--write`. The destination directory must already exist.
Quote paths containing spaces, including Windows executable and profile paths.

Generated entries use an absolute executable and profile path, with a JSON
argument array. They do not depend on a shell, PATH lookup, or the client's
working directory. Relative command-line input paths are resolved at setup time.
Restart the client after changing configuration or its environment.

## Diagnose startup separately from SAP access

A successful MCP initialization proves that the executable starts and speaks
MCP. It does not prove SAP connectivity or authorization. With valid local
configuration, initialization can succeed while SAP is offline; a subsequent
SAP tool call will report the connection failure.

If the configured password environment variable is absent, startup reports its
name and stops. Set it in the client's launch environment and restart the client.
Do not put passwords into the generated argument list or paste secrets into an
issue. Use the [connection diagnostic guide](doctor.md) for SAP connection
failures and the tracing documentation before sharing diagnostic output.

## Current verification scope

Process tests exercise generated launch commands for both JSON formats from an
unrelated directory, with paths containing spaces and a clean home directory.
They also cover preview, merge, explicit replacement, malformed input and profile
path validation. This is protocol-level evidence, not evidence that the Claude
Desktop GUI has been tested. Actual client and live SAP acceptance are separate
checks.
