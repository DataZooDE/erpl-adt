#include <erpl_adt/adt/catalog_build.hpp>
#include <erpl_adt/adt/packages.hpp>

#include "bw_tables.hpp"
#include "catalog_bw_map.hpp"

#include <erpl_adt/adt/bw_export.hpp>
#include <erpl_adt/adt/catalog_ids.hpp>
#include <erpl_adt/adt/catalog_lineage.hpp>
#include <erpl_adt/adt/ddic.hpp>
#include <erpl_adt/adt/ddic_cds.hpp>
#include <erpl_adt/adt/rfc_function_module.hpp>
#include <erpl_adt/adt/source.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <ctime>
#include <map>
#include <set>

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

std::string ToUpperCopy(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}

CatalogDomain ClassifyAbapObjectType(const std::string& object_type) {
    if (object_type.rfind("TABL", 0) == 0) return CatalogDomain::Ddic;
    if (object_type.rfind("DDLS", 0) == 0) return CatalogDomain::Cds;
    return CatalogDomain::Abap;
}

std::string MakeFieldId(const EntityId& entity_id, const std::string& name) {
    return entity_id.Value() + "#" + name;
}

CatalogEntity MakeEntity(const std::string& system_sid,
                          CatalogDomain domain,
                          const std::string& object_type,
                          const std::string& technical_name,
                          const std::string& display_name,
                          const std::optional<std::string>& package_or_infoarea) {
    CatalogEntity entity(DeriveEntityId(system_sid, domain, object_type, technical_name));
    entity.system_sid = system_sid;
    entity.domain = domain;
    entity.object_type = object_type;
    entity.technical_name = technical_name;
    entity.display_name = display_name.empty() ? technical_name : display_name;
    entity.package_or_infoarea = package_or_infoarea;
    entity.extracted_at = UtcTimestampNow();
    return entity;
}

// The target of an edge that is not known any better: its type is not looked up,
// and no scope listed it.
CatalogEntity MakeReference(const std::string& system_sid, CatalogDomain domain,
                            const std::string& name) {
    auto entity = MakeEntity(system_sid, domain, "unknown", name, name, std::nullopt);
    entity.detail = CatalogDetail::Reference;
    return entity;
}

// Number of objects per type that SAP serves no source text for.
using NoSourceByType = std::map<std::string, int>;

// Best-effort — a failed/missing raw-source fetch leaves entity.raw_json
// empty, never a hard failure: this is purely a fallback for whatever isn't
// structurally modeled yet, not a required part of the build. Only called when
// options.include_raw_source is set (opt-in — see catalog_build.hpp).
void MaybeAttachRawSource(IAdtSession& session, CatalogEntity& entity,
                          const std::string& uri, const CatalogBuildOptions& options,
                          CatalogFeed& feed, CatalogScopeRead& read,
                          NoSourceByType& no_source) {
    if (!options.include_raw_source || uri.empty()) return;
    auto raw = ReadSource(session, uri + "/source/main");
    if (raw.IsOk()) {
        entity.raw_json = raw.Value();
        return;
    }
    // Data elements, domains, message classes and many more have no source:
    // measured, SAP answers 404 or 406 for them. Say that once per type.
    const auto status = raw.Error().http_status;
    if (status == 404 || status == 406) {
        ++no_source[entity.object_type];
    } else {
        feed.warnings.push_back("raw source of " + entity.object_type + " " +
                                entity.technical_name + " not read: " + raw.Error().ToString());
        read.failed = true;
    }
}

} // anonymous namespace

// Errors in this class mean nothing downstream can succeed either (bad
// credentials, no network, CSRF handshake broken) — CatalogBuild (and
// CatalogSync's per-item loop, which reuses this same classification) abort
// immediately instead of recording every subsequent lookup as a warning.
bool IsFatalForWholeBuild(const Error& error) {
    switch (error.category) {
        case ErrorCategory::Connection:
        case ErrorCategory::Authentication:
        // A service that is not activated, or that this user may not reach, is
        // systemic in the same way — every later lookup hits the same wall.
        // These used to arrive as CsrfToken (every 403 did) and were fatal
        // then; keeping them fatal preserves that behaviour.
        case ErrorCategory::Authorization:
        case ErrorCategory::CsrfToken:
            return true;
        default:
            return false;
    }
}

