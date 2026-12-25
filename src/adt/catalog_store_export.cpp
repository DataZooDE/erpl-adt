#include <erpl_adt/adt/catalog_store_export.hpp>

#include <erpl_adt/adt/catalog_export.hpp>

#include <algorithm>
#include <cctype>
#include <ctime>
#include <limits>
#include <map>
#include <set>
#include <sstream>

namespace erpl_adt {

namespace {

Error Invalid(const std::string& message) {
    return Error{"catalog export", "", std::nullopt, message, std::nullopt,
                 ErrorCategory::Validation};
}

std::string Now() {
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

// One CSV cell. A text a spreadsheet would run as a formula gets a quote in
// front: curated texts are typed by anybody who may use the web page.
std::string Cell(std::string value) {
    if (!value.empty() && std::string("=+-@\t\r").find(value.front()) != std::string::npos) {
        value.insert(0, 1, '\'');
    }
    if (value.find_first_of(",\"\r\n") == std::string::npos) return value;
    std::string quoted = "\"";
    for (char c : value) {
        if (c == '"') quoted += '"';
        quoted += c;
    }
    return quoted + "\"";
}

// What an InfoArea export needs beyond the objects of the area, so that nothing
// in it points at something that is not there. SAP gives transformations, DTPs
// and InfoObjects no InfoArea. Only BW edges are followed.
Result<std::map<std::string, std::string>, Error> ScopeClosure(
    ICatalogStore& store, const std::vector<std::string>& members) {
    using R = Result<std::map<std::string, std::string>, Error>;
    constexpr int kAll = std::numeric_limits<int>::max() - 1;
    std::map<std::string, std::string> reasons;
    for (const auto& id : members) reasons.emplace(id, "member");

    // Upstream: what loads into the scope or is composed into it. `loads` says
    // whether the loading of this object is part of the scope too.
    std::vector<std::pair<std::string, bool>> upstream;
    for (const auto& id : members) upstream.emplace_back(id, true);
    for (std::size_t next = 0; next < upstream.size(); ++next) {
        const auto [text, loads] = upstream[next];
        auto id = EntityId::Create(text);
        if (id.IsErr()) continue;
        auto edges = store.GetEdgesTo(id.Value(), kAll);
        if (edges.IsErr()) return R::Err(std::move(edges).Error());
        for (const auto& edge : edges.Value()) {
            const bool load = edge.kind == "lineage";
            const bool composed = edge.kind == "xref" || edge.kind == "hcpr_input";
            if (!composed && !(load && loads)) continue;
            const auto from = edge.from_id.Value();
            if (reasons.count(from) != 0) continue;
            auto source = store.GetEntity(edge.from_id);
            if (source.IsErr()) return R::Err(std::move(source).Error());
            if (!source.Value().has_value() || source.Value()->domain != CatalogDomain::Bw) {
                continue;
            }
            const auto& type = source.Value()->object_type;
            const bool connector = type == "TRFN" || type == "DTPA" || type == "TRCS";
            reasons.emplace(from, load ? "connector" : "referenced");
            upstream.emplace_back(from, load && connector);
        }
    }

    // What these objects refer to: InfoObjects, and what those refer to.
    std::vector<std::string> referring;
    for (const auto& item : reasons) referring.push_back(item.first);
    for (std::size_t next = 0; next < referring.size(); ++next) {
        auto id = EntityId::Create(referring[next]);
        if (id.IsErr()) continue;
        auto edges = store.GetEdgesFrom(id.Value(), kAll);
        if (edges.IsErr()) return R::Err(std::move(edges).Error());
        for (const auto& edge : edges.Value()) {
            if (edge.kind == "lineage" || edge.kind == "xref" || edge.kind == "hcpr_input") {
                continue;
            }
            const auto to = edge.to_id.Value();
            if (reasons.count(to) != 0) continue;
            auto target = store.GetEntity(edge.to_id);
            if (target.IsErr()) return R::Err(std::move(target).Error());
            if (!target.Value().has_value() || target.Value()->domain != CatalogDomain::Bw) {
                continue;
            }
            reasons.emplace(to, "referenced");
            referring.push_back(to);
        }
    }
    return R::Ok(std::move(reasons));
}

std::string RenderCsv(const CatalogFeed& feed, bool include_curation) {
    std::map<std::string, std::size_t> field_counts;
    for (const auto& field : feed.fields) ++field_counts[field.entity_id.Value()];
    std::ostringstream out;
    out << "id,domain,object_type,object_subtype,technical_name,display_name,"
           "package_or_infoarea,system_sid,field_count";
    if (include_curation) out << ",definition,owner,lob,confidentiality,curated_by,curated_at";
    const bool scoped = !feed.scope_counts.empty();
    if (scoped) out << ",scope_reason";
    out << "\r\n";
    for (const auto& e : feed.entities) {
        out << Cell(e.id.Value()) << ',' << Cell(ToString(e.domain)) << ','
            << Cell(e.object_type) << ',' << Cell(e.object_subtype.value_or("")) << ','
            << Cell(e.technical_name) << ',' << Cell(e.display_name) << ','
            << Cell(e.package_or_infoarea.value_or("")) << ',' << Cell(e.system_sid) << ','
            << field_counts[e.id.Value()];
        if (include_curation) {
            for (const auto* value : {&e.biz_definition, &e.biz_owner, &e.biz_lob,
                                      &e.biz_confidentiality, &e.biz_curated_by,
                                      &e.biz_curated_at}) {
                out << ',' << Cell(value->value_or(""));
            }
        }
        if (scoped) out << ',' << Cell(e.scope_reason.value_or(""));
        out << "\r\n";
    }
    return out.str();
}

// The store returns fields by name. Those of a BW provider go back into the
// order SAP lists its columns in, with their position.
void OrderColumns(CatalogFeed& feed) {
    std::map<std::string, std::map<std::string, int>> ordinals;  // entity -> field
    for (const auto& entity : feed.entities) {
        if (!entity.bw.has_value()) continue;
        for (const auto& row : entity.bw->rows) {
            if (row.table != "bw_provider_fields") continue;
            ordinals[entity.id.Value()].emplace(row.values.value("name", ""),
                                                row.values.value("ordinal", 0));
        }
    }
    for (auto& field : feed.fields) {
        const auto of_entity = ordinals.find(field.entity_id.Value());
        if (of_entity == ordinals.end()) continue;
        const auto found = of_entity->second.find(field.name);
        if (found != of_entity->second.end()) field.ordinal = found->second;
    }
    // Fields are in entity order already; only those of one entity move.
    for (auto first = feed.fields.begin(); first != feed.fields.end();) {
        const auto last = std::find_if(first, feed.fields.end(), [&](const CatalogField& f) {
            return f.entity_id.Value() != first->entity_id.Value();
        });
        std::stable_sort(first, last, [](const CatalogField& a, const CatalogField& b) {
            constexpr int kNone = std::numeric_limits<int>::max();
            return a.ordinal.value_or(kNone) < b.ordinal.value_or(kNone);
        });
        first = last;
    }
}

std::string FileSafe(std::string text) {
    for (char& c : text) {
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '-' && c != '_') c = '_';
    }
    return text;
}

} // anonymous namespace

Result<CatalogStoreExport, Error> ExportCatalogStore(ICatalogStore& store,
                                                     const CatalogStoreExportOptions& options) {
    using R = Result<CatalogStoreExport, Error>;
    const auto& format = options.format;
    if (format != "json" && format != "csv" && format != "openmetadata" && format != "mermaid") {
        return R::Err(Invalid("Unknown format '" + format +
                              "'. Allowed: json, csv, openmetadata, mermaid."));
    }
    if (options.infoarea && options.package) {
        return R::Err(Invalid("Give an infoarea or a package, not both."));
    }

    std::vector<std::string> scope;
    auto kind = CatalogScopeKind::Any;
    std::string scope_name;
    if (options.infoarea) {
        scope = {*options.infoarea};
        kind = CatalogScopeKind::Infoarea;
        scope_name = "infoarea " + *options.infoarea;
    } else if (options.package) {
        scope = {*options.package};
        kind = CatalogScopeKind::Package;
        scope_name = "package " + *options.package;
    }
    auto ids = store.ListEntityIds(scope, kind);
    if (ids.IsErr()) return R::Err(std::move(ids).Error());
    if (ids.Value().empty() && !scope.empty()) {
        return R::Err(Error{"catalog export", "", std::nullopt,
                            "The catalog has no objects of " + scope_name + ".", std::nullopt,
                            ErrorCategory::NotFound});
    }
    auto sorted = std::move(ids).Value();
    std::sort(sorted.begin(), sorted.end());

    if (options.system_sid) {
        auto of_system = store.ListEntityIdsOfSystem(*options.system_sid);
        if (of_system.IsErr()) return R::Err(std::move(of_system).Error());
        sorted.erase(std::remove_if(sorted.begin(), sorted.end(),
                                    [&](const std::string& id) {
                                        return of_system.Value().count(id) == 0;
                                    }),
                     sorted.end());
        if (sorted.empty()) {
            return R::Err(Error{"catalog export", "", std::nullopt,
                                "The catalog has no objects of system " + *options.system_sid +
                                    (scope.empty() ? "." : " in " + scope_name + "."),
                                std::nullopt, ErrorCategory::NotFound});
        }
    }
    std::map<std::string, std::string> reasons;
    std::map<std::string, std::size_t> scope_counts;
    if (!scope.empty()) {
        auto closure = ScopeClosure(store, sorted);
        if (closure.IsErr()) return R::Err(std::move(closure).Error());
        reasons = std::move(closure).Value();
        sorted.clear();
        for (const auto& item : reasons) sorted.push_back(item.first);
        for (const char* reason : {"member", "connector", "referenced"}) scope_counts[reason] = 0;
        for (const auto& item : reasons) ++scope_counts[item.second];
    }
    // Every id of the export, not only of this page: an edge to another page is
    // not an external one.
    const std::set<std::string> exported_ids(sorted.begin(), sorted.end());
    const auto total = sorted.size();
    sorted.erase(sorted.begin(),
                 sorted.begin() + static_cast<std::ptrdiff_t>(std::min(options.offset, total)));
    if (options.limit && *options.limit < sorted.size()) sorted.resize(*options.limit);

    CatalogFeed feed;
    feed.built_at = Now();
    // Every page of an OpenMetadata export names its objects the same way.
    if (format == "openmetadata") {
        auto systems = store.ListSystemIds();
        if (systems.IsErr()) return R::Err(std::move(systems).Error());
        for (const auto& sid : systems.Value()) {
            auto of_system = store.ListEntityIdsOfSystem(sid);
            if (of_system.IsErr()) return R::Err(std::move(of_system).Error());
            std::size_t count = 0;
            for (const auto& id : of_system.Value()) count += exported_ids.count(id);
            if (count > 0) feed.systems[sid] = count;
        }
    }
    feed.scope_counts = scope_counts;
    feed.external_edges.emplace();
    std::size_t bw_objects = 0;
    std::size_t tables = 0;
    // In batches: one query per table and batch, not three per object.
    std::vector<EntityId> wanted;
    wanted.reserve(sorted.size());
    for (const auto& text : sorted) {
        auto id = EntityId::Create(text);
        if (id.IsOk()) wanted.push_back(std::move(id).Value());
    }
    auto found = store.GetEntities(wanted);
    if (found.IsErr()) return R::Err(std::move(found).Error());
    feed.entities = std::move(found).Value();

    auto fields = store.GetFieldsOf(wanted);
    if (fields.IsErr()) return R::Err(std::move(fields).Error());
    auto fields_of = std::move(fields).Value();
    std::map<std::string, std::vector<CatalogEdge>> edges_of;
    if (format == "json" || format == "mermaid") {
        auto edges = store.GetEdgesFromOf(wanted);
        if (edges.IsErr()) return R::Err(std::move(edges).Error());
        edges_of = std::move(edges).Value();
    }

    for (auto& entity : feed.entities) {
        if (!options.include_curation) {
            entity.biz_definition.reset();
            entity.biz_owner.reset();
            entity.biz_lob.reset();
            entity.biz_confidentiality.reset();
            entity.biz_curated_by.reset();
            entity.biz_curated_at.reset();
        }
        if (feed.system_sid.empty()) feed.system_sid = entity.system_sid;
        if (entity.domain == CatalogDomain::Bw) ++bw_objects;
        if (entity.domain == CatalogDomain::Ddic || entity.domain == CatalogDomain::Cds) ++tables;

        if (const auto it = fields_of.find(entity.id.Value()); it != fields_of.end()) {
            for (auto& field : it->second) feed.fields.push_back(std::move(field));
            fields_of.erase(it);
        }
        const auto reason = reasons.find(entity.id.Value());
        const bool member = reason != reasons.end() && reason->second == "member";
        if (const auto it = edges_of.find(entity.id.Value()); it != edges_of.end()) {
            for (auto& edge : it->second) {
                if (exported_ids.count(edge.to_id.Value()) != 0) {
                    feed.edges.push_back(std::move(edge));
                } else if (reasons.empty() || member) {
                    // What else uses a source or an InfoObject says nothing
                    // about the scope.
                    feed.external_edges->push_back(std::move(edge));
                }
            }
            edges_of.erase(it);
        }
        if (member && (format == "json" || format == "mermaid")) {
            auto incoming =
                store.GetEdgesTo(entity.id, std::numeric_limits<int>::max() - 1);
            if (incoming.IsErr()) return R::Err(std::move(incoming).Error());
            for (auto& edge : std::move(incoming).Value()) {
                if (exported_ids.count(edge.from_id.Value()) == 0) {
                    feed.external_edges->push_back(std::move(edge));
                }
            }
        }
        if (reason != reasons.end()) entity.scope_reason = reason->second;
    }

    if (format == "json") {
        // In batches: one query per bw table and batch, not per object.
        constexpr std::size_t kBatch = 500;
        std::vector<std::size_t> bw;
        for (std::size_t i = 0; i < feed.entities.size(); ++i) {
            if (feed.entities[i].domain == CatalogDomain::Bw) bw.push_back(i);
        }
        for (std::size_t first = 0; first < bw.size(); first += kBatch) {
            const auto last = std::min(bw.size(), first + kBatch);
            std::vector<EntityId> batch_ids;
            for (std::size_t i = first; i < last; ++i) batch_ids.push_back(feed.entities[bw[i]].id);
            auto read = store.GetBwRowsOf(batch_ids);
            if (read.IsErr()) return R::Err(std::move(read).Error());
            auto rows = std::move(read).Value();
            for (std::size_t i = first; i < last; ++i) {
                auto found = rows.find(feed.entities[bw[i]].id.Value());
                if (found != rows.end()) {
                    feed.entities[bw[i]].bw = CatalogBwDetail{std::move(found->second)};
                }
            }
        }
        OrderColumns(feed);
    }

    CatalogStoreExport result;
    result.entity_count = feed.entities.size();
    result.total_entities = total;
    result.scope_counts = scope_counts;
    std::string stem = "catalog";
    if (options.system_sid) stem += "-" + FileSafe(*options.system_sid);
    if (!scope.empty()) stem += "-" + FileSafe(scope.front());
    if (format == "json") {
        result.text = RenderCatalogFeedJson(feed);
        result.filename = stem + ".json";
        result.mime_type = "application/json";
    } else if (format == "csv") {
        result.text = RenderCsv(feed, options.include_curation);
        result.filename = stem + ".csv";
        result.mime_type = "text/csv";
    } else if (format == "openmetadata") {
        if (tables == 0 && !feed.entities.empty()) {
            feed.warnings.push_back(
                "tables is empty: the OpenMetadata profile holds DDIC and CDS objects only, "
                "and this scope has " + std::to_string(feed.entities.size()) + " objects (" +
                std::to_string(bw_objects) + " BW) and none of those. Use json, csv or mermaid.");
        }
        result.text = RenderCatalogFeedOpenMetadataJson(feed, "erpl_adt", feed.system_sid);
        result.filename = stem + "-openmetadata.json";
        result.mime_type = "application/json";
    } else {
        result.text = RenderCatalogFeedMermaid(feed);
        result.filename = stem + ".mmd";
        result.mime_type = "text/vnd.mermaid";
    }
    return R::Ok(std::move(result));
}

} // namespace erpl_adt
