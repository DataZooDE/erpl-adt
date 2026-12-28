#include <erpl_adt/adt/catalog_sync.hpp>

#include <erpl_adt/adt/bw_query.hpp>
#include <erpl_adt/adt/catalog_hash.hpp>
#include <erpl_adt/adt/catalog_lineage.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <ctime>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace erpl_adt {

namespace {

std::string UtcTimestampNow() {
    std::time_t now = std::time(nullptr);
    struct tm utc {};
#if defined(_WIN32)
    gmtime_s(&utc, &now);
#else
    gmtime_r(&now, &utc);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &utc);
    return buf;
}

// sync_runs.id, a primary key. Unique across processes (two short syncs of one
// script can start in the same second) and, with started_at, in order.
std::string NewRunId() {
    static std::atomic<int> counter{0};
    const auto micros = std::chrono::duration_cast<std::chrono::microseconds>(
                            std::chrono::system_clock::now().time_since_epoch()).count() % 1000000;
    auto fraction = std::to_string(micros);
    fraction.insert(0, 6 - fraction.size(), '0');
    return "sync-" + UtcTimestampNow() + "-" + fraction + "-" + std::to_string(counter.fetch_add(1));
}

// What `now` takes from its InfoObject, which was not read, stays as stored in
// `old`, as long as it is still the same InfoObject.
void KeepInherited(CatalogField& now, const CatalogField& old) {
    const auto notes = [](const CatalogField& field) {
        auto parsed = nlohmann::json::parse(field.annotations_json.value_or("{}"), nullptr, false);
        return parsed.is_object() ? parsed : nlohmann::json::object();
    };
    const auto before = notes(old);
    auto after = notes(now);
    if (before.value("info_object", std::string()) != after.value("info_object", std::string())) {
        return;
    }
    if (now.role_guessed && old.role.has_value()) now.role = old.role;
    // Only what the mapper takes from the InfoObject for this kind of field:
    // everything else was just read, and missing means it is gone.
    if (after.contains("attribute_type")) {  // an attribute of an InfoObject
        if (!now.data_type.has_value()) now.data_type = old.data_type;
        if (!now.length.has_value()) now.length = old.length;
        if (!now.description.has_value()) now.description = old.description;
    } else {  // a field of a provider
        if (now.role == "key_figure") {
            if (!now.aggregation.has_value()) now.aggregation = old.aggregation;
            if (!now.unit.has_value()) now.unit = old.unit;
        }
        for (const char* key : {"exception_aggregation", "non_cumulative", "compounded_with",
                                "conversion_routine"}) {
            if (!after.contains(key) && before.contains(key)) after[key] = before.at(key);
        }
    }
    if (!after.empty()) now.annotations_json = after.dump();
}

