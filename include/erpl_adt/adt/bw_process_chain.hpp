#pragma once

#include <erpl_adt/adt/bw_lineage.hpp>
#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>

#include <map>
#include <set>
#include <string>
#include <vector>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// Process chains (TLOGO RSPC): what loads the providers, in which order, and
// when. BW has no Modeling REST resource for them; the definitions are in the
// RSPC* tables, which the ADT data preview reads.
//
// Read only, active version. Not read: runs and logs, and the days of a factory
// calendar a start may depend on.
// ---------------------------------------------------------------------------

// The media type the details read from the tables carry.
inline constexpr const char* kBwChainTablesMediaType = "bw-tables:RSPCCHAIN";

// A process of a chain, as another one refers to it.
struct BwChainStepRef {
    std::string type;
    std::string variant;
    int number = 0;
};

struct BwChainParameter {
    std::string name;
    std::string sign;  // I, E
    std::string option;  // EQ, BT, ...
    std::string low;
    std::string high;
};

struct BwChainObject {
    std::string type;  // DTPA, RSPC, ADSO, IOBJ, PROG
    std::string name;
};

struct BwChainStep {
    std::string type;     // as SAP names it: TRIGGER, DTP_LOAD, CHAIN, ADSOACT, ABAP, ...
    std::string variant;  // of the process type; a DTP and a subchain by their own name
    int number = 0;       // tells the uses of one variant in a chain apart
    int position = 0;     // 1 for the start; else one after the last process it waits for
    std::vector<BwChainStepRef> after_success;  // waits for these to end well
    std::vector<BwChainStepRef> after_failure;  // ... to fail
    std::vector<BwChainObject> objects;         // what it works on, as far as understood
    std::string load_source;  // DTP_LOAD
    std::string load_source_type;
    std::string load_target;
    std::string load_target_type;
    std::vector<BwChainParameter> parameters;  // the process variant (RSPCVARIANT)
};

struct BwProcessChain {
    BwObjectHeader header;
    std::string name;
    std::string description;
    std::string media_type;
    std::string start_type;     // by_chain_or_program, event, immediate, scheduled, other
    std::string start_event;    // event
    std::string start_date;     // scheduled: YYYY-MM-DD
    std::string start_time;     // scheduled: HH:MM:SS
    std::string repeats_every;  // "1 days"; empty: not periodic
    std::map<std::string, std::string> settings;  // RSPCCHAINATTR and RSPCTRIGGER
    std::vector<BwChainStep> steps;               // by position
};

// The chains that run one of `dtps`, directly or through subchains, and the
// subchains of those that load nothing (master data, housekeeping). A subchain
// that only loads other providers is named by its step, not read.
//
// An error if a table could not be read; never a part.
[[nodiscard]] Result<std::vector<BwProcessChain>, Error> BwReadProcessChains(
    IAdtSession& session, const std::set<std::string>& dtps);

// Whether an active chain of that name exists.
[[nodiscard]] Result<bool, Error> BwProcessChainExists(IAdtSession& session,
                                                       const std::string& name);

}  // namespace erpl_adt
