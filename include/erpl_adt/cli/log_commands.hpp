#pragma once

#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/cli/command_router.hpp>
#include <erpl_adt/core/result.hpp>

#include <chrono>
#include <functional>
#include <iosfwd>
#include <memory>

namespace erpl_adt {

// What the `log` commands need from outside; tests inject their own.
struct LogCommandContext {
    // Opens the session for the connection flags of a command. An error is
    // printed by the command.
    std::function<Result<std::unique_ptr<IAdtSession>, Error>(const CommandArgs&)> open_session;
    std::function<std::chrono::system_clock::time_point()> now;
    std::ostream& out;  // data only
    std::ostream& err;  // notices and errors
    // Waits between two rounds of `log tail`, and returns early once `stopped`.
    std::function<void(std::chrono::seconds, const std::function<bool()>& stopped)> wait;
    // Names the system of the connection flags ("host:port/001"), for releases
    // that do not say their own name.
    std::function<std::string(const CommandArgs&)> connection;
};

// log app / jobs / gateway / export / tail / show (docs/log-export.md).
void RegisterLogCommands(CommandRouter& router, LogCommandContext context);

}  // namespace erpl_adt