// Walks one function group's function modules, appending an entity + fields
// (one per IMPORTING/EXPORTING/TABLES/CHANGING parameter) + "uses" edges to
// the DDIC structures those parameters reference. An unresolved function
// module (or the listing call itself) is a warning, not a hard failure — one
// bad function module must not fail the whole build, matching
// BuildAbapDdicCdsScope's own tolerance for a single unresolved table/CDS.
//
// A parameter's referenced type is captured as a stub entity
// (domain=Ddic, object_type="unknown") rather than resolved against a real
// TABL/DTEL lookup — the source text alone can't tell a table from a data
// element from a local TYPE, and a second round-trip per parameter to
// disambiguate would be a very large latency cost for a benefit (the exact
// object_type of the target) nothing downstream currently needs. This
// mirrors the project's existing dangling-edge convention (BW lineage stub
// entities in catalog_lineage.cpp).
Result<void, Error> BuildFunctionModuleEntities(IAdtSession& session,
                                                 const std::string& function_group,
                                                 const std::string& owning_package,
                                                 const CatalogBuildOptions& options,
                                                 CatalogFeed& feed,
                                                 std::set<std::string>& seen_ids,
                                                 CatalogScopeRead& read,
                                                 NoSourceByType& no_source) {
    std::vector<std::string> unrendered;
    auto modules = ListFunctionModules(session, function_group, &unrendered);
    if (modules.IsErr()) {
        if (IsFatalForWholeBuild(modules.Error())) {
            return Result<void, Error>::Err(std::move(modules).Error());
        }
        feed.warnings.push_back("function group " + function_group + ": " +
                                 modules.Error().ToString());
        read.not_listed.insert(owning_package);
        read.failed = true;
        return Result<void, Error>::Ok();
    }
    if (!unrendered.empty()) {
        feed.warnings.push_back("function group " + function_group +
                                ": SAP could not render all nodes: " + unrendered.front());
        read.not_listed.insert(owning_package);
        read.failed = true;
    }

    for (const auto& fm : modules.Value()) {
        auto fm_entity = MakeEntity(options.system_sid, CatalogDomain::Abap, "FUGR/FF",
                                     fm.object_name, fm.description, owning_package);
        if (!seen_ids.insert(fm_entity.id.Value()).second) {
            continue;  // already captured via another scope in this build
        }
        MaybeAttachRawSource(session, fm_entity, fm.object_uri, options, feed, read, no_source);

        auto signature = GetFunctionModuleSignature(session, fm.object_uri);
        if (signature.IsErr()) {
            if (IsFatalForWholeBuild(signature.Error())) {
                return Result<void, Error>::Err(std::move(signature).Error());
            }
            feed.warnings.push_back("function module " + fm.object_name + ": " +
                                     signature.Error().ToString());
            fm_entity.detail = CatalogDetail::None;
            read.failed = true;
        } else {
            read.edges_read.insert(fm_entity.id.Value());
            for (const auto& part : signature.Value().unparsed) {
                feed.warnings.push_back("function module " + fm.object_name +
                                        ": parameters may be missing, not understood: " + part);
            }
            std::set<std::string> edge_targets_this_fm;  // dedupe repeat-type params
            for (const auto& param : signature.Value().parameters) {
                CatalogField field(fm_entity.id);
                field.id = MakeFieldId(fm_entity.id, param.name);
                field.name = param.name;
                field.role = param.kind;
                if (param.type_name.has_value()) {
                    field.data_type = *param.type_name;
                } else if (!param.type.empty()) {
                    field.data_type = param.type;  // built-in or generic, no object to link
                }
                if (param.default_value.has_value()) {
                    field.description = (param.is_optional ? "optional, " : "") +
                                        std::string("default: '") + *param.default_value + "'";
                } else if (param.is_optional) {
                    field.description = "optional";
                }
                feed.fields.push_back(std::move(field));

                if (!param.type_name.has_value()) continue;
                if (!edge_targets_this_fm.insert(*param.type_name).second) continue;

                auto target_stub =
                    MakeReference(options.system_sid, CatalogDomain::Ddic, *param.type_name);
                if (seen_ids.insert(target_stub.id.Value()).second) {
                    feed.entities.push_back(target_stub);
                }

                CatalogEdge edge(fm_entity.id, target_stub.id);
                edge.id = fm_entity.id.Value() + "->" + target_stub.id.Value();
                edge.kind = "uses";
                edge.extracted_at = UtcTimestampNow();
                feed.edges.push_back(std::move(edge));
            }
        }

        feed.entities.push_back(std::move(fm_entity));
    }

    return Result<void, Error>::Ok();
}

