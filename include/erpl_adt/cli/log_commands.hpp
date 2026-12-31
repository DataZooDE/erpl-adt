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
};

// log app / jobs / gateway / show (docs/log-export.md).
void RegisterLogCommands(CommandRouter& router, LogCommandContext context);

}  // namespace erpl_adt