// Puts stored details that were not read into `feed`, so that writing it does not
// erase them. One rule for a lookup that failed, that the release does not serve
// and that was not asked for: no answer is no news.
Result<void, Error> KeepStoredDetails(ICatalogStore& store, const std::set<std::string>& stored_ids,
                                      CatalogFeed& feed) {
    using R = Result<void, Error>;
    std::map<std::string, std::size_t> read;  // field id -> index
    std::set<std::string> with_unknown_attributes;
    for (std::size_t i = 0; i < feed.fields.size(); ++i) {
        const auto& field = feed.fields[i];
        read.emplace(field.id, i);
        if (field.type_details_unknown || field.fixed_values_unknown || field.inherited_unknown) {
            with_unknown_attributes.insert(field.entity_id.Value());
        }
    }
    // BW objects whose definition could not be read: nothing of the attempt counts.
    std::set<std::string> unread;
    std::set<std::string> unread_owners;
    const auto read_count = feed.fields.size();
    for (auto& entity : feed.entities) {
        if (stored_ids.count(entity.id.Value()) == 0) continue;
        // An InfoObject read because another object refers to it was listed by
        // no scope: the one that listed it before stays.
        // So does the first infoarea of a process chain that loads several.
        if (entity.domain == CatalogDomain::Bw &&
            (!entity.package_or_infoarea || entity.object_type == "RSPC") &&
            entity.detail != CatalogDetail::Reference) {
            auto listed = store.GetEntity(entity.id);
            if (listed.IsErr()) return R::Err(std::move(listed).Error());
            if (listed.Value().has_value() && listed.Value()->package_or_infoarea) {
                entity.package_or_infoarea = listed.Value()->package_or_infoarea;
            }
        }
        const bool complete = entity.detail == CatalogDetail::Full &&
                              with_unknown_attributes.count(entity.id.Value()) == 0;
        if (complete && !entity.raw_json.empty()) continue;
        auto stored = store.GetEntity(entity.id);
        if (stored.IsErr()) return R::Err(std::move(stored).Error());
        if (!stored.Value().has_value()) continue;
        const auto& old = *stored.Value();
        if (entity.raw_json.empty()) entity.raw_json = old.raw_json;
        if (complete) continue;
        const bool bw = entity.domain == CatalogDomain::Bw;
        if (bw) {
            // Named only by its technical name: the description was not read.
            if (entity.display_name == entity.technical_name) {
                entity.display_name = old.display_name;
            }
            if (!entity.object_subtype) entity.object_subtype = old.object_subtype;
            if (!entity.created_by) entity.created_by = old.created_by;
            if (!entity.changed_by) entity.changed_by = old.changed_by;
            if (!entity.changed_at) entity.changed_at = old.changed_at;
        }
        if (entity.detail == CatalogDetail::None) {
            entity.source_table = old.source_table;
            entity.abap_package = old.abap_package;
            if (entity.domain == CatalogDomain::Bw && old.package_or_infoarea.has_value()) {
                entity.package_or_infoarea = old.package_or_infoarea;
            }
        }
        if (bw && entity.detail == CatalogDetail::None) {
            entity.bw.reset();
            unread.insert(entity.id.Value());
            unread_owners.insert(DefinitionOwnerId(entity.id));
        }
        auto fields = store.GetFields(entity.id);
        if (fields.IsErr()) return R::Err(std::move(fields).Error());
        // Fields of includes and appends come only with their details. Without any
        // in the store, a field that is not read now is one the table lost.
        const bool looked_up_before = std::any_of(
            fields.Value().begin(), fields.Value().end(), [](const CatalogField& field) {
                return field.length.has_value() || field.description.has_value() ||
                       field.fixed_values_json.has_value();
            });
        for (auto& field : std::move(fields).Value()) {
            const auto known = read.find(field.id);
            if (known == read.end() || unread.count(field.entity_id.Value()) != 0) {
                if (entity.detail == CatalogDetail::None ||
                    (entity.detail == CatalogDetail::FieldsMissing && (bw || looked_up_before))) {
                    feed.fields.push_back(std::move(field));
                }
                continue;
            }
            auto& now = feed.fields[known->second];
            if (now.inherited_unknown) KeepInherited(now, field);
            if (now.data_type != field.data_type) continue;
            if (now.type_details_unknown) {
                if (!now.length.has_value()) now.length = field.length;
                if (!now.decimals.has_value()) now.decimals = field.decimals;
                if (!now.description.has_value()) now.description = field.description;
            }
            if (now.fixed_values_unknown && !now.fixed_values_json.has_value()) {
                now.fixed_values_json = field.fixed_values_json;
            }
        }
    }
    if (!unread.empty()) {
        std::vector<CatalogField> fields;
        for (std::size_t i = 0; i < feed.fields.size(); ++i) {
            if (i < read_count && unread.count(feed.fields[i].entity_id.Value()) != 0) continue;
            fields.push_back(std::move(feed.fields[i]));
        }
        feed.fields = std::move(fields);
        feed.edges.erase(std::remove_if(feed.edges.begin(), feed.edges.end(),
                                        [&](const CatalogEdge& edge) {
                                            return unread_owners.count(edge.owner_id) != 0;
                                        }),
                         feed.edges.end());
    }
    return R::Ok();
}

// The options that decide what a scope contains, by the name of their flag.
std::string ReadOptions(const CatalogBuildOptions& options) {
    return nlohmann::json{
        {"--max-depth", std::to_string(options.max_depth)},
        {"--type", options.type_filter.value_or("")},
        {"--resolve-ddic-types", options.resolve_ddic_types ? "yes" : "no"},
        {"--include-raw-source", options.include_raw_source ? "yes" : "no"},
        {"--no-iobj-details", options.iobj_details ? "no" : "yes"},
        {"--with-routine-source", options.with_routine_source ? "yes" : "no"},
    }.dump();
}

// "--max-depth (was 50, is 1)" for each option that differs.
std::string DescribeDifferences(const std::string& before, const std::string& now) {
    const auto old_options = nlohmann::json::parse(before, nullptr, false);
    std::string text;
    if (!old_options.is_object()) return text;  // a checkpoint without stored options
    const auto new_options =
        nlohmann::json::parse(now).get<std::map<std::string, std::string>>();
    for (const auto& [flag, value] : new_options) {
        if (!old_options.contains(flag)) continue;  // an option that did not exist yet
        const auto old_value = old_options.value(flag, std::string());
        if (old_value == value) continue;
        text += (text.empty() ? "" : ", ") + flag + " (was " + old_value + ", is " + value + ")";
    }
    return text;
}

// ---------------------------------------------------------------------------
// What a run changes. An object or edge that is stored as it was read is not
// written again. A run can meet an object twice (two scopes), so whether it
// changed is decided between its state before the run and after it.
// ---------------------------------------------------------------------------
class SyncDelta {
public:
    SyncDelta(ICatalogStore& store, std::set<std::string> stored_ids)
        : store_(store) {
        state_.stored_ids = std::move(stored_ids);
    }

