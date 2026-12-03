#pragma once

#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>

#include <string>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// Does the object at `uri` exist?
//
// Several ADT endpoints answer HTTP 200 for a target that is not there:
// classrun returns "Object X of type CLAS does not exist." as its *output*,
// an ATC run returns an empty finding list, a test run returns "no test
// methods", and a transport release accepts the job. Read literally, each of
// those says the work succeeded — "no findings" is indistinguishable from
// "clean", which is the reading that matters when an agent runs ATC after
// every edit and a typo in the URI looks like a pass.
//
// SAP's own message would be a fragile thing to match on (it is translated),
// so the check is a plain GET: 200 means it is there. A 404 means it is not only
// if the answer comes from the application behind the route; a release without
// that route (SAP_BASIS 7.40 has no /packages/<name>) answers 404 for every
// object. Then the repository search decides, which every release has.
// ---------------------------------------------------------------------------

// Err with a NotFound error when the object is absent, Ok when it is present.
// Error::not_found is ObjectMissing only when absence is proven.
// A transport error (or any status other than 200/404) is passed through, so a
// broken connection never reads as "the object is missing".
[[nodiscard]] Result<void, Error> EnsureObjectExists(IAdtSession& session,
                                                     const std::string& uri,
                                                     const std::string& operation,
                                                     const std::string& what);

}  // namespace erpl_adt
