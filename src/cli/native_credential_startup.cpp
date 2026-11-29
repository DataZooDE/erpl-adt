#include <erpl_adt/cli/native_credential_startup.hpp>
#include <erpl_adt/cli/command_router.hpp>
#include <erpl_adt/config/session_factory.hpp>
namespace erpl_adt {
bool NeedsNativeCredentialStartup(const CommandArgs& arguments) {
    if (arguments.flags.count("help") || arguments.action == "help" ||
        arguments.action == "--help" || arguments.action == "-h") return false;
    if (arguments.group == "profile")
        return arguments.action == "enroll" || arguments.action == "remove";
    const auto configuration = ResolveSessionConfiguration(arguments.flags, ".adt.creds",
        std::chrono::seconds(kDefaultReadTimeoutSeconds), CredentialResolution::ReferencesOnly);
    return configuration.IsOk() && configuration.Value().requires_native_credentials;
}
}
