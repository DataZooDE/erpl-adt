// FUGR — function groups with function modules (abapGit serializer
// LCL_OBJECT_FUGR).
//
// Read (state / export): the engine mirrors abapGit's serializer
// (RS_FUNCTION_POOL_CONTENTS, RPY_FUNCTIONMODULE_READ_NEW, RS_GET_ALL_INCLUDES,
// READ_PROGDIR, READ REPORT), see src/abap/engine_fugr.abap.
//
// Write: through ADT, the way Eclipse creates and edits function groups.
// The classic route (RS_FUNCTIONMODULE_INSERT + INSERT REPORT +
// RS_WORKING_OBJECTS_ACTIVATE inside one helper run) was measured on the A4H
// trial and fails activation with "Function ... not found in Function
// Library". ADT instead takes the function module source in signature form
// and derives the interface (FUPARAREF, the `*"` comment block) from it:
//   group missing        -> POST /functions/groups            (CreateObject FUGR/F)
//   include missing      -> POST /functions/groups/{fg}/includes
//   module missing       -> POST /functions/groups/{fg}/fmodules
//   source differs       -> lock + PUT .../source/main + unlock
//   module not in files  -> lock + DELETE
//   then one activation request for everything written.
// Locks, transport recording (corrNr) and activation are SAP's own.

#include "abapgit_types.hpp"

#include <erpl_adt/adt/activation.hpp>
#include <erpl_adt/adt/function_group.hpp>
#include <erpl_adt/adt/locking.hpp>
#include <erpl_adt/adt/object.hpp>
#include <erpl_adt/adt/source.hpp>
#include <erpl_adt/workflow/abapgit_fugr.hpp>
#include <erpl_adt/workflow/lock_workflow.hpp>

#include <algorithm>
#include <map>
#include <set>

namespace erpl_adt {

namespace {

EngineOp FugrGetOp(const std::string& name, const std::string& language) {
    return {"fugr_get( name = " + AbapQuote(name) + " language = " + AbapQuote(language) + " ).",
            ""};
}

Error FugrError(const std::string& message, ErrorCategory category) {
    Error err;
    err.operation = "abapGit";
    err.message = message;
    err.category = category;
    return err;
}

std::string Upper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}

std::string PartFile(const AbapGitObjectKey& key, const std::string& sub, const char* ext) {
    return FileName(key, FugrPartName(sub) + ext);
}

std::string Find(const ObjectFileSet& files, const std::string& name) {
    auto it = files.find(name);
    return it == files.end() ? std::string() : it->second;
}

std::optional<std::string> Transport(const TypeContext& ctx) {
    if (ctx.transport.empty()) {
        return std::nullopt;
    }
    return ctx.transport;
}

Result<ObjectUri, Error> MakeUri(const std::string& uri) {
    auto created = ObjectUri::Create(uri);
    if (created.IsErr()) {
        return Result<ObjectUri, Error>::Err(FugrError(created.Error(), ErrorCategory::Internal));
    }
    return Result<ObjectUri, Error>::Ok(std::move(created).Value());
}

// Lock, write source, unlock (LockGuard).
Result<void, Error> WriteObjectSource(TypeContext& ctx, const std::string& object_uri,
                                      const std::string& source) {
    auto uri = MakeUri(object_uri);
    if (uri.IsErr()) {
        return Result<void, Error>::Err(uri.Error());
    }
    auto guard = LockGuard::Acquire(ctx.session, uri.Value());
    if (guard.IsErr()) {
        return Result<void, Error>::Err(guard.Error());
    }
    // ADT expects CRLF-free text; SAP stores lines, so LF is fine.
    return WriteSource(ctx.session, object_uri + "/source/main", source,
                       guard.Value().Handle(), Transport(ctx));
}

Result<FugrDefinition, Error> ParseMain(const ObjectFileSet& files, const std::string& name) {
    auto it = files.find(name);
    if (it == files.end()) {
        return Result<FugrDefinition, Error>::Err(
            FugrError("Missing file " + name, ErrorCategory::Internal));
    }
    auto parsed = ParseAbapGitXml(it->second);
    if (parsed.IsErr()) {
        return Result<FugrDefinition, Error>::Err(parsed.Error());
    }
    return ParseFugrValues(parsed.Value().values_xml);
}

std::string ShortText(const FugrDefinition& def, const std::string& module) {
    for (const auto& fm : def.functions) {
        if (fm.name == module) {
            return fm.short_text;
        }
    }
    return "";
}

class FugrHandler final : public IClassicTypeHandler {
public:
    std::string Type() const override { return "FUGR"; }