    struct State {
        std::set<std::string> stored_ids;
        std::set<std::string> added;
        std::set<std::string> read;
        std::set<std::string> edges_changed;
        std::map<std::string, std::string> before;  // hash before the run
        std::map<std::string, std::string> after;
    };
    // What was counted so far, to go back to when a scope is not written.
    [[nodiscard]] State Snapshot() const { return state_; }
    void Restore(State state) { state_ = std::move(state); }

    [[nodiscard]] const std::set<std::string>& StoredIds() const { return state_.stored_ids; }

    // The run met this object, whether or not it had anything to write for it.
    void Met(const EntityId& id) { state_.read.insert(id.Value()); }

    // Writes the entities of one scope that differ from the stored ones, with
    // their fields, and says of the others that they were read.
    Result<void, Error> WriteEntities(const std::vector<CatalogEntity>& entities,
                                      const std::vector<CatalogField>& fields) {
        using R = Result<void, Error>;
        std::vector<EntityId> ids;
        for (const auto& entity : entities) ids.push_back(entity.id);
        auto hashes = store_.GetContentHashes(ids);
        if (hashes.IsErr()) return R::Err(std::move(hashes).Error());
        std::map<std::string, std::vector<CatalogField>> fields_of;
        for (const auto& field : fields) fields_of[field.entity_id.Value()].push_back(field);

        std::vector<CatalogEntity> to_write;
        std::map<std::string, std::vector<EntityId>> read_again;  // by extracted_at
        std::set<std::string> unwritten;
        for (const auto& entity : entities) {
            const auto id = entity.id.Value();
            if (state_.stored_ids.count(id) == 0) {
                state_.added.insert(id);
                to_write.push_back(entity);
                continue;
            }
            const auto found = hashes.Value().find(id);
            const auto stored =
                found == hashes.Value().end() ? std::string() : found->second;
            auto as_stored = entity;
            if (as_stored.bw.has_value() && LacksRoutineSource(*as_stored.bw)) {
                auto rows = store_.GetBwRows(entity.id);
                if (rows.IsErr()) return R::Err(std::move(rows).Error());
                KeepStoredRoutineSource(*as_stored.bw, rows.Value());
            }
            const auto now = CatalogContentHash(as_stored, fields_of[id], stored);
            state_.before.emplace(id, stored);
            state_.after[id] = now;
            const bool read = entity.detail != CatalogDetail::None;
            if (read) state_.read.insert(id);
            if (now != stored) {
                to_write.push_back(entity);
                continue;
            }
            unwritten.insert(id);
            if (read) read_again[entity.extracted_at].push_back(entity.id);
        }

        if (!to_write.empty()) {
            std::vector<CatalogField> their_fields;
            for (const auto& field : fields) {
                if (unwritten.count(field.entity_id.Value()) == 0) their_fields.push_back(field);
            }
            auto written = store_.UpsertEntitiesAndFields(to_write, their_fields);
            if (written.IsErr()) return written;
            for (const auto& entity : to_write) state_.stored_ids.insert(entity.id.Value());
        }
        for (const auto& [extracted_at, unchanged] : read_again) {
            auto refreshed = store_.RefreshExtractedAt(unchanged, extracted_at);
            if (refreshed.IsErr()) return refreshed;
        }
        return R::Ok();
    }

    // Writes the edges of one scope, owner by owner: the edges of an owner that
    // are all stored as they are stay as they are. `complete` names the owners
    // of which `all_edges` holds every edge.
    Result<void, Error> WriteEdges(const std::vector<CatalogEdge>& all_edges,
                                   const std::set<std::string>& complete) {
        using R = Result<void, Error>;
        const auto owner_of = [](const CatalogEdge& edge) {
            return edge.owner_id.empty() ? edge.from_id.Value() : edge.owner_id;
        };
        const auto content = [](const CatalogEdge& edge) {
            return nlohmann::json{edge.from_id.Value(),     edge.to_id.Value(), edge.kind,
                                  edge.field_mapping_json, edge.resolution,
                                  edge.detail_json.value_or("")}
                .dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
        };
        const auto edges = UniqueEdges(all_edges);
        std::set<std::string> owners = complete;
        std::vector<std::string> ids;
        for (const auto& edge : edges) {
            ids.push_back(edge.id);
            owners.insert(owner_of(edge));
        }
        auto loaded = store_.GetStoredEdges(ids, {complete.begin(), complete.end()});
        if (loaded.IsErr()) return R::Err(std::move(loaded).Error());
        std::map<std::string, const CatalogEdge*> stored;
        for (const auto& edge : loaded.Value()) stored.emplace(edge.id, &edge);

        std::set<std::string> to_write;  // owners
        for (const auto& edge : edges) {
            const auto found = stored.find(edge.id);
            const bool same = found != stored.end() && content(*found->second) == content(edge);
            if (!same) ChangedEdgeOf(owner_of(edge));
            if (!same || found->second->owner_id != owner_of(edge)) {
                to_write.insert(owner_of(edge));
            }
        }
        const std::set<std::string> read(ids.begin(), ids.end());
        for (const auto& [id, edge] : stored) {
            // An edge of version 1 has no owner: it is that of its start.
            const auto owner = owner_of(*edge);
            if (complete.count(owner) == 0 || read.count(id) != 0) continue;
            ChangedEdgeOf(owner);
            to_write.insert(owner);
        }
        if (to_write.empty()) return R::Ok();

        std::vector<CatalogEdge> written;
        for (const auto& edge : edges) {
            if (to_write.count(owner_of(edge)) != 0) written.push_back(edge);
        }
        std::vector<std::string> replaced;
        for (const auto& owner : complete) {
            if (to_write.count(owner) != 0) replaced.push_back(owner);
        }
        return store_.UpsertEdges(written, replaced);
    }