// Walks one ABAP/DDIC/CDS package tree and appends entities/fields/warnings
// to `feed`. One unresolved *object* is recorded as a warning, not a hard
// failure — the caller still gets everything that *could* be resolved.
// A fatal (connection/auth/CSRF) error aborts the whole build instead, since
// nothing downstream can succeed either. `seen_ids` dedupes entities across
// overlapping/nested scopes (e.g. a parent package listed alongside one of
// its own sub-packages) and, for CatalogSync's resumable per-item loop,
// across separate invocations sharing the same checkpoint lineage.
Result<CatalogScopeRead, Error> BuildAbapDdicCdsScope(IAdtSession& session,
                                                       const std::string& package,
                                                       const CatalogBuildOptions& options,
                                                       CatalogFeed& feed,
                                                       std::set<std::string>& seen_ids) {
    using R = Result<CatalogScopeRead, Error>;
    CatalogScopeRead read;
    PackageTreeOptions tree_options;
    tree_options.root_package = package;
    tree_options.type_filter = options.type_filter;
    tree_options.max_depth = options.max_depth;

    std::vector<PackageTreeGap> gaps;
    std::vector<std::string> listed;
    auto tree = ListPackageTree(session, tree_options, &gaps, &listed);
    if (tree.IsErr()) {
        if (IsFatalForWholeBuild(tree.Error())) {
            return R::Err(std::move(tree).Error());
        }
        feed.warnings.push_back("package " + package + ": " + tree.Error().ToString());
        read.failed = true;
        return R::Ok(std::move(read));
    }
    read.listed.insert(listed.begin(), listed.end());
    std::map<std::string, std::string> packages_by_reason;
    for (const auto& gap : gaps) {
        // A sub-package that was asked for itself is read as a scope of its own.
        if (gap.package != package &&
            std::find(options.packages.begin(), options.packages.end(), gap.package) !=
                options.packages.end()) {
            continue;
        }
        auto& packages = packages_by_reason[gap.reason];
        packages += (packages.empty() ? "" : ", ") + gap.package;
        if (gap.kind != PackageTreeGap::Kind::BelowMaxDepth) read.failed = true;
    }
    for (const auto& [reason, packages] : packages_by_reason) {
        feed.warnings.push_back("package " + package + ": not all objects of " + packages +
                                " are in the catalog: " + reason);
    }
    if (options.type_filter.has_value()) {
        feed.warnings.push_back("package " + package + ": only objects of type " +
                                *options.type_filter + " were read");
    }

    // An empty list is also the answer for a package that does not exist.
    if (tree.Value().empty() && !read.failed && !options.type_filter.has_value()) {
        auto name = PackageName::Create(package);
        if (name.IsOk()) {
            auto existence = ResolvePackageExistence(session, name.Value());
            if (existence.IsOk() && !existence.Value().exists) {
                read.missing = true;
                read.listed.clear();
                feed.warnings.push_back("package " + package +
                                        " does not exist in SAP; check the name");
                return R::Ok(std::move(read));
            }
        }
    }

    std::size_t tables_not_expanded = 0;
    NoSourceByType no_source;
    std::size_t objects_read = 0;
    for (const auto& entry : tree.Value()) {
        if (options.on_object) options.on_object(++objects_read);
        auto domain = ClassifyAbapObjectType(entry.object_type);
        auto entity = MakeEntity(options.system_sid, domain, entry.object_type,
                                  entry.object_name, entry.description,
                                  entry.package_name.empty() ? package : entry.package_name);
        if (!seen_ids.insert(entity.id.Value()).second) {
            continue;  // already captured via another scope in this build
        }
        MaybeAttachRawSource(session, entity, entry.object_uri, options, feed, read, no_source);

        if (domain == CatalogDomain::Ddic) {
            auto table = GetTableDefinition(session, entry.object_name, options.resolve_ddic_types);
            if (table.IsErr()) {
                if (IsFatalForWholeBuild(table.Error())) {
                    return R::Err(std::move(table).Error());
                }
                feed.warnings.push_back("table " + entry.object_name + ": " +
                                         table.Error().ToString());
                entity.detail = CatalogDetail::None;
                read.failed = true;
            } else {
                auto info = std::move(table).Value();
                if (!info.failed_lookups.empty()) read.failed = true;
                if (info.unresolved_includes.empty() && info.unconfirmed_includes.empty() &&
                    info.unchecked_appends.empty()) {
                    read.edges_read.insert(entity.id.Value());
                } else {
                    entity.detail = CatalogDetail::FieldsMissing;
                }
                if (!options.resolve_ddic_types &&
                    !(info.unresolved_includes.empty() && info.unchecked_appends.empty())) {
                    // A consequence of the option, not of this table: say it once.
                    ++tables_not_expanded;
                    info.unresolved_includes.clear();
                    info.unchecked_appends.clear();
                }
                for (const auto& gap : DescribeTableGaps(info)) {
                    feed.warnings.push_back("table " + entry.object_name + ": " + gap);
                }
                // Dedup FK edges per table — several fields can reference
                // the same check table (e.g. multiple fields checked
                // against T000/mandant-style reference tables).
                std::set<std::string> fk_targets_this_table;
                for (const auto& tf : info.fields) {
                    CatalogField field(entity.id);
                    field.id = MakeFieldId(entity.id, tf.name);
                    field.name = tf.name;
                    field.description =
                        tf.description.empty() ? std::optional<std::string>{} : tf.description;
                    field.data_type = tf.type.empty() ? std::optional<std::string>{} : tf.type;
                    field.length = tf.length;
                    field.decimals = tf.decimals;
                    field.is_key = tf.key_field;
                    field.type_details_unknown =
                        !options.resolve_ddic_types ||
                        std::find(info.unresolved_types.begin(), info.unresolved_types.end(),
                                  ToUpperCopy(tf.type)) != info.unresolved_types.end();
                    field.fixed_values_unknown =
                        field.type_details_unknown || !info.unresolved_domains.empty();
                    if (!tf.fixed_values.empty()) {
                        field.fixed_values_json = FixedValuesToJson(tf.fixed_values).dump();
                    }
                    if (!tf.check_table.empty()) {
                        field.check_table = tf.check_table;
                        if (fk_targets_this_table.insert(tf.check_table).second) {
                            auto target_stub = MakeReference(
                                options.system_sid, CatalogDomain::Ddic, tf.check_table);
                            if (seen_ids.insert(target_stub.id.Value()).second) {
                                feed.entities.push_back(target_stub);
                            }
                            CatalogEdge fk_edge(entity.id, target_stub.id);
                            fk_edge.id = entity.id.Value() + "->" + target_stub.id.Value();
                            fk_edge.kind = "fk";
                            fk_edge.extracted_at = UtcTimestampNow();
                            feed.edges.push_back(std::move(fk_edge));
                        }
                    }
                    feed.fields.push_back(std::move(field));
                }
            }
        } else if (domain == CatalogDomain::Cds) {
            auto cds = GetCdsStructure(session, entry.object_name);
            if (cds.IsErr()) {
                if (IsFatalForWholeBuild(cds.Error())) {
                    return R::Err(std::move(cds).Error());
                }
                feed.warnings.push_back("cds " + entry.object_name + ": " +
                                         cds.Error().ToString());
                entity.detail = CatalogDetail::None;
                read.failed = true;
            } else {
                read.edges_read.insert(entity.id.Value());
                for (const auto& part : cds.Value().unparsed) {
                    feed.warnings.push_back("cds " + entry.object_name +
                                            ": not in the catalog: " + part);
                }
                if (!cds.Value().source_table.empty()) {
                    entity.source_table = cds.Value().source_table;
                }
                for (const auto& cf : cds.Value().fields) {
                    if (cf.is_association) continue;  // associations become edges, not fields
                    CatalogField field(entity.id);
                    field.id = MakeFieldId(entity.id, cf.name);
                    field.name = cf.name;
                    field.description = cf.description;
                    if (!cf.type.empty()) field.data_type = cf.type;
                    if (!cf.source_expression.empty()) {
                        field.source_expression = cf.source_expression;
                    }
                    if (!cf.annotations.empty()) {
                        nlohmann::json arr = cf.annotations;
                        field.annotations_json = arr.dump();
                    }
                    feed.fields.push_back(std::move(field));
                }

                // Associations become edges, not fields — see the `continue`
                // above. A target outside this build's scope gets a stub
                // entity, matching the convention used everywhere else in
                // this file (RFC parameters, DDIC foreign keys, BW dataflow).
                for (const auto& assoc : cds.Value().associations) {
                    if (assoc.target.empty()) continue;
                    auto target_stub =
                        MakeReference(options.system_sid, CatalogDomain::Cds, assoc.target);
                    if (seen_ids.insert(target_stub.id.Value()).second) {
                        feed.entities.push_back(target_stub);
                    }
                    CatalogEdge assoc_edge(entity.id, target_stub.id);
                    assoc_edge.id = entity.id.Value() + "->" + target_stub.id.Value() + "#" +
                                    assoc.alias;
                    assoc_edge.kind = "association";
                    assoc_edge.extracted_at = UtcTimestampNow();
                    nlohmann::json detail;
                    detail["cardinality"] = assoc.cardinality;
                    detail["on_condition"] = assoc.on_condition;
                    detail["is_composition"] = assoc.is_composition;
                    assoc_edge.detail_json = detail.dump();
                    feed.edges.push_back(std::move(assoc_edge));
                }
            }
        } else if (entry.object_type == "FUGR/F") {
            auto build_result = BuildFunctionModuleEntities(
                session, entry.object_name,
                entry.package_name.empty() ? package : entry.package_name, options, feed,
                seen_ids, read, no_source);
            if (build_result.IsErr()) {
                return R::Err(std::move(build_result).Error());
            }
        }

        feed.entities.push_back(std::move(entity));
    }

    if (tables_not_expanded > 0) {
        feed.warnings.push_back(
            "package " + package + ": " + std::to_string(tables_not_expanded) +
            " table(s)/structure(s) have includes or may have append structures whose fields "
            "are not in the catalog; build with --resolve-ddic-types to read them");
    }
    if (!no_source.empty()) {
        std::string types;
        for (const auto& [type, count] : no_source) {
            types += (types.empty() ? "" : ", ") + type + " (" + std::to_string(count) + ")";
        }
        feed.warnings.push_back("package " + package + ": SAP serves no source text for " + types);
    }
    return R::Ok(std::move(read));
}