    std::vector<EngineOp> ReadOps(const AbapGitObjectKey& key,
                                  const std::string& language) const override {
        return {FugrGetOp(key.name, language)};
    }

    Result<ObjectState, Error> BuildState(const AbapGitObjectKey& key,
                                          const std::vector<EngineOpResult>& results,
                                          TypeContext& /*ctx*/) const override {
        using R = Result<ObjectState, Error>;
        const auto& r = results.at(0);
        if (r.rc != 0) {
            return R::Err(EngineFailure("Reading function group " + key.name, r));
        }
        const auto exists = ReadExists("Reading function group " + key.name, r);
        if (exists.IsErr()) {
            return R::Err(exists.Error());
        }
        ObjectState state;
        state.exists = exists.Value();
        if (!state.exists) {
            return R::Ok(state);
        }
        state.changed_by = r.changed_by;
        state.changed_on = r.changed_on;
        for (const auto& [tag, bytes] : r.data) {
            if (tag == "XML") {
                auto rendered = RenderFromEngine(bytes, "LCL_OBJECT_FUGR");
                if (rendered.IsErr()) {
                    return R::Err(rendered.Error());
                }
                state.files[FileName(key, "xml")] = rendered.Value();
            } else if (tag.rfind("FM:", 0) == 0) {
                state.files[PartFile(key, tag.substr(3), ".abap")] = bytes;
            } else if (tag.rfind("SRC:", 0) == 0) {
                state.files[PartFile(key, tag.substr(4), ".abap")] = bytes;
            } else if (tag.rfind("DIR:", 0) == 0) {
                auto values = ExtractAsxValues(bytes);
                if (values.IsErr()) {
                    return R::Err(values.Error());
                }
                AbapGitXml xml;  // include files carry no serializer attributes
                xml.values_xml = values.Value();
                state.files[PartFile(key, tag.substr(4), ".xml")] = RenderAbapGitXml(xml);
            }
        }
        // Last changers per include (REPOSRC-UNAM): an SE37 edit changes the
        // function module's include L<fg>U<nn>, not SAPL<fg>.
        const auto changed = ChangedParts(r);
        std::vector<std::string> fm_changers;
        for (const auto& [part, user] : changed) {
            if (part.rfind("FM:", 0) == 0) {
                state.part_changed_by[PartFile(key, part.substr(3), ".abap")] = user;
                fm_changers.push_back(user);
            } else if (part.rfind("SRC:", 0) == 0) {
                state.part_changed_by[PartFile(key, part.substr(4), ".abap")] = user;
                state.part_changed_by[PartFile(key, part.substr(4), ".xml")] = user;
            }
        }
        const std::string main_file = FileName(key, "xml");
        auto main = changed.find("MAIN");
        state.part_changed_by[main_file] = "";  // AREAT (TLIBT) has no changer
        state.part_changed_by[main_file + "#FUNCTIONS"] = CommonChanger(fm_changers);
        state.part_changed_by[main_file + "#INCLUDES"] =
            main == changed.end() ? std::string() : main->second;
        return R::Ok(state);
    }