    [[nodiscard]] int Added() const { return static_cast<int>(state_.added.size()); }

    [[nodiscard]] int Changed() const { return static_cast<int>(ChangedIds().size()); }

    // Met again, and neither new nor changed: what was read, and what is only
    // referred to. What could not be read is not counted.
    [[nodiscard]] int Unchanged() const {
        const auto changed = ChangedIds();
        return static_cast<int>(std::count_if(state_.read.begin(), state_.read.end(), [&](const auto& id) {
            return state_.added.count(id) == 0 && changed.count(id) == 0;
        }));
    }

private:
    // Stored before the run, and different now.
    [[nodiscard]] std::set<std::string> ChangedIds() const {
        auto changed = state_.edges_changed;
        for (const auto& [id, hash] : state_.after) {
            if (state_.before.at(id) != hash) changed.insert(id);
        }
        for (const auto& id : state_.added) changed.erase(id);
        return changed;
    }

    void ChangedEdgeOf(const std::string& owner) {
        const auto id = owner.substr(0, owner.find('#'));
        if (state_.stored_ids.count(id) != 0) state_.edges_changed.insert(id);
    }

    ICatalogStore& store_;
    State state_;
};

// The names of the stored process chains of an infoarea.
Result<std::set<std::string>, Error> StoredChains(ICatalogStore& store,
                                                  const std::string& system_sid,
                                                  const std::string& infoarea) {
    using R = Result<std::set<std::string>, Error>;
    auto ids = store.ListEntityIds({infoarea}, CatalogScopeKind::Infoarea);
    if (ids.IsErr()) return R::Err(std::move(ids).Error());
    std::vector<EntityId> wanted;
    for (const auto& text : ids.Value()) {
        auto id = EntityId::Create(text);
        if (id.IsOk()) wanted.push_back(std::move(id).Value());
    }
    auto entities = store.GetEntities(wanted);
    if (entities.IsErr()) return R::Err(std::move(entities).Error());
    std::set<std::string> names;
    for (const auto& entity : entities.Value()) {
        if (entity.object_type == "RSPC" && entity.system_sid == system_sid) {
            names.insert(entity.technical_name);
        }
    }
    return R::Ok(std::move(names));
}

// True if SAP does not know this query any more. Queries are found in the
// where-used lists of InfoProviders; one that left all lists of an infoarea can
// still exist, so this is the only proof.
bool IsDeletedQuery(IAdtSession& session, const CatalogEntity& entity) {
    auto query = BwReadQueryComponent(session, "QUERY", entity.technical_name, "a", "");
    return query.IsErr() && query.Error().category == ErrorCategory::NotFound;
}

} // anonymous namespace

namespace {

Error InterruptedError() {
    return Error{"CatalogSync", "", std::nullopt, "The sync was interrupted.", std::nullopt};
}

// Once the run is to stop, no further request is sent: what is being read ends
// soon instead of after every object of it.
class InterruptibleSession final : public IAdtSession {
public:
    InterruptibleSession(IAdtSession& inner, std::function<bool()> stop)
        : inner_(inner), stop_(std::move(stop)) {}

