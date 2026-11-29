#include <erpl_adt/cli/startup_tracing.hpp>
#include <erpl_adt/cli/command_router.hpp>
#include <erpl_adt/cli/command_executor.hpp>
#include <erpl_adt/config/config_loader.hpp>

#include <string_view>

namespace erpl_adt {
Result<TracingConfig, Error> LoadStartupTracing(int argc, const char* const* argv) {
    // Routed commands have their own option grammar, including positional -c
    // and late -h. Use that parser rather than guessing their meaning here.
    if (IsNewStyleCommand(argc, argv)) {
        const auto parsed = CommandRouter::Parse(argc, argv);
        if (parsed.IsErr()) return Result<TracingConfig, Error>::Ok(TracingConfig{});
        const auto& arguments = parsed.Value();
        if (arguments.flags.count("help") || arguments.action == "help" ||
            arguments.action == "-h") {
            return Result<TracingConfig, Error>::Ok(TracingConfig{});
        }
        const auto config = arguments.flags.find("config");
        if (config == arguments.flags.end()) return Result<TracingConfig, Error>::Ok(TracingConfig{});
        return LoadTracingFromYaml(config->second);
    }

    std::optional<std::string> path;
    std::optional<std::string> argument_error;
    bool help = false;
    bool positional_seen = false;
    std::string command;
    for (int i = 1; i < argc; ++i) {
        const std::string_view argument(argv[i]);
        if (argument == "--help" || argument == "-h" ||
            (argument == "--version" && !positional_seen)) {
            help = true;
            continue;
        }
        if (argument == "--config" || argument == "-c" ||
            argument.substr(0, 9) == "--config=") {
            if (path) argument_error = "Specify --config only once";
            if (argument.substr(0, 9) == "--config=") {
                path = std::string(argument.substr(9));
            } else if (i + 1 < argc && std::string_view(argv[i + 1]).substr(0, 2) != "--") {
                path = argv[++i];
            } else {
                argument_error = "--config requires a YAML file path";
            }
            if (path && path->empty()) argument_error = "--config requires a YAML file path";
            continue;
        }
        // Reuse the command parser's option arity. MCP also has --http, and
        // legacy commands have short verbosity/quiet flags.
        if (CommandRouter::IsBooleanFlag(argument) || argument == "--http" ||
            argument == "--quiet" || argument == "--no-banner" ||
            argument == "-v" || argument == "-vv" || argument == "-q") continue;
        if (argument.substr(0, 2) == "--") {
            if (argument.find('=') == std::string_view::npos && i + 1 < argc &&
                std::string_view(argv[i + 1]).substr(0, 2) != "--") ++i;
        } else {
            if (!positional_seen) command = argument;
            positional_seen = true;
        }
    }
    if (help) return Result<TracingConfig, Error>::Ok(TracingConfig{});
    // These commands do not consume YAML connection profiles.
    if (command == "login" || command == "logout") {
        return Result<TracingConfig, Error>::Ok(TracingConfig{});
    }
    if (argument_error) {
        Error error;
        error.operation = "StartupTracing";
        error.message = *argument_error;
        return Result<TracingConfig, Error>::Err(std::move(error));
    }
    if (!path) return Result<TracingConfig, Error>::Ok(TracingConfig{});
    return LoadTracingFromYaml(*path);
}
}  // namespace erpl_adt