    Result<void, Error> Validate(const AbapGitObjectKey& key, const ObjectFileSet& desired,
                                 const ObjectState& current,
                                 const std::string& /*language*/) const override {
        using R = Result<void, Error>;
        const std::string main_file = FileName(key, "xml");
        auto want = ParseMain(desired, main_file);
        if (want.IsErr()) {
            return R::Err(want.Error());
        }
        const auto& def = want.Value();
        // Field lengths measured on A4H (DD03L): TLIBT-AREAT, TFTIT-STEXT.
        auto texts = CheckTextLimits("Function group " + key.name, desired.at(main_file),
                                     {{"values", "AREAT", 40}, {"FUNCTIONS", "SHORT_TEXT", 74}});
        if (texts.IsErr()) {
            return texts;
        }
        for (const auto& fm : def.functions) {
            if (!fm.update_task.empty() && UpdateTaskKind(fm.update_task).empty()) {
                return R::Err(FugrError(
                    "Function module " + fm.name + ": UPDATE_TASK '" + fm.update_task +
                        "' is not supported by the deploy (only 1, update module with immediate "
                        "start). Nothing was changed.",
                    ErrorCategory::CheckError));
            }
            if (!fm.update_task.empty() && !fm.remote_call.empty()) {
                return R::Err(FugrError("Function module " + fm.name +
                                            ": REMOTE_CALL and UPDATE_TASK exclude each other. "
                                            "Nothing was changed.",
                                        ErrorCategory::CheckError));
            }
            if (!fm.remote_call.empty() && fm.remote_call != "R") {
                return R::Err(FugrError(
                    "Function module " + fm.name + ": REMOTE_CALL '" + fm.remote_call +
                        "' is not supported by the deploy (only R, remote-enabled). Nothing was "
                        "changed.",
                    ErrorCategory::CheckError));
            }
            if (desired.count(PartFile(key, fm.name, ".abap")) == 0) {
                return R::Err(FugrError("Missing file " + PartFile(key, fm.name, ".abap"),
                                        ErrorCategory::Internal));
            }
        }
        if (current.exists) {
            auto have = ParseMain(current.files, main_file);
            if (have.IsOk() && have.Value().areat != def.areat) {
                return R::Err(FugrError(
                    "Function group " + key.name + ": changing the short text ('" +
                        have.Value().areat + "' -> '" + def.areat +
                        "') is not supported by the deploy yet. Nothing was changed.",
                    ErrorCategory::CheckError));
            }
            // ADT refuses an empty description (HTTP 400, measured on A4H).
            for (const auto& fm : def.functions) {
                if (fm.short_text.empty() && have.IsOk() &&
                    !ShortText(have.Value(), fm.name).empty()) {
                    return R::Err(FugrError("Function module " + fm.name +
                                                ": removing the short text ('" +
                                                ShortText(have.Value(), fm.name) +
                                                "') is not supported by ADT. Nothing was changed.",
                                            ErrorCategory::CheckError));
                }
            }
        }
        return R::Ok();
    }

    // Everything goes over ADT (create, write, delete, activate), in the ADT
    // phase - after the DDIC run, so the data elements its signatures use
    // are active.
    Result<DeployPlan, Error> Plan(const AbapGitObjectKey& key, const ObjectFileSet& desired,
                                   const ObjectState& current,
                                   const TypeContext& ctx) const override {
        auto valid = Validate(key, desired, current, ctx.language);
        if (valid.IsErr()) {
            return Result<DeployPlan, Error>::Err(valid.Error());
        }
        // What differs is decided here, so status reports the same parts a
        // deploy writes; the ADT phase only executes the selection.
        auto selected = Select(key, desired, current);
        if (selected.IsErr()) {
            return Result<DeployPlan, Error>::Err(selected.Error());
        }
        DeployPlan plan;
        plan.parts = selected.Value().parts;
        plan.adt = [this, key, desired, current,
                    changes = selected.Value()](TypeContext& adt_ctx)
            -> Result<std::vector<std::string>, Error> {
            auto written = Write(key, desired, current, changes, adt_ctx);
            if (written.IsErr()) {
                return Result<std::vector<std::string>, Error>::Err(written.Error());
            }
            return Result<std::vector<std::string>, Error>::Ok({});  // parts: in the plan
        };
        return Result<DeployPlan, Error>::Ok(std::move(plan));
    }