    std::string LogonUserName() const override { return inner_.LogonUserName(); }
    Result<HttpResponse, Error> Get(std::string_view path, const HttpHeaders& headers) override {
        if (Stop()) return Stopped<HttpResponse>();
        return inner_.Get(path, headers);
    }
    Result<HttpResponse, Error> Post(std::string_view path, std::string_view body,
                                     std::string_view content_type,
                                     const HttpHeaders& headers) override {
        if (Stop()) return Stopped<HttpResponse>();
        return inner_.Post(path, body, content_type, headers);
    }
    Result<HttpResponse, Error> Put(std::string_view path, std::string_view body,
                                    std::string_view content_type,
                                    const HttpHeaders& headers) override {
        if (Stop()) return Stopped<HttpResponse>();
        return inner_.Put(path, body, content_type, headers);
    }
    Result<HttpResponse, Error> Delete(std::string_view path,
                                       const HttpHeaders& headers) override {
        if (Stop()) return Stopped<HttpResponse>();
        return inner_.Delete(path, headers);
    }
    BwDiscoveryCache* DiscoveryCache() override { return &discovery_; }
    void SetStateful(bool enabled) override { inner_.SetStateful(enabled); }
    void SetReadTimeout(std::optional<std::chrono::seconds> timeout) override {
        inner_.SetReadTimeout(timeout);
    }
    bool IsStateful() const override { return inner_.IsStateful(); }
    Result<std::string, Error> FetchCsrfToken() override {
        if (Stop()) return Stopped<std::string>();
        return inner_.FetchCsrfToken();
    }
    Result<void, Error> SaveSession(const std::string& path) const override {
        return inner_.SaveSession(path);
    }
    Result<void, Error> LoadSession(const std::string& path) override {
        return inner_.LoadSession(path);
    }
    bool RecoverForNextOperation() override { return inner_.RecoverForNextOperation(); }
    Result<PollResult, Error> PollUntilComplete(std::string_view location_url,
                                                std::chrono::seconds timeout) override {
        if (Stop()) return Stopped<PollResult>();
        return inner_.PollUntilComplete(location_url, timeout);
    }

private:
    bool Stop() const { return stop_ && stop_(); }
    template <class T>
    static Result<T, Error> Stopped() {
        return Result<T, Error>::Err(InterruptedError());
    }

    IAdtSession& inner_;
    std::function<bool()> stop_;
    BwDiscoveryCache discovery_;
};

}  // anonymous namespace

std::unique_ptr<IAdtSession> MakeInterruptibleSession(IAdtSession& inner,
                                                      std::function<bool()> stop) {
    return std::make_unique<InterruptibleSession>(inner, std::move(stop));
}

