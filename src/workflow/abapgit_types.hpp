#pragma once

// Private to src/workflow: the per-type handlers behind IClassicTypeHandler.
// One translation unit per abapGit object type (abapgit_type_<type>.cpp).

#include <erpl_adt/adt/abapgit_xml.hpp>
#include <erpl_adt/workflow/abapgit_deploy.hpp>

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace erpl_adt {

std::vector<std::shared_ptr<const IClassicTypeHandler>> MakeClassicTypeHandlers();

std::shared_ptr<const IClassicTypeHandler> MakeDomaHandler();
std::shared_ptr<const IClassicTypeHandler> MakeDtelHandler();
std::shared_ptr<const IClassicTypeHandler> MakeFugrHandler();
std::shared_ptr<const IClassicTypeHandler> MakeTranHandler();
std::shared_ptr<const IClassicTypeHandler> MakeProgHandler();

// --- shared helpers --------------------------------------------------------

// Error for a failed engine operation. SAP's own messages become the text;
// the category follows the evidence, never the (translated) text:
//   1. the engine's "@op KIND LOCK|CTS|AUTH|CHECK" line, set from the FM
//      exception where the engine knows it (e.g. RS_CORR_INSERT),
//   2. T100 ids: enqueue/editor locks (MC601, EU510, DS068, TK106, ...) ->
//      LockConflict (exit 6); other CTS classes TK/TR/TO -> TransportError (9),
//   3. anything else the system rejected -> ActivationError (5).
Error EngineFailure(const std::string& what, const EngineOpResult& result);

// Whether a successful read found the object. The engine always says so
// (EXISTS 0 or 1); without it the answer is unknown, and an error - "does not
// exist" would make a deploy create the object without drift protection.
// `what` as in EngineFailure, e.g. "Reading domain ZA".
Result<bool, Error> ReadExists(const std::string& what, const EngineOpResult& result);

// Runs `ops` and fails on the first operation with rc != 0.
Result<std::vector<EngineOpResult>, Error> RunChecked(IEngineRunner& engine,
                                                      const std::vector<EngineOp>& ops,
                                                      const std::string& what);

// The engine's per-part last changers ("@op CHANGED <part> <user>", "?" for
// unknown): part -> user, "" when SAP records none.
std::map<std::string, std::string> ChangedParts(const EngineOpResult& result);

// The one user every entry names, or "" when they differ / are unknown /
// there are none.
std::string CommonChanger(const std::vector<std::string>& users);

// "<stem>.<part>", e.g. FileName({"DOMA","ZA"}, "xml") == "za.doma.xml".
std::string FileName(const AbapGitObjectKey& key, const std::string& part);

// The <asx:values> payload of one of the object's XML files, ready for the
// engine (compact asXML document).
Result<std::string, Error> EnginePayload(const ObjectFileSet& files, const std::string& file_name);

// A short text field and the number of characters SAP stores for it (#92):
// an element `field` inside an element `container` (local names, at any
// depth). With `id`, only where the sibling <ID> has that value (text pool
// entries: R is the program title). `label` names it in the message
// (default: the field name).
struct TextLimit {
    const char* container;
    const char* field;
    size_t limit;
    const char* id = nullptr;
    const char* label = nullptr;
};

// Refuses (CheckError, exit 8) a short text in `xml` that is longer than its
// SAP field - SAP would cut it, and every later deploy would see a change.
// Lengths are counted in characters (UTF-8 code points), as SAP counts them.
// `object` names the object in the message, e.g. "Function group ZFG".
Result<void, Error> CheckTextLimits(const std::string& object, const std::string& xml,
                                    const std::vector<TextLimit>& limits);

// Renders engine DATA (SAP asXML) as an abapGit file of `serializer`.
Result<std::string, Error> RenderFromEngine(const std::string& asxml,
                                            const std::string& serializer);

}  // namespace erpl_adt