    Result<void, Error> Delete(const AbapGitObjectKey& key, TypeContext& ctx) const override {
        auto uri = MakeUri(FunctionGroupUri(key.name));
        if (uri.IsErr()) {
            return Result<void, Error>::Err(uri.Error());
        }
        return DeleteObjectWithAutoLock(ctx.session, uri.Value(), Transport(ctx));
    }

private:
    // What a deploy writes: the includes and function modules that differ,
    // and the function modules no longer in the files.
    struct Changes {
        std::set<std::string> includes;
        std::set<std::string> functions;
        std::vector<std::string> parts;  // for the report, in write order
    };

    Result<Changes, Error> Select(const AbapGitObjectKey& key, const ObjectFileSet& desired,
                                  const ObjectState& current) const {
        using R = Result<Changes, Error>;
        const std::string main_file = FileName(key, "xml");
        auto want = ParseMain(desired, main_file);
        if (want.IsErr()) {
            return R::Err(want.Error());
        }
        const auto& def = want.Value();
        FugrDefinition have;
        if (current.exists) {
            auto parsed = ParseMain(current.files, main_file);
            if (parsed.IsErr()) {
                return R::Err(parsed.Error());
            }
            have = parsed.Value();
        }
        Changes c;
        if (!current.exists) {
            c.parts.push_back("function group");
        }
        for (const auto& include : def.includes) {
            const auto file = PartFile(key, include, ".abap");
            if (desired.count(file) == 0) {
                continue;
            }
            if (current.exists && current.files.count(file) != 0 &&
                Find(current.files, file) == Find(desired, file)) {
                continue;
            }
            c.includes.insert(include);
            c.parts.push_back("include " + include);
        }
        std::map<std::string, const FmInterface*> have_fms;
        for (const auto& fm : have.functions) {
            have_fms[fm.name] = &fm;
        }
        for (const auto& fm : def.functions) {
            const auto file = PartFile(key, fm.name, ".abap");
            auto it = have_fms.find(fm.name);
            if (it != have_fms.end() && it->second->item_xml == fm.item_xml &&
                Find(current.files, file) == Find(desired, file)) {
                continue;
            }
            c.functions.insert(fm.name);
            c.parts.push_back("function module " + fm.name);
        }
        for (const auto& fm : have.functions) {
            const bool wanted =
                std::any_of(def.functions.begin(), def.functions.end(),
                            [&fm](const FmInterface& d) { return d.name == fm.name; });
            if (!wanted) {
                c.parts.push_back("deleted function module " + fm.name);
            }
        }
        // Include attributes (PROGDIR, text pool) are created by SAP; report
        // differences instead of silently claiming them deployed.
        for (const auto& [name, bytes] : desired) {
            const bool include_xml = name != main_file && name.size() > 4 &&
                                     name.compare(name.size() - 4, 4, ".xml") == 0;
            if (include_xml && current.exists && current.files.count(name) != 0 &&
                current.files.at(name) != bytes) {
                c.parts.push_back(name + " (include attributes differ; not deployable, unchanged)");
            }
        }
        return R::Ok(std::move(c));
    }

