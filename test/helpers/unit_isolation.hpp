#pragma once

#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace erpl_adt::test {

// Destinations the unit binary tried to reach and was refused, since the last
// call. Only recorded where connect() can be intercepted (Linux).
std::vector<std::string> TakeBlockedConnections();

// While alive, the environment names a destination that nothing listens on. For
// tests that run a real command handler, which builds a session before it fails:
// without this it would log on to the default, localhost:50000.
class UnreachableDestination {
public:
    UnreachableDestination();
    ~UnreachableDestination();
    UnreachableDestination(const UnreachableDestination&) = delete;
    UnreachableDestination& operator=(const UnreachableDestination&) = delete;

private:
    std::vector<std::pair<std::string, std::optional<std::string>>> previous_;
};

}  // namespace erpl_adt::test
