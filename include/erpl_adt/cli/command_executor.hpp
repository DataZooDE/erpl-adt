#pragma once

#include <erpl_adt/adt/search.hpp>
#include <erpl_adt/adt/activation.hpp>
#include <erpl_adt/adt/checks.hpp>
#include <erpl_adt/adt/classrun.hpp>
#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/adt/i_xml_codec.hpp>
#include <erpl_adt/adt/service_binding.hpp>
#include <erpl_adt/adt/source.hpp>
#include <erpl_adt/adt/testing.hpp>
#include <erpl_adt/cli/command_router.hpp>
#include <erpl_adt/cli/output_formatter.hpp>
#include <erpl_adt/core/result.hpp>

#include <functional>
#include <iosfwd>
#include <optional>
#include <string>
#include <vector>

namespace erpl_adt {

// Register all ADT operation commands with the router.
void RegisterAllCommands(CommandRouter& router);

// ---------------------------------------------------------------------------
// RunSourceEdit — core read→edit→write logic for `source edit`.
//
// Exposed here for unit-testing with an injectable editor function.
// Production code passes the real LaunchEditor; tests pass a lambda.
//
// Parameters:
//   session     — ADT session (used for ReadSource / WriteSourceWithAutoLock)
//   source_uri  — Full source URI, e.g. /sap/bc/adt/oo/classes/zcl_x/source/main
//   transport   — Optional transport request number
//   activate    — If true, activate object after successful write
//   no_write    — If true, open editor but skip writing back (dry run)
//   editor_fn   — Callable invoked with temp-file path; non-zero = editor failed
//   out         — Stream for success/status messages (default: stdout)
//   err         — Stream for error messages (default: stderr)
//   json_mode   — One JSON document on `out`, as `source write --json` has it
//
// An edit that does not reach SAP is kept in the temp file, and its path is
// part of the message.
//
// Returns 0 on success (including no-change), non-zero on failure.
// ---------------------------------------------------------------------------
using SourceEditorFn = std::function<int(const std::string& path)>;

int RunSourceEdit(IAdtSession& session,
                  const std::string& source_uri,
                  const std::optional<std::string>& transport,
                  bool activate,
                  bool no_write,
                  SourceEditorFn editor_fn,
                  std::ostream& out,
                  std::ostream& err,
                  bool json_mode = false);

// Print top-level help (all groups, global flags, quick-start examples).
// When color=true, uses ANSI escape codes for bold/dim/yellow formatting.
void PrintTopLevelHelp(const CommandRouter& router, std::ostream& out, bool color);

// Print login-specific help.
void PrintLoginHelp(std::ostream& out, bool color);

// Print logout-specific help.
void PrintLogoutHelp(std::ostream& out, bool color);

// Print detailed BW group help with sub-categories and ANSI formatting.
void PrintBwGroupHelp(const CommandRouter& router, std::ostream& out, bool color);

// Check if argv contains a new-style command group (search, object, etc.)
// rather than a legacy deploy subcommand.
bool IsNewStyleCommand(int argc, const char* const* argv);

// Check if argv is a BW group help request (bare "bw", "bw --help", "bw help").
// Returns false for "bw <action> ..." — those are handled by the router.
bool IsBwHelpRequest(int argc, const char* const* argv);

// Handle `erpl-adt login ...` — save credentials to .adt.creds.
int HandleLogin(int argc, const char* const* argv);

// Handle `erpl-adt logout` — delete .adt.creds.
int HandleLogout();

// Returns true if the file at `path` has group- or other-readable permissions
// on POSIX (.adt.creds is supposed to be chmod 600). Always returns false on
// Windows (no equivalent POSIX permission model).
//
// Exposed for unit testing; production callers use it to emit a warning when
// loading a creds file with weak permissions.
[[nodiscard]] bool CredentialsFileHasLooseMode(const std::string& path);

// ---------------------------------------------------------------------------
// Outcome reporters — pure logic extracted for direct unit-testing.
//
// These functions interpret already-fetched result structs and emit output.
// No IAdtSession or HTTP interaction required.
// ---------------------------------------------------------------------------

// Report the outcome of an activation request.
// Returns 0 on success (including nothing-to-activate), 5 if activation failed.
// label is included in the "Activated: …" success message.
// SAP's messages - errors, and the warnings of a success - are written to err.
int ReportActivationOutcome(const ActivationResult& act,
                            OutputFormatter& fmt,
                            const std::string& label,
                            std::ostream& err);

// Resolve an object name (or ADT URI, returned as it is) like every command
// does: an unknown name is NotFound, a name of several objects is an error
// that lists their URIs. `type` limits the search; URIs below a prefix in
// `not_meant` are not counted as long as another one is left.
[[nodiscard]] Result<SearchResult, Error> ResolveObjectInfo(
    IAdtSession& session, const std::string& name_or_uri,
    const std::string& type = "",
    const std::vector<std::string>& not_meant = {});
[[nodiscard]] Result<std::string, Error> ResolveObjectUri(IAdtSession& session,
                                                          const std::string& name_or_uri);

// Resolve `activate` arguments (names or ADT URIs) to activation references,
// in order, for one request. A URI carries type and name derived from it
// (ActivationParamsFromObjectUri). The first argument that does not resolve
// is the error; nothing is activated then.
[[nodiscard]] Result<std::vector<ActivateObjectParams>, Error> ResolveActivationObjects(
    IAdtSession& session, const std::vector<std::string>& names_or_uris);

// What `source read`, `source edit` and `source write` work on.
struct SourceTarget {
    std::string object_uri;  // /sap/bc/adt/oo/classes/zcl_x
    std::string source_uri;  // .../source/main, .../includes/testclasses
};

// Resolve the argument of a source command: an object name, an object URI or
// a source URI. `section` (the --section flag) always decides; without it a
// source URI keeps its own section and everything else means main. `type`
// limits the search for a name. A name that several objects with a source
// have is an error that lists their URIs.
[[nodiscard]] Result<SourceTarget, Error> ResolveSourceTarget(
    IAdtSession& session, const std::string& name_or_uri,
    const std::optional<std::string>& section, const std::string& type = "");

// Print a unit test run as text: every class and method with its alerts, and
// a note when there was nothing to run.
void PrintTestRun(const TestRunResult& run, std::ostream& out);

// Outcome exit codes. The run itself worked; these say whether its outcome
// should stop a script or agent gating on $?. The same code applies in text
// and JSON mode — JSON still carries the details on stdout.
//   5 — an object failed to activate
//   7 — a unit test method failed (no test methods at all is not a failure)
//   8 — ATC found a priority-1 finding (priority 2/3 do not fail the run)
//   8 — the syntax check reported an error (type E, A or X)
[[nodiscard]] int ActivationExitCode(const ActivationResult& act);
[[nodiscard]] int TestRunExitCode(const TestRunResult& run);
[[nodiscard]] int AtcExitCode(const AtcResult& atc);
[[nodiscard]] int SyntaxCheckExitCode(const std::vector<SyntaxMessage>& messages);

// Report the output of a class run (object run) request.
// Returns 99 if the output starts with "Error:", 0 otherwise.
// In JSON mode the class name and output are emitted via fmt.
// In plain mode normal output is written to out.
int ReportClassRunOutcome(const ClassRunResult& cr,
                          OutputFormatter& fmt,
                          std::ostream& out);

// Report the outcome of `service publish|unpublish` (#104). SAP answers the
// job with HTTP 200 either way; the verdict is its SEVERITY. Exit 0 when it is
// OK, 5 otherwise - in JSON mode too, where the JSON keeps severity and texts.
[[nodiscard]] int ServicePublishExitCode(const ServicePublishResult& result);
int ReportServicePublishOutcome(const ServicePublishResult& result,
                                OutputFormatter& fmt,
                                std::ostream& out,
                                std::ostream& err);

// Print an actionable TABL/DT annotation hint to err_stream when
// source_uri contains "ddic/tables" and err.message contains "can't save".
// No output is produced if either condition is not met.
void PrintTableAnnotationHintIfNeeded(const Error& err,
                                      const std::string& source_uri,
                                      std::ostream& err_stream);

} // namespace erpl_adt