    // The ADT requests for the selected changes.
    Result<void, Error> Write(const AbapGitObjectKey& key, const ObjectFileSet& desired,
                              const ObjectState& current, const Changes& changes,
                              TypeContext& ctx) const {
        using R = Result<void, Error>;
        const std::string main_file = FileName(key, "xml");
        auto want = ParseMain(desired, main_file);
        if (want.IsErr()) {
            return R::Err(want.Error());
        }
        const auto& def = want.Value();

        FugrDefinition have;
        if (current.exists) {
            auto parsed = ParseMain(current.files, main_file);
            if (parsed.IsErr()) {
                return R::Err(parsed.Error());
            }
            have = parsed.Value();
        }

        // Refuse what this handler cannot write before touching anything.
        auto valid = Validate(key, desired, current, ctx.language);
        if (valid.IsErr()) {
            return R::Err(valid.Error());
        }

        std::vector<ActivateObjectParams> activate;

        if (!current.exists) {
            CreateObjectParams params;
            params.object_type = "FUGR/F";
            params.name = key.name;
            params.package_name = ctx.package;
            params.description = def.areat;
            params.transport_number = Transport(ctx);
            auto created = CreateObject(ctx.session, params);
            if (created.IsErr()) {
                return R::Err(created.Error());
            }
        }

        // Includes (TOP, user includes). The main program SAPL<fg> is generated
        // by SAP and only written when it differs.
        const std::string main_program = def.includes.empty() ? "" : MainProgram(def, key.name);
        bool main_program_written = false;
        std::set<std::string> existing_includes(have.includes.begin(), have.includes.end());
        for (const auto& include : def.includes) {
            const auto file = PartFile(key, include, ".abap");
            const auto source = Find(desired, file);
            if (changes.includes.count(include) == 0) {
                continue;
            }
            std::string uri;
            if (include == main_program) {
                uri = FunctionGroupUri(key.name);
            } else {
                uri = FunctionGroupIncludeUri(key.name, include);
                const bool is_top = include.size() > 3 &&
                                    include.compare(include.size() - 3, 3, "TOP") == 0;
                if (existing_includes.count(include) == 0 && !is_top) {
                    auto created = CreateFunctionGroupInclude(ctx.session, key.name, include,
                                                              include, Transport(ctx));
                    if (created.IsErr()) {
                        return R::Err(created.Error());
                    }
                }
            }
            auto written = WriteObjectSource(ctx, uri, source);
            if (written.IsErr()) {
                return R::Err(written.Error());
            }
            if (include == main_program) {
                main_program_written = true;
            } else {
                activate.push_back(ActivationRef(uri, "FUGR/I", include,
                                                 FunctionGroupUri(key.name)));
            }
        }
        // The main program is its own activation object (FUGR/I SAPL<fg>,
        // with the group): the group reference alone leaves it inactive, and
        // the inactive part then blocks the release of the request (#72). A
        // new group's main program is generated by SAP, inactive as well.
        if (!main_program.empty() && (main_program_written || !current.exists)) {
            for (auto& ref : FunctionGroupMainProgramActivation(Upper(key.name),
                                                                Upper(main_program))) {
                activate.push_back(std::move(ref));
            }
        }

        // Function modules.
        std::map<std::string, const FmInterface*> have_fms;
        for (const auto& fm : have.functions) {
            have_fms[fm.name] = &fm;
        }
        for (const auto& fm : def.functions) {
            const auto file = PartFile(key, fm.name, ".abap");
            const auto source = Find(desired, file);
            if (changes.functions.count(fm.name) == 0) {
                continue;
            }
            auto it = have_fms.find(fm.name);
            if (it == have_fms.end()) {
                auto created = CreateFunctionModule(ctx.session, key.name, fm.name, fm.short_text,
                                                    Transport(ctx));
                if (created.IsErr()) {
                    return R::Err(created.Error());
                }
            } else if (it->second->short_text != fm.short_text) {
                auto set = SetShortText(ctx, key.name, fm.name, fm.short_text);
                if (set.IsErr()) {
                    return R::Err(set.Error());
                }
            }
            // The RFC and update flags are metadata (ADT ignores them on create): set
            // them before the source, whose pass-by-value parameters such a module needs.
            const std::string have_remote = it == have_fms.end() ? "" : it->second->remote_call;
            const std::string have_update = it == have_fms.end() ? "" : it->second->update_task;
            if (fm.remote_call != have_remote || fm.update_task != have_update) {
                const std::string type = !fm.update_task.empty() ? "update"
                                         : fm.remote_call == "R" ? "rfc"
                                                                 : "normal";
                auto set = SetProcessingType(ctx, key.name, fm.name, type,
                                             UpdateTaskKind(fm.update_task));
                if (set.IsErr()) {
                    return R::Err(set.Error());
                }
            }
            auto signature = BuildFmSignatureSource(fm, source);
            if (signature.IsErr()) {
                return R::Err(signature.Error());
            }
            const auto uri = FunctionModuleUri(key.name, fm.name);
            auto written = WriteObjectSource(ctx, uri, signature.Value());
            if (written.IsErr()) {
                return R::Err(written.Error());
            }
            activate.push_back(ActivationRef(uri, "FUGR/FF", fm.name, FunctionGroupUri(key.name)));
        }

        // Function modules that are no longer in the files.
        for (const auto& fm : have.functions) {
            const bool wanted =
                std::any_of(def.functions.begin(), def.functions.end(),
                            [&fm](const FmInterface& d) { return d.name == fm.name; });
            if (wanted) {
                continue;
            }
            auto uri = MakeUri(FunctionModuleUri(key.name, fm.name));
            if (uri.IsErr()) {
                return R::Err(uri.Error());
            }
            auto deleted = DeleteObjectWithAutoLock(ctx.session, uri.Value(), Transport(ctx));
            if (deleted.IsErr()) {
                return R::Err(deleted.Error());
            }
        }

        if (!activate.empty()) {
            auto activated = ActivateObjects(ctx.session, activate);
            if (activated.IsErr()) {
                return R::Err(activated.Error());
            }
            const auto& result = activated.Value();
            if (result.failed > 0) {
                std::string text;
                for (const auto& m : result.error_messages) {
                    text += (text.empty() ? "" : "; ") + m;
                }
                return R::Err(FugrError("Activation of function group " + key.name +
                                            " failed: " + text,
                                        ErrorCategory::ActivationError));
            }
        }

        return R::Ok();
    }