// Counts the entities that are flagged as not completely understood.
void NoteUnknownParts(const CatalogEntity& entity, CatalogFeed& feed) {
    if (!entity.bw.has_value()) return;
    for (const auto& row : entity.bw->rows) {
        if (row.table != "bw_unknown_parts") continue;
        feed.unknown_parts_by_type[entity.object_type].insert(entity.id.Value());
        return;
    }
}

// Whether the export read what the object is made of, not only that it exists.
bool HasStructuredDefinition(const BwExportedObject& obj) {
    const auto& d = obj.detail;
    return d.chain || d.iobj || d.adso || d.hcpr || d.provider || d.query || d.trfn || d.dtp || d.rsds ||
           !obj.iobj_refs.empty();
}

Result<CatalogScopeRead, Error> BuildBwScope(IAdtSession& session,
                                              const std::string& infoarea,
                                              const CatalogBuildOptions& options,
                                              CatalogFeed& feed,
                                              std::set<std::string>& seen_ids,
                                              CatalogBwCache* cache) {
    using R = Result<CatalogScopeRead, Error>;
    CatalogScopeRead read;
    CatalogBwCache own_cache;
    if (cache == nullptr) cache = &own_cache;
    BwExportOptions bw_options;
    bw_options.include_iobj_details = options.iobj_details;
    bw_options.include_routine_source =
        options.with_routine_source || options.include_raw_source;
    bw_options.iobj_cache = &cache->iobjects;
    bw_options.infoarea_name = infoarea;
    bw_options.max_depth = options.max_depth;
    bw_options.include_lineage = true;
    bw_options.include_process_chains = true;
    bw_options.known_chains = options.known_chains;
    bw_options.on_object = options.on_object;

    auto exported = BwExportInfoarea(session, bw_options);
    if (exported.IsErr()) {
        if (IsFatalForWholeBuild(exported.Error())) {
            return R::Err(std::move(exported).Error());
        }
        auto error = exported.Error();
        // A 404 that is neither an inactive service (an ICF error page) nor a
        // route this release lacks: the infoarea is not there.
        if (error.http_status == 404 && !error.html_page &&
            error.not_found != NotFoundKind::RouteMissing) {
            read.missing = true;
            error.hint.reset();
            feed.warnings.push_back("infoarea " + infoarea +
                                    " does not exist in SAP; check the name (" +
                                    error.ToString() + ")");
            return R::Ok(std::move(read));
        }
        feed.warnings.push_back("infoarea " + infoarea + ": " + error.ToString());
        read.failed = true;
        return R::Ok(std::move(read));
    }
    read.listed_nothing = exported.Value().root_empty;
    read.unread = exported.Value().iobj_unread;
    read.code_unread = exported.Value().code_unread;
    read.failed = !exported.Value().incomplete_lists.empty() ||
                  exported.Value().iobj_read_failed;
    if (const auto& error = exported.Value().chains_error) {
        // A system without the data preview (404) says so in a warning, as it does
        // for the details of transformations: nothing here is missing by accident.
        if (bw_tables::IsTransient(*error)) {
            read.failed = true;
        } else if (error->http_status != 404) {
            read.details_unread = true;
        }
    }
    read.details_unread = read.details_unread || exported.Value().details_unread;
    read.chains_read = !exported.Value().chains_error.has_value();
    if (exported.Value().incomplete_lists.empty() && exported.Value().cut_areas.empty()) {
        read.listed.insert(infoarea);
    }

    // Name -> object_type index over every object the export walked
    // (including provider objects the xref/orphan-elem edge collectors
    // added), so dataflow_edges below (which reference endpoints by name)
    // can be resolved to the SAME entity IDs the per-object loop creates —
    // not a separate derivation that would silently diverge.
    std::map<std::string, std::string> name_to_type;
    for (const auto& obj : exported.Value().objects) {
        name_to_type.emplace(obj.name, obj.type);  // first wins
    }
    catalog_bw::Context context{options.system_sid, exported.Value(), name_to_type,
                                options.include_raw_source, UtcTimestampNow()};
    catalog_bw::AddIndexes(context);

    for (const auto& obj : exported.Value().objects) {
        auto entity = MakeEntity(options.system_sid, CatalogDomain::Bw, obj.type, obj.name,
                                  obj.description, infoarea);
        if (!obj.subtype.empty()) entity.object_subtype = obj.subtype;
        if (!obj.package_name.empty()) entity.abap_package = obj.package_name;
        switch (obj.definition) {
            case BwDefinition::Read:
                break;
            case BwDefinition::Failed:
                entity.detail = CatalogDetail::None;
                read.failed = true;
                break;
            case BwDefinition::Refused:
                entity.detail = CatalogDetail::None;
                break;
            case BwDefinition::Mentioned:
                // With a reason why there are none, the entity is written.
                entity.detail = obj.details_unavailable.empty()
                                    ? CatalogDetail::Reference
                                    : CatalogDetail::FieldsMissing;
                entity.package_or_infoarea.reset();
                break;
        }
        if (obj.dataflow_read) read.edges_read.insert(entity.id.Value());
        if (obj.type == "DTPA" && obj.definition == BwDefinition::Read && !obj.dataflow_read &&
            !obj.dataflow_refused) {
            read.failed = true;
        }
        if (seen_ids.count(entity.id.Value()) != 0) {
            continue;  // already read via another infoarea in this build
        }
        if (entity.detail == CatalogDetail::Full) seen_ids.insert(entity.id.Value());

        catalog_bw::MapObject(context, obj, entity, feed);
        if (obj.definition == BwDefinition::Read) {
            // Only a definition that was mapped says which edges it has now.
            if (HasStructuredDefinition(obj)) {
                read.edges_read.insert(DefinitionOwnerId(entity.id));
            }
            // Its text may be what SAP does not let be read: a stored name stays.
            if ((obj.detail.trfn && !obj.detail.trfn->unread.empty()) ||
                (obj.detail.dtp && !obj.detail.dtp->unread.empty())) {
                entity.detail = CatalogDetail::FieldsMissing;
            }
            // Listed without reading what it is made of: stored details stay.
            if (obj.type == "IOBJ" && !options.iobj_details) {
                entity.detail = CatalogDetail::FieldsMissing;
            }
        }

        if (obj.lineage.has_value()) {
            auto conversion = ConvertBwLineageGraph(options.system_sid, *obj.lineage, seen_ids);
            for (auto& stub : conversion.stub_entities) feed.entities.push_back(std::move(stub));
            for (const auto& node : obj.lineage->nodes) {
                if (!obj.dataflow_read || node.role != "transformation") continue;
                read.edges_read.insert(DeriveEntityId(options.system_sid, CatalogDomain::Bw,
                                                      node.type, node.name).Value());
            }
            for (auto& edge : conversion.edges) {
                feed.edges.push_back(std::move(edge));
            }
        }

        NoteUnknownParts(entity, feed);
        feed.entities.push_back(std::move(entity));
    }

    // InfoObjects the objects refer to. No scope listed them, so no sync of
    // this infoarea removes them.
    for (const auto& [name, iobj] : exported.Value().iobjects) {
        auto entity = MakeEntity(options.system_sid, CatalogDomain::Bw, "IOBJ", name,
                                  iobj.description, std::nullopt);
        if (name_to_type.count(name) != 0 || seen_ids.count(entity.id.Value()) != 0 ||
            !cache->emitted.insert(entity.id.Value()).second) {
            continue;
        }
        entity.object_subtype = iobj.iobj_type;
        if (!iobj.package_name.empty()) entity.abap_package = iobj.package_name;
        // Understood in part it is the definition; not recognised, it is none.
        if (!iobj.warnings.empty() && !BwInfoObjectRecognised(iobj)) {
            entity.detail = CatalogDetail::None;
            read.failed = true;
        } else {
            catalog_bw::MapReferencedInfoObject(context, iobj, entity, feed);
            read.edges_read.insert(DefinitionOwnerId(entity.id));
        }
        NoteUnknownParts(entity, feed);
        feed.entities.push_back(std::move(entity));
    }

    // InfoProvider<->Query relationships (from xref lookups and orphan-ELEM
    // recovery) — the only edge source when the scope has no DTPA objects
    // at all, which is the common case for a plain "give me this InfoArea"
    // build. Endpoints not walked as part of this infoarea (a provider or
    // query outside the requested scope) get a stub entity, matching the
    // dangling-edge convention used for RFC function-module parameters —
    // ReconcileStubEdges (run once at the end of the whole CatalogBuild)
    // resolves it onto a real entity if one turns up elsewhere in the same
    // build.
    for (const auto& dfe : exported.Value().dataflow_edges) {
        // Node ids of a DTP's lineage graph, converted above with their types.
        if (dfe.from.rfind("obj:", 0) == 0 || dfe.from.rfind("field:", 0) == 0) continue;
        // An edge may say the types: a DataSource and a provider can share a name.
        const auto type_of = [&](const std::string& attribute, const std::string& name) {
            const auto said = dfe.attributes.find(attribute);
            if (said != dfe.attributes.end()) return said->second;
            const auto known = name_to_type.find(name);
            return known != name_to_type.end() ? known->second : std::string("unknown");
        };
        const auto from_type = type_of("from_type", dfe.from);
        const auto to_type = type_of("to_type", dfe.to);
        auto from_id = DeriveEntityId(options.system_sid, CatalogDomain::Bw, from_type, dfe.from);
        auto to_id = DeriveEntityId(options.system_sid, CatalogDomain::Bw, to_type, dfe.to);

        if (from_type == "unknown") {
            feed.entities.push_back(
                MakeReference(options.system_sid, CatalogDomain::Bw, dfe.from));
        }
        if (to_type == "unknown") {
            feed.entities.push_back(MakeReference(options.system_sid, CatalogDomain::Bw, dfe.to));
        }

        CatalogEdge edge(from_id, to_id);
        edge.id = from_id.Value() + "->" + to_id.Value();
        edge.kind = dfe.type.empty() ? "uses" : dfe.type;
        // A query names its provider; the users of a provider are its own list;
        // the two sides of a data flow belong to the transformation or DTP.
        const bool into_flow = dfe.type == "lineage" && (to_type == "TRFN" || to_type == "DTPA");
        edge.owner_id = (dfe.type == "elem-provider" || into_flow ? to_id : from_id).Value();
        edge.extracted_at = UtcTimestampNow();
        feed.edges.push_back(std::move(edge));
    }

    for (const auto& warning : exported.Value().warnings) {
        feed.warnings.push_back("infoarea " + infoarea + ": " + warning);
    }

    return R::Ok(std::move(read));
}