Result<CatalogSyncRunSummary, Error> CatalogSync(IAdtSession& real_session, ICatalogStore& store,
                                                   const CatalogBuildOptions& options,
                                                   const std::string& scope_label,
                                                   const CatalogSyncPipelineOptions& pipeline_opts) {
    const auto stop_requested = [&pipeline_opts] {
        return pipeline_opts.interrupted && pipeline_opts.interrupted();
    };
    InterruptibleSession session(real_session, pipeline_opts.interrupted);

    CatalogSyncRunSummary summary;
    summary.id = NewRunId();
    summary.started_at = UtcTimestampNow();
    summary.mode = "incremental";
    summary.scope = scope_label;

    std::set<std::string> done_packages;
    std::set<std::string> done_infoareas;
    bool resumed = false;

    if (pipeline_opts.resume) {
        auto loaded = store.LoadSyncCheckpoint();
        if (loaded.IsErr()) {
            return Result<CatalogSyncRunSummary, Error>::Err(std::move(loaded).Error());
        }
        const auto& state = loaded.Value();
        if (state.exists) {
            auto sorted = [](std::vector<std::string> v) {
                std::sort(v.begin(), v.end());
                return v;
            };
            bool scope_matches = state.sid == options.system_sid &&
                                  sorted(state.requested_packages) == sorted(options.packages) &&
                                  sorted(state.requested_infoareas) == sorted(options.infoareas);
            if (!scope_matches) {
                return Result<CatalogSyncRunSummary, Error>::Err(Error{
                    "CatalogSync", "", std::nullopt,
                    "The checkpoint stored in this DuckDB file was recorded for a different "
                    "sid/scope — won't resume. Run without --resume (this starts a fresh "
                    "checkpoint) if the scope has changed on purpose.",
                    std::nullopt});
            }
            const auto is_open = [](const std::vector<std::string>& requested,
                                    const std::set<std::string>& done) {
                return std::any_of(requested.begin(), requested.end(),
                                   [&](const auto& name) { return done.count(name) == 0; });
            };
            // Decided on the scopes: a partial run is marked as completed, too.
            resumed = is_open(options.packages, state.completed_packages) ||
                      is_open(options.infoareas, state.completed_infoareas);
            const auto different = DescribeDifferences(state.read_options, ReadOptions(options));
            if (resumed && !different.empty()) {
                Error error{"CatalogSync", "", std::nullopt,
                            "Won't resume: the completed packages and infoareas were read with "
                            "other options: " + different,
                            std::nullopt, ErrorCategory::Validation};
                error.hint = "Use the same options, or leave out --resume to read everything "
                             "again with the new ones.";
                return Result<CatalogSyncRunSummary, Error>::Err(std::move(error));
            }
        }
        if (resumed) {
            done_packages = state.completed_packages;
            done_infoareas = state.completed_infoareas;
        } else if (pipeline_opts.on_notice) {
            pipeline_opts.on_notice("Nothing to resume, starting a new sync.");
        }
    }
    if (!resumed) {
        auto reset = store.ResetSyncCheckpoint(options.system_sid, options.packages,
                                               options.infoareas, ReadOptions(options));
        if (reset.IsErr()) {
            return Result<CatalogSyncRunSummary, Error>::Err(std::move(reset).Error());
        }
    }

    // Read in this run. A scope of a resumed run may read an object again that a
    // completed scope has written; that replaces it with the same.
    std::set<std::string> seen_ids;
    auto stored = store.ListEntityIds({});
    if (stored.IsErr()) {
        return Result<CatalogSyncRunSummary, Error>::Err(std::move(stored).Error());
    }
    SyncDelta delta(store, {stored.Value().begin(), stored.Value().end()});

    const int total = static_cast<int>(options.packages.size() + options.infoareas.size());
    int index = 0;
    // What this run proves: the objects that exist, and where none is missing.
    std::set<std::string> present_ids;
    std::set<std::string> listed_packages;
    std::set<std::string> listed_infoareas;
    std::set<std::string> not_listed_packages;
    bool interrupted = false;
    int items_done = 0;  // whose objects were written
    std::set<std::string> unread_items;  // InfoObjects
    std::set<std::string> unread_code;
    bool details_unread = false;
    bool chains_read = true;  // in every infoarea
    std::map<std::string, std::set<std::string>> unknown_parts;
    Error interrupt_error{"CatalogSync", "", std::nullopt, "", std::nullopt};

    // Processes one package/infoarea: skips it silently if already done (a
    // resumed item), otherwise builds its slice, upserts entities/fields/
    // edges, and appends a checkpoint event. Returns false to signal the
    // caller should stop the whole loop (a fatal error occurred).
    auto process_item = [&](const std::string& kind, const std::string& name,
                             const std::function<Result<CatalogScopeRead, Error>(CatalogFeed&)>&
                                 build_one) {
        ++index;
        bool already_done =
            (kind == "infoarea") ? done_infoareas.count(name) > 0 : done_packages.count(name) > 0;
        if (already_done) {
            return true;
        }
        if (stop_requested()) {
            interrupted = true;
            interrupt_error = InterruptedError();
            return false;
        }

        CatalogFeed item_feed;
        item_feed.system_sid = options.system_sid;
        item_feed.built_at = UtcTimestampNow();

        auto build_result = build_one(item_feed);
        // What was read while stopping is incomplete: none of it is written,
        // and its complaints are not the run's.
        if (stop_requested()) {
            interrupted = true;
            interrupt_error = InterruptedError();
            return false;
        }
        summary.warnings.insert(summary.warnings.end(), item_feed.warnings.begin(),
                                item_feed.warnings.end());
        if (build_result.IsErr()) {
            interrupted = true;
            interrupt_error = std::move(build_result).Error();
            return false;
        }
        const auto read = std::move(build_result).Value();
        for (const auto& [type, ids] : item_feed.unknown_parts_by_type) {
            unknown_parts[type].insert(ids.begin(), ids.end());
        }
        // An infoarea SAP lists nothing of, and of which nothing is stored, was
        // not there to be read.
        bool missing = read.missing;
        if (!missing && read.listed_nothing) {
            auto known = store.ListEntityIds({name}, CatalogScopeKind::Infoarea);
            if (known.IsErr()) {
                interrupted = true;
                interrupt_error = known.Error();
                return false;
            }
            if (known.Value().empty()) {
                missing = true;
                summary.warnings.push_back("infoarea " + name +
                                           " does not exist in SAP or is empty; check the name");
            }
        }
        if (missing) {
            summary.missing_scopes.push_back(kind + ":" + name);
            if (pipeline_opts.on_progress) {
                pipeline_opts.on_progress(CatalogSyncProgress{kind, name, index, total});
            }
            return true;
        }
        auto& listed = kind == "infoarea" ? listed_infoareas : listed_packages;
        listed.insert(read.listed.begin(), read.listed.end());
        not_listed_packages.insert(read.not_listed.begin(), read.not_listed.end());
        if (read.failed) summary.incomplete_scopes.push_back(kind + ":" + name);

        const auto counted = delta.Snapshot();
        RemoveDuplicates(item_feed);
        for (const auto& entity : item_feed.entities) {
            present_ids.insert(entity.id.Value());
            // What is only referred to is met again, though nothing is written
            // for it. What failed to read is not: nothing was compared.
            if (entity.detail == CatalogDetail::Reference) delta.Met(entity.id);
        }
        unread_items.insert(read.unread.begin(), read.unread.end());
        unread_code.insert(read.code_unread.begin(), read.code_unread.end());
        details_unread = details_unread || read.details_unread;
        if (kind == "infoarea") chains_read = chains_read && read.chains_read;
        auto& entities = item_feed.entities;
        entities.erase(std::remove_if(entities.begin(), entities.end(),
                                      [&](const CatalogEntity& entity) {
                                          return entity.detail == CatalogDetail::Reference &&
                                                 delta.StoredIds().count(entity.id.Value()) != 0;
                                      }),
                       entities.end());
        // The scope and its checkpoint are written together or not at all.
        auto written = store.InBatch([&]() -> Result<void, Error> {
            auto kept = KeepStoredDetails(store, delta.StoredIds(), item_feed);
            if (kept.IsErr()) return kept;
            // Edges first: whether an edge of a new object is a change depends
            // on the object not being stored yet.
            auto edges = delta.WriteEdges(item_feed.edges,
                                          {read.edges_read.begin(), read.edges_read.end()});
            if (edges.IsErr()) return edges;
            auto entities_written = delta.WriteEntities(entities, item_feed.fields);
            if (entities_written.IsErr() || read.failed) return entities_written;
            return store.RecordSyncCheckpointItem(kind, name, static_cast<int>(entities.size()),
                                                  static_cast<int>(item_feed.fields.size()));
        });
        if (written.IsErr()) {
            delta.Restore(counted);
            interrupted = true;
            interrupt_error = std::move(written).Error();
            return false;
        }

        ++items_done;
        if (pipeline_opts.on_progress) {
            pipeline_opts.on_progress(CatalogSyncProgress{kind, name, index, total});
        }
        return true;
    };

    for (const auto& package : options.packages) {
        if (!process_item("package", package, [&](CatalogFeed& f) {
                return BuildAbapDdicCdsScope(session, package, options, f, seen_ids);
            })) {
            break;
        }
    }
    if (!interrupted) {
        CatalogBwCache bw_cache;
        for (const auto& infoarea : options.infoareas) {
            if (!process_item("infoarea", infoarea, [&](CatalogFeed& f) {
                    auto chains = StoredChains(store, options.system_sid, infoarea);
                    if (chains.IsErr()) {
                        return Result<CatalogScopeRead, Error>::Err(std::move(chains).Error());
                    }
                    auto scoped = options;
                    scoped.known_chains = std::move(chains).Value();
                    return BuildBwScope(session, infoarea, scoped, f, seen_ids, &bw_cache);
                })) {
                break;
            }
        }
    }

    for (auto& warning : UnknownPartsWarnings(unknown_parts)) {
        summary.warnings.push_back(std::move(warning));
    }

    if (interrupted) {
        // Nothing written and nothing to resume: the run failed (wrong password,
        // no connection). The cache is what it was before.
        summary.status =
            items_done == 0 && !resumed && !stop_requested() ? "failed" : "interrupted";
        if (summary.status == "failed") {
            summary.warnings.push_back(interrupt_error.ToString());
        }
        summary.added = delta.Added();
        summary.changed = delta.Changed();
        summary.unchanged = delta.Unchanged();
        summary.removed = 0;
        summary.finished_at = UtcTimestampNow();
        (void)store.MarkSyncCheckpointInterrupted(interrupt_error.ToString());  // best-effort
        (void)store.RecordSyncRun(summary);  // best-effort — failure itself is the return value
        return Result<CatalogSyncRunSummary, Error>::Err(std::move(interrupt_error));
    }

    auto completed = store.MarkSyncCheckpointCompleted();
    if (completed.IsErr()) {
        return Result<CatalogSyncRunSummary, Error>::Err(std::move(completed).Error());
    }

    // An entity is removed only if this run listed its scope completely and did not
    // meet it. A resumed run did not see what its completed scopes contain.
    std::vector<EntityId> to_remove;
    std::vector<std::string> curated_gone;
    const auto collect = [&](const std::set<std::string>& scopes, CatalogScopeKind kind) {
        if (resumed || scopes.empty()) return Result<void, Error>::Ok();  // empty: no filter
        auto ids = store.ListEntityIds({scopes.begin(), scopes.end()}, kind);
        if (ids.IsErr()) return Result<void, Error>::Err(std::move(ids).Error());
        for (const auto& id_text : ids.Value()) {
            if (present_ids.count(id_text) != 0) continue;
            auto id = EntityId::Create(id_text);
            if (id.IsErr()) continue;
            auto entity = store.GetEntity(id.Value());
            if (entity.IsErr()) return Result<void, Error>::Err(std::move(entity).Error());
            if (!entity.Value().has_value()) continue;
            if (kind == CatalogScopeKind::Infoarea && entity.Value()->object_type == "ELEM" &&
                !IsDeletedQuery(session, *entity.Value())) {
                continue;
            }
            if (entity.Value()->object_type == "RSPC" && !chains_read) continue;
            const auto& gone = *entity.Value();
            if (gone.biz_curated_by.has_value() || gone.biz_curated_at.has_value()) {
                curated_gone.push_back(gone.object_type + " " + gone.technical_name);
            }
            to_remove.push_back(std::move(id).Value());
        }
        return Result<void, Error>::Ok();
    };
    for (const auto& name : not_listed_packages) listed_packages.erase(name);
    for (auto collected : {collect(listed_packages, CatalogScopeKind::Package),
                           collect(listed_infoareas, CatalogScopeKind::Infoarea)}) {
        if (collected.IsErr()) {
            return Result<CatalogSyncRunSummary, Error>::Err(std::move(collected).Error());
        }
    }
    if (!to_remove.empty()) {
        auto deleted = store.DeleteEntities(to_remove);
        if (deleted.IsErr()) {
            return Result<CatalogSyncRunSummary, Error>::Err(std::move(deleted).Error());
        }
    }
    if (!curated_gone.empty()) {
        constexpr std::size_t kNamed = 20;
        std::string names;
        for (std::size_t i = 0; i < std::min(kNamed, curated_gone.size()); ++i) {
            names += (i == 0 ? "" : ", ") + curated_gone[i];
        }
        if (curated_gone.size() > kNamed) names += ", ...";
        summary.warnings.push_back(
            "curation of " + std::to_string(curated_gone.size()) +
            " removed objects is kept and comes back with them: " + names);
    }
    int removed_total = static_cast<int>(to_remove.size());
    // InfoObjects were read because other objects referred to them; no scope
    // lists them. Only a run that read everything knows that no one does now.
    // Without InfoObject details nothing says what an InfoObject refers to.
    if (!resumed && options.iobj_details && !options.infoareas.empty() &&
        summary.incomplete_scopes.empty() && summary.missing_scopes.empty()) {
        auto orphans = store.ListUnreferencedInfoObjects();
        if (orphans.IsErr()) {
            return Result<CatalogSyncRunSummary, Error>::Err(std::move(orphans).Error());
        }
        std::vector<EntityId> ids;
        for (const auto& text : orphans.Value()) {
            auto id = EntityId::Create(text);
            if (id.IsOk() && present_ids.count(text) == 0) ids.push_back(std::move(id).Value());
        }
        if (!ids.empty()) {
            auto deleted = store.DeleteEntities(ids);
            if (deleted.IsErr()) {
                return Result<CatalogSyncRunSummary, Error>::Err(std::move(deleted).Error());
            }
            removed_total += static_cast<int>(ids.size());
        }
    }

    summary.added = delta.Added();
    summary.changed = delta.Changed();
    summary.unchanged = delta.Unchanged();
    summary.removed = removed_total;
    const bool unread = !summary.incomplete_scopes.empty() || !summary.missing_scopes.empty();
    if (!unread_items.empty()) {
        summary.warnings.push_back(std::to_string(unread_items.size()) +
                                   " referenced InfoObjects could not be read; they are in the "
                                   "catalog without their definition");
    }
    if (!unread_code.empty()) {
        std::string names;
        std::size_t named = 0;
        for (const auto& name : unread_code) {
            if (++named > 10) break;
            names += (named == 1 ? "" : ", ") + name;
        }
        summary.warnings.push_back("the source of " + std::to_string(unread_code.size()) +
                                   " transformation routines could not be read: " + names +
                                   (unread_code.size() > 10 ? ", ..." : ""));
    }
    // Every scope that was asked for is missing or could not be read, and not
    // one object was met: the run failed (e.g. every request timed out). With
    // one scope read, what could not be read is "partial", to be resumed.
    const bool nothing_read =
        !resumed && present_ids.empty() && removed_total == 0 &&
        summary.incomplete_scopes.size() + summary.missing_scopes.size() >=
            static_cast<std::size_t>(total);
    const bool parts_missing = !unread_items.empty() || !unread_code.empty() || details_unread;
    summary.status = nothing_read              ? "failed"
                     : unread || parts_missing ? "partial"
                                               : "ok";
    // A missing scope is one that was not completely read.
    summary.incomplete_scopes.insert(summary.incomplete_scopes.end(),
                                     summary.missing_scopes.begin(), summary.missing_scopes.end());
    summary.finished_at = UtcTimestampNow();

    auto record_result = store.RecordSyncRun(summary);
    if (record_result.IsErr()) {
        return Result<CatalogSyncRunSummary, Error>::Err(std::move(record_result).Error());
    }

    return Result<CatalogSyncRunSummary, Error>::Ok(std::move(summary));
}

} // namespace erpl_adt