    // abapGit's UPDATE_TASK (RS38L-UTASK) as ADT's fmodule:updateTaskKind; empty for
    // a kind the deploy does not support (only 1, start immediately, is measured)
    static std::string UpdateTaskKind(const std::string& update_task) {
        return update_task == "1" ? "startImmediate" : "";
    }

    static Result<void, Error> SetProcessingType(TypeContext& ctx, const std::string& group,
                                                 const std::string& fm,
                                                 const std::string& processing_type,
                                                 const std::string& update_task_kind) {
        auto uri = MakeUri(FunctionModuleUri(group, fm));
        if (uri.IsErr()) {
            return Result<void, Error>::Err(uri.Error());
        }
        auto guard = LockGuard::Acquire(ctx.session, uri.Value());
        if (guard.IsErr()) {
            return Result<void, Error>::Err(guard.Error());
        }
        return SetFunctionModuleProcessingType(ctx.session, group, fm, processing_type,
                                               guard.Value().Handle(), Transport(ctx),
                                               update_task_kind);
    }

    static Result<void, Error> SetShortText(TypeContext& ctx, const std::string& group,
                                            const std::string& fm, const std::string& short_text) {
        auto uri = MakeUri(FunctionModuleUri(group, fm));
        if (uri.IsErr()) {
            return Result<void, Error>::Err(uri.Error());
        }
        auto guard = LockGuard::Acquire(ctx.session, uri.Value());
        if (guard.IsErr()) {
            return Result<void, Error>::Err(guard.Error());
        }
        return SetFunctionModuleShortText(ctx.session, group, fm, short_text,
                                          guard.Value().Handle(), Transport(ctx));
    }

    static std::string MainProgram(const FugrDefinition& def, const std::string& group) {
        const auto expected = FunctionGroupMainProgramName(group);
        for (const auto& include : def.includes) {
            if (include == expected) {
                return include;
            }
        }
        return expected;
    }

    static ActivateObjectParams ActivationRef(const std::string& uri, const std::string& type,
                                              const std::string& name,
                                              const std::string& parent_uri) {
        ActivateObjectParams p;
        p.parent_uri = parent_uri;
        p.uri = uri;
        p.type = type;
        p.name = Upper(name);
        return p;
    }
};

}  // namespace

std::shared_ptr<const IClassicTypeHandler> MakeFugrHandler() {
    return std::make_shared<FugrHandler>();
}

}  // namespace erpl_adt