// Rewrites "uses" edges pointing at a stub entity (domain=Ddic,
// object_type="unknown" — created when a function-module parameter's
// referenced type couldn't be disambiguated from source text alone, see
// BuildFunctionModuleEntities) onto a real entity discovered elsewhere in
// this same build, when one with a matching technical_name exists. Without
// this, a table genuinely referenced by an RFC parameter still shows zero
// where-used/lineage on its own real entity page — the edge exists, but
// points at a same-named duplicate the user never navigates to.
//
// Matches by uppercased technical_name only — a real object_type-aware
// disambiguation would need an extra ADT round-trip per parameter (the
// same cost tradeoff already noted in BuildFunctionModuleEntities), so a
// genuine cross-domain name collision (rare) could reconcile onto the
// wrong entity. First real match wins. Scoped to a single CatalogBuild()
// call — a stub created by one build and a real entity added by a later,
// separate build are not reconciled (would need a store-level pass).
void ReconcileStubEdges(CatalogFeed& feed) {
    std::map<std::string, std::string> real_id_by_name;  // upper(name) -> real entity id
    std::map<std::string, std::string> stub_name_by_id;  // stub entity id -> upper(name)
    for (const auto& e : feed.entities) {
        if (e.object_type == "unknown") {
            stub_name_by_id[e.id.Value()] = ToUpperCopy(e.technical_name);
        } else if (!e.technical_name.empty()) {
            real_id_by_name.emplace(ToUpperCopy(e.technical_name), e.id.Value());
        }
    }
    if (real_id_by_name.empty() || stub_name_by_id.empty()) return;

    std::set<std::string> still_referenced_stubs;
    for (auto& edge : feed.edges) {
        // A part provider of unknown type is where its edge starts.
        if (stub_name_by_id.count(edge.from_id.Value()) != 0) {
            still_referenced_stubs.insert(edge.from_id.Value());
        }
        auto stub_it = stub_name_by_id.find(edge.to_id.Value());
        if (stub_it == stub_name_by_id.end()) continue;  // not targeting a stub

        auto real_it = real_id_by_name.find(stub_it->second);
        if (real_it == real_id_by_name.end()) {
            still_referenced_stubs.insert(edge.to_id.Value());
            continue;
        }
        auto real_id = EntityId::Create(real_it->second);
        if (real_id.IsErr()) continue;  // malformed id — leave the edge as-is
        edge.to_id = real_id.Value();
        const auto kind = edge.id.find('#');  // "from->to#kind#..."
        edge.id = edge.from_id.Value() + "->" + edge.to_id.Value() +
                  (kind == std::string::npos ? std::string() : edge.id.substr(kind));
    }

    // Drop stub entities no edge points at anymore (either reconciled away,
    // or never referenced in the first place shouldn't happen, but is safe
    // to sweep here too).
    feed.entities.erase(
        std::remove_if(feed.entities.begin(), feed.entities.end(),
                        [&](const CatalogEntity& e) {
                            return e.object_type == "unknown" &&
                                   still_referenced_stubs.find(e.id.Value()) ==
                                       still_referenced_stubs.end();
                        }),
        feed.entities.end());
}

