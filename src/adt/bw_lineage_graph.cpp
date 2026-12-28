#include <erpl_adt/adt/bw_lineage_graph.hpp>

#include "bw_tables.hpp"
#include "bw_field_pairs.hpp"

#include <erpl_adt/core/url.hpp>
#include <erpl_adt/adt/bw_object_path.hpp>
#include <erpl_adt/adt/bw_lineage.hpp>
#include <erpl_adt/adt/bw_rsds.hpp>
#include <erpl_adt/adt/bw_xref.hpp>

#include <optional>
#include <set>
#include <string>
#include <vector>

namespace erpl_adt {

namespace {

std::string ObjectNodeId(const std::string& type, const std::string& name) {
    return "obj:" + type + ":" + name;
}

std::string FieldNodeId(const std::string& object_type, const std::string& object_name,
                        const std::string& field_name) {
    return "field:" + object_type + ":" + object_name + ":" + field_name;
}

void AddNode(BwLineageGraph& graph, std::set<std::string>& seen,
             BwLineageNode node) {
    if (node.id.empty() || seen.count(node.id) > 0) {
        return;
    }
    seen.insert(node.id);
    graph.nodes.push_back(std::move(node));
}

void AddEdge(BwLineageGraph& graph, std::set<std::string>& seen,
             BwLineageEdge edge) {
    if (edge.id.empty() || seen.count(edge.id) > 0) {
        return;
    }
    seen.insert(edge.id);
    graph.edges.push_back(std::move(edge));
}

void AddWarnings(BwLineageGraph& graph, const std::vector<std::string>& warnings) {
    graph.warnings.insert(graph.warnings.end(), warnings.begin(), warnings.end());
}

bool ConnectsDtpObjects(const BwTransformationDetail& trfn, const BwDtpDetail& dtp) {
    // A DataSource may be followed by its source system ("ZSALES   ERPCLNT100").
    const auto source = trfn.source_name.substr(0, trfn.source_name.find(' '));
    const auto same = [](const std::string& a, const std::string& b) {
        return a.empty() || b.empty() || a == b;
    };
    return source == dtp.source_name && trfn.target_name == dtp.target_name &&
           same(trfn.source_type, dtp.source_type) && same(trfn.target_type, dtp.target_type);
}

std::optional<BwTransformationDetail> ReadTransformation(IAdtSession& session,
                                                         const std::string& name,
                                                         const std::string& version,
                                                         BwLineageGraph& graph) {
    const auto endpoint = BwObjectPath("TRFN", name, version);
    auto result = BwReadTransformation(session, name, version);
    graph.provenance.push_back(
        {"BwReadTransformation", endpoint, result.IsOk() ? "ok" : "partial"});
    if (result.IsErr()) {
        graph.warnings.push_back("TRFN " + name +
            " could not be read, the field lineage is partial: " + result.Error().message);
        (bw_tables::IsRefused(result.Error()) ? graph.transformation_refused
                                              : graph.transformation_read_failed) = true;
        return std::nullopt;
    }
    return std::move(result).Value();
}

// The transformation between the DTP's source and target: the one the caller
// named, or the single one in the target's where-used list that starts at the
// DTP's source. A target usually has one transformation per source, so taking
// any of them would show the lineage of another source.
//
// The where-used list, not bwsearch with dependsOnObjectName: the backend
// evaluates that parameter for HANA objects only (CL_RSO_RES_IS_BWSEARCH) and
// otherwise returns every transformation of the system.
std::optional<BwTransformationDetail> ResolveTransformation(
    IAdtSession& session, const BwLineageGraphOptions& options,
    const BwDtpDetail& dtp, BwLineageGraph& graph) {
    if (options.trfn_name.has_value() && !options.trfn_name->empty()) {
        auto trfn = ReadTransformation(session, *options.trfn_name, options.version, graph);
        if (trfn.has_value() && !ConnectsDtpObjects(*trfn, dtp)) {
            graph.warnings.push_back(
                "TRFN " + trfn->name + " goes from " + trfn->source_type + " " +
                trfn->source_name + " to " + trfn->target_type + " " + trfn->target_name +
                ", not from the DTP's source to its target");
        }
        return trfn;
    }
    if (dtp.target_name.empty() || dtp.target_type.empty()) {
        return std::nullopt;  // already reported by the DTP reader
    }

    BwXrefOptions where_used;
    where_used.object_type = dtp.target_type;
    where_used.object_name = dtp.target_name;
    where_used.associated_object_type = "TRFN";
    const auto endpoint = "/sap/bw/modeling/repo/is/xref?objectType=" +
                          UrlEncode(dtp.target_type) + "&objectName=" + UrlEncode(dtp.target_name) + "&associatedObjectType=TRFN";
    auto entries = BwGetXrefsDetailed(session, where_used);
    graph.provenance.push_back({"BwGetXrefs", endpoint, entries.IsOk() ? "ok" : "partial"});
    if (entries.IsErr()) {
        graph.warnings.push_back(
            "The transformations of " + dtp.target_type + " " + dtp.target_name +
            " could not be listed, the field lineage is missing: " + entries.Error().message);
        graph.transformation_read_failed = true;
        return std::nullopt;
    }
    if (entries.Value().feed_incomplete) {
        graph.warnings.push_back("SAP cut the list of transformations of " + dtp.target_type +
            " " + dtp.target_name + "; the one of this DTP may be missing or not the only one");
        graph.transformation_read_failed = true;
    }

    std::vector<BwTransformationDetail> matches;
    for (const auto& entry : entries.Value().entries) {
        if (entry.type != "TRFN") continue;
        auto trfn = ReadTransformation(session, entry.name, options.version, graph);
        if (trfn.has_value() && ConnectsDtpObjects(*trfn, dtp)) {
            matches.push_back(std::move(*trfn));
        }
    }
    if (matches.empty()) {
        graph.warnings.push_back(
            "No transformation connects " + dtp.source_type + " " + dtp.source_name +
            " with " + dtp.target_type + " " + dtp.target_name +
            "; the field lineage is missing (the DTP may run through an InfoSource)");
        return std::nullopt;
    }
    if (matches.size() > 1) {
        std::string names;
        for (const auto& match : matches) {
            names += (names.empty() ? "" : ", ") + match.name;
        }
        graph.warnings.push_back(
            "Several transformations connect the DTP's source and target, the field "
            "lineage is missing. Name one of them: " + names);
        return std::nullopt;
    }
    return std::move(matches.front());
}

}  // namespace

Result<BwLineageGraph, Error> BwBuildLineageGraph(
    IAdtSession& session,
    const BwLineageGraphOptions& options) {
    if (options.dtp_name.empty()) {
        return Result<BwLineageGraph, Error>::Err(Error{
            "BwBuildLineageGraph",
            "",
            std::nullopt,
            "dtp_name must not be empty",
            std::nullopt,
            ErrorCategory::Validation});
    }

    BwLineageGraph graph;
    graph.root_name = options.dtp_name;

    std::set<std::string> node_ids;
    std::set<std::string> edge_ids;

    auto dtp_result = BwReadDtpDetail(session, options.dtp_name, options.version);
    if (dtp_result.IsErr()) {
        return Result<BwLineageGraph, Error>::Err(std::move(dtp_result).Error());
    }
    graph.provenance.push_back(
        {"BwReadDtpDetail",
         BwObjectPath("DTPA", options.dtp_name, options.version),
         "ok"});
    const auto& dtp = dtp_result.Value();
    AddWarnings(graph, dtp.warnings);

    const auto dtp_node_id = ObjectNodeId("DTPA", dtp.name);
    AddNode(graph, node_ids, BwLineageNode{
                             dtp_node_id,
                             "DTPA",
                             dtp.name,
                             "dtp",
                             "",
                             options.version,
                             {{"description", dtp.description}}});

    const auto src_node_id = ObjectNodeId(dtp.source_type, dtp.source_name);
    AddNode(graph, node_ids, BwLineageNode{
                             src_node_id,
                             dtp.source_type,
                             dtp.source_name,
                             "source_object",
                             "",
                             options.version,
                             {{"source_system", dtp.source_system}}});

    const auto tgt_node_id = ObjectNodeId(dtp.target_type, dtp.target_name);
    AddNode(graph, node_ids, BwLineageNode{
                             tgt_node_id,
                             dtp.target_type,
                             dtp.target_name,
                             "target_object",
                             "",
                             options.version,
                             {}});

    AddEdge(graph, edge_ids, BwLineageEdge{
                             "edge:dtp_source",
                             src_node_id,
                             dtp_node_id,
                             "dtp_source",
                             {}});
    AddEdge(graph, edge_ids, BwLineageEdge{
                             "edge:dtp_target",
                             dtp_node_id,
                             tgt_node_id,
                             "dtp_target",
                             {}});

    std::set<std::string> rsds_field_names;
    if (dtp.source_type == "RSDS" && !dtp.source_name.empty() &&
        !dtp.source_system.empty()) {
        auto rsds_result = BwReadRsdsDetail(session, dtp.source_name,
                                            dtp.source_system, options.version);
        if (rsds_result.IsErr()) {
            graph.warnings.push_back(
                "RSDS read failed; source field-level lineage is partial: " +
                rsds_result.Error().message);
            graph.provenance.push_back(
                {"BwReadRsdsDetail",
                 BwObjectPath("RSDS", dtp.source_name, options.version, dtp.source_system),
                 "partial"});
        } else {
            graph.provenance.push_back(
                {"BwReadRsdsDetail",
                 BwObjectPath("RSDS", dtp.source_name, options.version, dtp.source_system),
                 "ok"});
            AddWarnings(graph, rsds_result.Value().warnings);
            for (const auto& f : rsds_result.Value().fields) {
                const auto id = FieldNodeId("RSDS", dtp.source_name, f.name);
                AddNode(graph, node_ids, BwLineageNode{
                                         id,
                                         "RSDS_FIELD",
                                         f.name,
                                         "rsds_field",
                                         "",
                                         options.version,
                                         {{"data_type", f.data_type},
                                          {"key", f.key ? "true" : "false"},
                                          {"segment_id", f.segment_id}}});
                rsds_field_names.insert(f.name);
                AddEdge(graph, edge_ids, BwLineageEdge{
                                         "edge:rsds_field:" + f.name,
                                         src_node_id,
                                         id,
                                         "contains_field",
                                         {}});
            }
        }
    }

    if (const auto resolved = ResolveTransformation(session, options, dtp, graph)) {
        const auto& trfn = *resolved;
        AddWarnings(graph, trfn.warnings);
        const auto trfn_node_id = ObjectNodeId("TRFN", trfn.name);
        AddNode(graph, node_ids, BwLineageNode{
                                 trfn_node_id,
                                 "TRFN",
                                 trfn.name,
                                 "transformation",
                                 "",
                                 options.version,
                                 {{"description", trfn.description}}});

        AddEdge(graph, edge_ids, BwLineageEdge{
                                 "edge:trfn_source",
                                 src_node_id,
                                 trfn_node_id,
                                 "trfn_source",
                                 {}});
        AddEdge(graph, edge_ids, BwLineageEdge{
                                 "edge:trfn_target",
                                 trfn_node_id,
                                 tgt_node_id,
                                 "trfn_target",
                                 {}});

        for (const auto& field : trfn.source_fields) {
            const auto id = FieldNodeId(trfn.source_type, trfn.source_name, field.name);
            AddNode(graph, node_ids, BwLineageNode{
                                     id,
                                     trfn.source_type + "_FIELD",
                                     field.name,
                                     "source_field",
                                     "",
                                     options.version,
                                     {{"field_type", field.type},
                                      {"aggregation", field.aggregation},
                                      {"key", field.key ? "true" : "false"}}});
            if (trfn.source_type == "RSDS" &&
                rsds_field_names.count(field.name) > 0) {
                const auto rsds_field_id = FieldNodeId("RSDS", trfn.source_name, field.name);
                AddEdge(graph, edge_ids, BwLineageEdge{
                                         "edge:rsds_to_trfn_src:" + field.name,
                                         rsds_field_id,
                                         id,
                                         "field_origin",
                                         {}});
            }
        }
        for (const auto& field : trfn.target_fields) {
            const auto id = FieldNodeId(trfn.target_type, trfn.target_name, field.name);
            AddNode(graph, node_ids, BwLineageNode{
                                     id,
                                     trfn.target_type + "_FIELD",
                                     field.name,
                                     "target_field",
                                     "",
                                     options.version,
                                     {{"field_type", field.type},
                                      {"aggregation", field.aggregation},
                                      {"key", field.key ? "true" : "false"}}});
        }

        BwFieldRoles source_roles;
        BwFieldRoles target_roles;
        for (const auto& f : trfn.source_fields) source_roles.Learn(f.name, f.element);
        for (const auto& f : trfn.target_fields) target_roles.Learn(f.name, f.element);
        int mapping_idx = 0;
        for (const auto& rule : trfn.rules) {
            std::vector<std::string> source_fields = rule.source_fields;
            std::vector<std::string> target_fields = rule.target_fields;
            if (source_fields.empty() && !rule.source_field.empty()) {
                source_fields.push_back(rule.source_field);
            }
            if (target_fields.empty() && !rule.target_field.empty()) {
                target_fields.push_back(rule.target_field);
            }
            if (target_fields.empty()) {
                continue;
            }
            if (source_fields.empty()) {
                for (const auto& target_field : target_fields) {
                    ++mapping_idx;
                    const auto tgt_field_id =
                        FieldNodeId(trfn.target_type, trfn.target_name, target_field);
                    AddEdge(graph, edge_ids, BwLineageEdge{
                                             "edge:field_derivation:" + std::to_string(mapping_idx),
                                             trfn_node_id,
                                             tgt_field_id,
                                             "field_derivation",
                                             {{"rule_type", rule.rule_type},
                                              {"formula", rule.formula},
                                              {"constant", rule.constant}}});
                }
                continue;
            }
            for (const auto& pair : PairRuleFields(rule, source_roles, target_roles)) {
                ++mapping_idx;
                BwLineageEdge edge{"edge:field_mapping:" + std::to_string(mapping_idx),
                                   FieldNodeId(trfn.source_type, trfn.source_name, pair.from),
                                   FieldNodeId(trfn.target_type, trfn.target_name, pair.to),
                                   "field_mapping",
                                   {{"rule_type", rule.rule_type},
                                    {"formula", rule.formula},
                                    {"constant", rule.constant}}};
                if (pair.unit) edge.attributes["role"] = "unit";
                AddEdge(graph, edge_ids, std::move(edge));
            }
        }
    }

    if (options.include_xref && !dtp.target_type.empty() && !dtp.target_name.empty()) {
        BwXrefOptions xref;
        xref.object_type = dtp.target_type;
        xref.object_name = dtp.target_name;
        xref.object_version = "A";
        xref.max_results = options.max_xref;
        auto xref_result = BwGetXrefsDetailed(session, xref);
        if (xref_result.IsErr()) {
            graph.warnings.push_back(
                "XREF read failed; graph excludes downstream references: " +
                xref_result.Error().message);
            ++graph.downstream_warnings;
            graph.provenance.push_back(
                {"BwGetXrefs",
                 "/sap/bw/modeling/repo/is/xref",
                 "partial"});
        } else {
            graph.provenance.push_back(
                {"BwGetXrefs",
                 "/sap/bw/modeling/repo/is/xref",
                 "ok"});
            if (xref_result.Value().feed_incomplete) {
                graph.warnings.push_back("XREF list cut at " + std::to_string(options.max_xref) +
                                         " entries; there are more downstream references");
                ++graph.downstream_warnings;
            }
            int xref_idx = 0;
            for (const auto& item : xref_result.Value().entries) {
                const auto id = ObjectNodeId(item.type, item.name);
                AddNode(graph, node_ids, BwLineageNode{
                                         id,
                                         item.type,
                                         item.name,
                                         "xref_object",
                                         item.uri,
                                         item.version,
                                         {{"description", item.description}}});
                ++xref_idx;
                AddEdge(graph, edge_ids, BwLineageEdge{
                                         "edge:xref:" + std::to_string(xref_idx),
                                         tgt_node_id,
                                         id,
                                         "xref",
                                         {{"association_type", item.association_type},
                                          {"association_label", item.association_label}}});
            }
        }
    }

    return Result<BwLineageGraph, Error>::Ok(std::move(graph));
}

std::vector<std::string> UpstreamGaps(const BwLineageGraph& graph) {
    const auto count = graph.warnings.size() - std::min(graph.downstream_warnings,
                                                        graph.warnings.size());
    return {graph.warnings.begin(),
            graph.warnings.begin() + static_cast<std::ptrdiff_t>(count)};
}

}  // namespace erpl_adt
