#pragma once

#include <string>
#include <vector>

namespace erpl_adt {

// A diagram that lacks something must say so itself: it is copied without the
// messages that were printed next to it. One "%% warning:" comment per line,
// to be put after the "graph" line.
inline std::string MermaidWarnings(const std::vector<std::string>& warnings) {
    std::string out;
    for (std::string warning : warnings) {
        for (char& c : warning) {
            if (c == '\n' || c == '\r') c = ' ';
        }
        out += "%% warning: " + warning + "\n";
    }
    return out;
}

}  // namespace erpl_adt