void RemoveDuplicates(CatalogFeed& feed) {
    std::vector<CatalogEntity> entities;
    std::map<std::string, std::size_t> index;
    for (auto& entity : feed.entities) {
        const auto [known, is_new] = index.emplace(entity.id.Value(), entities.size());
        if (is_new) {
            entities.push_back(std::move(entity));
        } else if (entity.detail < entities[known->second].detail ||  // best first
                   (entity.detail == entities[known->second].detail &&
                    !entities[known->second].package_or_infoarea &&
                    entity.package_or_infoarea)) {
            entities[known->second] = std::move(entity);
        }
    }
    feed.entities = std::move(entities);
    feed.edges = UniqueEdges(std::move(feed.edges));
}

std::vector<std::string> UnknownPartsWarnings(
    const std::map<std::string, std::set<std::string>>& by_type) {
    std::vector<std::string> warnings;
    for (const auto& [type, ids] : by_type) {
        warnings.push_back(std::to_string(ids.size()) + " " + type +
                           " objects have parts this erpl-adt does not know; update erpl-adt");
    }
    return warnings;
}

Result<CatalogFeed, Error> CatalogBuild(IAdtSession& session, const CatalogBuildOptions& options) {
    CatalogFeed feed;
    feed.system_sid = options.system_sid;
    feed.built_at = UtcTimestampNow();

    std::set<std::string> seen_ids;
    for (const auto& package : options.packages) {
        auto result = BuildAbapDdicCdsScope(session, package, options, feed, seen_ids);
        if (result.IsErr()) {
            return Result<CatalogFeed, Error>::Err(std::move(result).Error());
        }
    }
    CatalogBwCache bw_cache;
    for (const auto& infoarea : options.infoareas) {
        auto result = BuildBwScope(session, infoarea, options, feed, seen_ids, &bw_cache);
        if (result.IsErr()) {
            return Result<CatalogFeed, Error>::Err(std::move(result).Error());
        }
    }

    RemoveDuplicates(feed);
    ReconcileStubEdges(feed);
    for (auto& warning : UnknownPartsWarnings(feed.unknown_parts_by_type)) {
        feed.warnings.push_back(std::move(warning));
    }

    // Deterministic ordering (NFR-2): stable across runs on unchanged data.
    std::sort(feed.entities.begin(), feed.entities.end(),
              [](const CatalogEntity& a, const CatalogEntity& b) {
                  return a.id.Value() < b.id.Value();
              });
    std::sort(feed.fields.begin(), feed.fields.end(),
              [](const CatalogField& a, const CatalogField& b) {
                  if (a.entity_id.Value() != b.entity_id.Value()) {
                      return a.entity_id.Value() < b.entity_id.Value();
                  }
                  return a.name < b.name;
              });

    return Result<CatalogFeed, Error>::Ok(std::move(feed));
}

} // namespace erpl_adt
