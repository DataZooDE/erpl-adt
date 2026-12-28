#include <erpl_adt/mcp/tool_metadata.hpp>

#include <nlohmann/json.hpp>

namespace erpl_adt {

namespace {

using nlohmann::json;

// Small builders in the spirit of MakeSchema/StringProp on the input side, so
// a schema below reads as a shape rather than as punctuation.
json Str(const std::string& description) {
    return {{"type", "string"}, {"description", description}};
}
json Int(const std::string& description) {
    return {{"type", "integer"}, {"description", description}};
}
json Num(const std::string& description) {
    return {{"type", "number"}, {"description", description}};
}
json Bool(const std::string& description) {
    return {{"type", "boolean"}, {"description", description}};
}
json Obj(json properties, json required = json::array()) {
    return {{"type", "object"},
            {"properties", std::move(properties)},
            {"required", std::move(required)}};
}
json ArrayOf(json items, const std::string& description) {
    return {{"type", "array"},
            {"description", description},
            {"items", std::move(items)}};
}

// -- adt_run_tests ----------------------------------------------------------
// The feedback loop an agent runs after every edit: it has to branch on
// whether anything failed and read the assertion out of the alert.
json RunTestsSchema() {
    const json alert = Obj({{"kind", Str("Alert kind, e.g. failedAssertion")},
                            {"severity", Str("Alert severity")},
                            {"title", Str("Short assertion message")},
                            {"detail", Str("Full assertion detail")}});
    const json method = Obj({{"name", Str("Test method name")},
                             {"execution_time_ms", Int("Runtime in milliseconds")},
                             {"passed", Bool("True when the method raised no alert")},
                             {"alerts", ArrayOf(alert, "Assertions that failed")}},
                            {"name", "passed"});
    const json test_class =
        Obj({{"name", Str("Test class name")},
             {"uri", Str("ADT URI of the test class")},
             {"skipped", Bool("True when the class ran no methods")},
             {"methods", ArrayOf(method, "Test methods in this class")},
             {"alerts", ArrayOf(alert, "Class-level alerts, e.g. a setup dump")}},
            {"name"});
    return Obj({{"total_methods", Int("Number of test methods executed")},
                {"total_failed", Int("Number of methods that failed")},
                {"total_skipped", Int("Number of methods skipped")},
                {"tests_run", Int("Test methods that were run")},
                {"all_passed", Bool("True when at least one test ran and nothing failed")},
                {"note", Str("Set when no test ran")},
                {"passed", Bool("The verdict: true when no test method, test class (class_setup, "
                                "class_teardown) or object failed (the CLI exits 7 otherwise)")},
                {"alerts", ArrayOf(alert, "Alerts of the run or an object, e.g. test code that "
                                          "does not compile; absent when there are none")},
                {"classes", ArrayOf(test_class, "Per-class results")}},
               {"total_methods", "total_failed", "all_passed", "passed", "classes"});
}

// -- adt_run_atc ------------------------------------------------------------
json RunAtcSchema() {
    const json finding = Obj({{"uri", Str("ADT URI the finding points at")},
                              {"message", Str("Finding message")},
                              {"priority", Int("ATC priority; 1 is most severe")},
                              {"check_title", Str("Name of the check that fired")},
                              {"message_title", Str("Short message title")}},
                             {"uri", "message", "priority"});
    return Obj({{"worklist_id", Str("ATC worklist this run created")},
                {"variant", Str("The check variant that ran")},
                {"error_count", Int("Findings of error severity")},
                {"warning_count", Int("Findings of warning severity")},
                {"passed", Bool("The verdict: false on a priority-1 finding (the CLI exits 8); also true "
                                "when checked_objects is 0 and nothing was checked")},
                {"findings", ArrayOf(finding, "All findings from the run")},
                {"checked_objects", Int("Objects ATC checked; 0 means nothing was checked, which "
                                        "is not a clean result")},
                {"warnings", ArrayOf(Str("Warning"), "Why the findings may be incomplete, e.g. "
                                                     "checks that could not run")}},
               {"error_count", "warning_count", "passed", "findings"});
}

// -- adt_check_syntax -------------------------------------------------------
// The text block contains the bare array; structuredContent wraps it because
// the MCP protocol revisions we serve require an object at its root.
json CheckSyntaxSchema() {
    const json message = Obj({{"type", Str("Message type, e.g. E for error")},
                              {"text", Str("Message text")},
                              {"uri", Str("ADT URI including the position")},
                              {"line", Int("1-based line number")},
                              {"offset", Int("Column offset within the line")}},
                             {"type", "text", "line"});
    return Obj({{"result", ArrayOf(message, "Syntax messages; empty when the object is clean")},
                {"passed", Bool("The verdict: false on a message of type E, A or X (the CLI "
                                "exits 8)")}},
               {"result", "passed"});
}

// -- adt_activate -----------------------------------------------------------
// After a multi-object activation the agent has to fix the right place:
// messages say which object, include and line (#90).
json ActivateSchema() {
    const json message =
        Obj({{"type", Str("Message type: E or A are errors, W and I are not")},
             {"text", Str("Message text")},
             {"description", Str("SAP's description of the place, free text")},
             {"object", Str("Object the message is about, e.g. ZCL_PRICING")},
             {"include", Str("Include: main, testclasses, definitions, implementations, ...")},
             {"uri", Str("ADT URI of the source the message points into")},
             {"line", Int("1-based line in that include")},
             {"column", Int("Column in that line")}},
            {"type", "text"});
    return Obj({{"activated", Int("Objects activated; 0 when there was nothing to activate or it failed")},
                {"failed", Int("Errors plus objects left inactive")},
                {"error_messages", ArrayOf(Str("Message text"), "The message texts, in order")},
                {"messages", ArrayOf(message, "The same messages with type and place")},
                {"passed", Bool("The verdict: false when activation failed (the CLI exits 5)")}},
               {"activated", "failed", "error_messages", "messages", "passed"});
}

// -- adt_publish_service / adt_unpublish_service ----------------------------
// SAP answers a refused job with HTTP 200; the agent branches on ok (#104).
json ServicePublishSchema() {
    return Obj({{"binding", Str("Service binding (service name) as sent")},
                {"service_version", Str("Service version, e.g. 0001")},
                {"odata", Str("OData version: v2 or v4")},
                {"action", Str("publish or unpublish")},
                {"severity", Str("SAP's SEVERITY, OK on success")},
                {"short_text", Str("SAP's SHORT_TEXT")},
                {"long_text", Str("SAP's LONG_TEXT, often empty")},
                {"ok", Bool("The verdict: true when severity is OK (the CLI exits 5 otherwise)")}},
               {"binding", "odata", "action", "severity", "ok"});
}

// -- adt_read_table ---------------------------------------------------------
json ReadTableSchema() {
    const json fixed_value = Obj({{"low", Str("Value, or the start of a range")},
                                  {"high", Str("End of the range, only for a range")},
                                  {"text", Str("Meaning of the value")}},
                                 {"low"});
    const json field =
        Obj({{"name", Str("Field name")},
             {"type", Str("Data element or built-in type")},
             {"description", Str("Field description")},
             {"key_field", Bool("True when the field is part of the primary key")},
             {"length", Int("Field length, when the type has one")},
             {"decimals", Int("Decimal places, for numeric types")},
             {"abap_type", Str("ABAP type category")},
             {"check_table", Str("Foreign-key check table, when one exists")},
             {"fixed_values", ArrayOf(fixed_value, "Values the domain allows, when it lists them")}},
            {"name", "type", "key_field"});
    return Obj({{"name", Str("Table or structure name")},
                {"description", Str("Table description")},
                {"delivery_class", Str("SAP delivery class, e.g. A; empty when not annotated")},
                {"resolved_via", Str("table_resource, or structure_resource for a structure "
                                     "and on releases without a tables resource")},
                {"fields", ArrayOf(field, "Fields in table order, includes expanded")},
                {"unresolved_includes",
                 ArrayOf(Str("Structure name"), "Includes whose fields are NOT listed")},
                {"unconfirmed_includes",
                 ArrayOf(Str("Structure name"), "Customer includes (CI_*) that were probably never "
                                                "created; SAP's answer does not prove it")},
                {"unchecked_appends",
                 ArrayOf(Str("Object name"), "Objects not checked for append structures, whose "
                                             "fields would be missing")},
                {"unparsed_statements",
                 ArrayOf(Str("DDL text"), "DDL not understood: fields may be missing")},
                {"unresolved_types",
                 ArrayOf(Str("Type name"), "Types without length and description")},
                {"unresolved_domains",
                 ArrayOf(Str("Domain name"), "Domains whose fixed_values were not read")}},
               {"name", "fields", "resolved_via"});
}

// -- catalog_search ---------------------------------------------------------
json CatalogEntitySchema(bool with_score) {
    json properties = {
        {"id", Str("Stable catalog entity id")},
        {"domain", Str("Catalog domain, e.g. abap or bw")},
        {"object_type", Str("Object type, e.g. ADSO")},
        {"object_subtype", Str("Object subtype, when the type has one")},
        {"technical_name", Str("Technical name in SAP")},
        {"display_name", Str("Human-readable name")},
        {"system_sid", Str("SAP system id the entity was read from")},
        {"package_or_infoarea", Str("ABAP package, or the InfoArea that was synced")},
        {"abap_package", Str("ABAP package of a BW object, when known")},
        {"biz_definition", Str("Curated business definition")},
        {"biz_owner", Str("Curated business owner")},
        {"biz_lob", Str("Curated line of business")},
        {"biz_confidentiality", Str("Curated confidentiality classification")},
        {"biz_curated_by", Str("Who last curated this entity")},
        {"biz_curated_at", Str("When it was last curated, ISO 8601")},
        {"extracted_at", Str("When it was last extracted from SAP, ISO 8601")},
        {"changed_by", Str("Who last changed it in SAP; search hits do not carry it")},
        {"changed_at", Str("Last change timestamp in SAP, ISO 8601")},
        {"source_table", Str("Source table the row came from")},
        {"curated", Bool("Whether a steward has curated this entity")},
    };
    if (with_score) {
        properties["score"] = Num("Relevance score for this hit; higher ranks first");
    }
    return Obj(std::move(properties), {"id", "technical_name"});
}

json CatalogSearchSchema() {
    return Obj(
        {{"hits", ArrayOf(CatalogEntitySchema(/*with_score=*/true), "Matching entities")},
         {"has_more", Bool("True when more results follow this page")},
         // Feed straight back as the `cursor` argument; null on the last page.
         {"next_cursor", {{"type", json::array({"integer", "null"})},
                          {"description", "Cursor for the next page, or null"}}}},
        {"hits", "has_more"});
}

// -- catalog edges ----------------------------------------------------------
// One edge as catalog_lineage and catalog_edges emit it; `extra` adds the
// fields only one of them has.
json CatalogEdgeSchema(json extra = json::object()) {
    json properties = {
        {"id", Str("Edge id")},
        {"from_id", Str("Source entity id")},
        {"to_id", Str("Target entity id")},
        {"kind", Str("Relationship kind")},
        {"resolution", Str("How the edge was resolved")},
        // Stored JSON, passed through: arrays or objects.
        {"field_mapping", {{"description", "Field-level mapping, when known"}}},
        {"detail", {{"description", "Kind-specific detail"}}},
    };
    for (const std::string side : {"from", "to"}) {
        const std::string end = side == "from" ? "source" : "target";
        for (const auto& [field, what] :
             {std::pair{"_technical_name", "Technical name"},
              std::pair{"_object_type", "Object type"},
              std::pair{"_display_name", "Display name"}}) {
            properties[side + field] = {
                {"type", json::array({"string", "null"})},
                {"description",
                 std::string(what) + " of the " + end + ", null when not in the catalog"}};
        }
    }
    properties.update(extra);
    return Obj(std::move(properties), {"from_id", "to_id", "kind"});
}

json CatalogLineageSchema() {
    const json edge =
        CatalogEdgeSchema({{"depth", Int("Hops from the start entity, 1 is a direct edge")},
                           {"label", Str("What the edge is, e.g. DTP load, union")}});
    return Obj({{"direction", Str("down or up, as walked")},
                {"chain", ArrayOf(edge, "Lineage edges of all branches, nearest first")},
                {"truncated", Bool("True when the flow goes on behind the last edges shown")},
                {"truncated_by", Str("max_depth or max_edges, when truncated")},
                {"has_more", Bool("True when the chain goes on in another page")},
                {"next_cursor", Int("cursor of the next page")},
                {"total_edges", Int("Edges of the whole chain, when paged")},
                {"note", Str("Why the chain is empty")}},
               {"direction", "chain", "truncated"});
}

json CatalogLineageDiagramSchema() {
    const json node = Obj({{"id", Str("Entity id, as in the data-node attribute of the SVG")},
                           {"technical_name", Str("Technical name, the id when not in the catalog")},
                           {"object_type", Str("Object type")},
                           {"subtype", Str("BW query elements: REP, VAR, CKF, RKF, FILT, STR")},
                           {"display_name", Str("Display name")},
                           {"depth", Int("Hops from the start entity, negative upstream")},
                           {"lane", Str("Source, Transformation, Storage, Virtual, Query or Other")}},
                          {"id", "technical_name", "depth", "lane"});
    const json edge = Obj({{"from_id", Str("Source entity id")},
                           {"to_id", Str("Target entity id")},
                           {"kind", Str("Relationship kind")},
                           {"label", Str("What the line says, e.g. DTP load, union")}},
                          {"from_id", "to_id", "kind"});
    return Obj({{"svg", {{"type", json::array({"string", "null"})},
                         {"description", "The diagram, null when renderer is none"}}},
                {"renderer", Str("anofox or none")},
                {"reason", Str("Why there is no picture, when renderer is none")},
                {"nodes", ArrayOf(node, "Entities of the diagram, by lane and depth")},
                {"edges", ArrayOf(edge, "Data flow edges between them")},
                {"truncated", Bool("True when the flow goes on behind what is shown")},
                {"omitted",
                 Obj({{"upstream", Int("Objects left out upstream")},
                      {"downstream", Int("Objects left out downstream")}},
                     {"upstream", "downstream"})}},
               {"svg", "renderer", "nodes", "edges", "truncated"});
}

json CatalogEdgesSchema() {
    return Obj(
        {{"edges", ArrayOf(CatalogEdgeSchema(
                                   {{"kinds", ArrayOf(Str("Relationship kind"),
                                                      "Every kind this row stands for")}}),
                               "Direct edges of the entity, by edge id")},
         {"has_more", Bool("True when more edges follow this page")},
         {"next_cursor", {{"type", json::array({"integer", "null"})},
                          {"description", "Cursor for the next page, or null"}}}},
        {"edges", "has_more"});
}

// -- abapgit_* ----------------------------------------------------------------
// The same report as `erpl-adt --json abapgit ...`. An agent branches on the
// top-level exit_code and on each object's action.
json AbapGitReportSchema() {
    const json strings = {{"type", "array"}, {"items", {{"type", "string"}}}};
    json parts = strings;
    parts["description"] = "Parts written (or that would be), e.g. DD01V, screen 0100, CUA";
    json notes = strings;
    notes["description"] = "Non-fatal annotations";
    const json object =
        Obj({{"type", Str("abapGit object type, e.g. DOMA, PROG")},
             {"name", Str("Object name")},
             {"package", Str("Target package")},
             {"action", Str("created, updated, unchanged, deleted, missing, exported, failed, "
                            "refused or skipped")},
             {"parts", parts},
             {"message", Str("Failure or refusal reason (SAP's message)")},
             {"notes", notes},
             {"category", Str("Error category of a failed / refused object")},
             {"exit_code", Int("Exit code this object's error maps to")}},
            {"type", "name", "action"});
    json skipped = strings;
    skipped["description"] = "Files not deployed (unsupported types)";
    return Obj({{"command", Str("deploy (also for status), export or delete")},
                {"package", Str("Root package")},
                {"dry_run", Bool("True when nothing was written")},
                {"objects", ArrayOf(object, "One outcome per object")},
                {"skipped", skipped},
                {"summary", {{"type", "object"},
                             {"description", "Number of objects per action"},
                             {"additionalProperties", {{"type", "integer"}}}}},
                {"exit_code", Int("0 when nothing failed, else the most severe object's code")}},
               {"command", "objects", "exit_code"});
}

// -- bw read tools ------------------------------------------------------------
json InfoObjectSchema() {
    const json names = ArrayOf(Str("InfoObject name"), "InfoObjects");
    const json exception = Obj({{"type", Str("Exception aggregation, e.g. LAS, AV0")},
                                {"ref_characteristic", Str("Reference characteristic")}});
    const json attribute = Obj({{"name", Str("Attribute InfoObject")},
                                {"type", Str("NAV or DIS")},
                                {"time_dependent", Bool("Time-dependent attribute")},
                                {"nav_name", Str("Navigation attribute name")}});
    return Obj({{"name", Str("InfoObject name")},
                {"iobj_type", Str("CHA, KYF, TIM, UNI, DPA or XXL")},
                {"data_type", Str("ABAP dictionary type")},
                {"aggregation", Str("Standard aggregation of a key figure")},
                {"exception_aggregation", exception},
                {"unit_iobj", Str("Unit or currency InfoObject")},
                {"fixed_unit", Str("Fixed unit of measure")},
                {"inventory", Str("cumulative, noncumulative_value_change or "
                                  "noncumulative_inflow_outflow")},
                {"inflow", Str("Inflow key figure")},
                {"outflow", Str("Outflow key figure")},
                {"value_change", Str("Delta key figure of a non-cumulative with value change")},
                {"stock_coverage", {{"type", "object"},
                                    {"description", "Stock and demand key figure, periods and "
                                                    "time granularity"}}},
                {"reference_iobj", Str("Reference characteristic")},
                {"compounding", names},
                {"attributes", ArrayOf(attribute, "Attributes of a characteristic")},
                {"master_data", {{"type", "object"}}},
                {"text_properties", {{"type", "object"}}},
                {"hierarchies", {{"type", "object"}}},
                {"extra", {{"type", "object"},
                           {"description", "Attributes of the document without a field"}}},
                {"media_type", Str("Document format SAP served")},
                {"warnings", ArrayOf(Str("Warning"), "What could not be read")}},
               {"name", "iobj_type"});
}

json AdsoSchema() {
    const json field = Obj({{"name", Str("Field name")},
                            {"info_object", Str("InfoObject, if the field is one")},
                            {"data_type", Str("ABAP dictionary type")},
                            {"key", Bool("Part of the key")},
                            {"role", Str("characteristic, time_characteristic, unit, "
                                         "key_figure, navigation_attribute or technical")},
                            {"aggregation", Str("Aggregation behaviour")},
                            {"unit_element", Str("Field holding the unit or currency")},
                            {"compounding", ArrayOf(Str("Field"), "Compounded to")}},
                           {"name", "key"});
    return Obj({{"name", Str("ADSO name")},
                {"fields", ArrayOf(field, "Fields")},
                {"settings", {{"type", "object"}, {"description", "Flags of the ADSO"}}},
                {"model_type", Str("standard, data_mart, staging or direct_update; absent "
                                   "when the flags do not say")},
                {"media_type", Str("Document format SAP served")},
                {"warnings", ArrayOf(Str("Warning"), "What could not be read")}},
               {"name", "fields"});
}

json HcprSchema() {
    const json field = Obj({{"name", Str("Field name")},
                            {"info_object", Str("InfoObject, if the field is one")},
                            {"key", Bool("Part of the key")},
                            {"role", Str("Characteristic, key figure, unit, ...")},
                            {"aggregation", Str("Aggregation behaviour")}},
                           {"name"});
    const json mapping = Obj({{"target", Str("Field of the node")},
                              {"source", Str("Field of the input")},
                              {"constant", Str("Constant value instead of a source")},
                              {"null", Bool("The field is filled with null")}},
                             {"target"});
    const json input = Obj({{"name", Str("Input name")},
                            {"provider", Str("Part provider or node")},
                            {"provider_type", Str("ADSO, IOBJ, NODE, ... if known")},
                            {"mappings", ArrayOf(mapping, "Field mappings")}},
                           {"name", "mappings"});
    const json node = Obj({{"name", Str("Node name")},
                           {"type", Str("union or join")},
                           {"joins", ArrayOf({{"type", "object"}}, "Join conditions")},
                           {"elements", ArrayOf(field, "Fields of the node")},
                           {"inputs", ArrayOf(input, "Inputs")}},
                          {"name", "type"});
    return Obj({{"name", Str("CompositeProvider name")},
                {"settings", {{"type", "object"}, {"description", "Root flags"}}},
                {"default_node", Str("Node whose fields are offered")},
                {"nodes", ArrayOf(node, "Union and join nodes")},
                {"fields", ArrayOf(field, "Fields of the default node")},
                {"media_type", Str("Document format SAP served")},
                {"warnings", ArrayOf(Str("Warning"), "What could not be read")}},
               {"name", "nodes", "fields"});
}

json TrfnSchema() {
    const json step = Obj({{"kind", Str("direct, formula, constant, conversion, routine, read, "
                                        "time, initial, noupdate, expert, ...")},
                           {"formula", Str("Formula")},
                           {"lookup_object", Str("Object read by a lookup")},
                           {"routine_class", Str("Class of the routine")},
                           {"routine_method", Str("Method of the routine")}},
                          {"kind"});
    const json rule = Obj({{"rule_type", Str("Step type as SAP names it")},
                           {"step", step}},
                          {"rule_type"});
    const json routine = Obj({{"kind", Str("start, end, expert, field or global")},
                              {"class", Str("Class holding the routine")},
                              {"method", Str("Method")},
                              {"source", Str("ABAP or SQLScript, with with_routine_source")},
                              {"extracted", Bool("The source is just this routine")}},
                             {"kind", "method"});
    return Obj({{"name", Str("Transformation name")},
                {"source_name", Str("Source object")},
                {"target_name", Str("Target object")},
                {"hana_runtime", Bool("Runs in SAP HANA")},
                {"settings", {{"type", "object"}, {"description", "Root flags"}}},
                {"rules", ArrayOf(rule, "Field rules")},
                {"routines", ArrayOf(routine, "Start, end, expert and field routines")},
                {"media_type", Str("Document format SAP served")},
                {"warnings", ArrayOf(Str("Warning"), "What could not be read")}},
               {"name", "rules"});
}

json DtpSchema() {
    return Obj({{"name", Str("DTP name")},
                {"source_name", Str("Source object")},
                {"target_name", Str("Target object")},
                {"request_selection", {{"type", "object"}, {"description", "Delta or full load settings"}}},
                {"settings", {{"type", "object"}, {"description", "Other root attributes"}}},
                {"semantic_group_fields", ArrayOf(Str("Field"), "Semantic groups")},
                {"filter_fields", ArrayOf({{"type", "object"}}, "Filter selections and routines")},
                {"media_type", Str("Document format SAP served")},
                {"warnings", ArrayOf(Str("Warning"), "What could not be read")}},
               {"name"});
}

json RsdsSchema() {
    const json field = Obj({{"name", Str("Field name")},
                            {"data_type", Str("ABAP dictionary type")},
                            {"key", Bool("Part of the key")},
                            {"transfer", Bool("Field is transferred")}},
                           {"name"});
    return Obj({{"name", Str("DataSource name")},
                {"source_system", Str("Source system")},
                {"type", Str("TRAN, ATTR, TEXT or HIER")},
                {"delta_process", Str("Delta process")},
                {"segments", ArrayOf({{"type", "object"}}, "Segments")},
                {"fields", ArrayOf(field, "Fields")},
                {"media_type", Str("Document format SAP served")},
                {"warnings", ArrayOf(Str("Warning"), "What could not be read")}},
               {"name", "fields"});
}

json BwObjectSchema() {
    return Obj({{"name", Str("Object name")},
                {"type", Str("Object type (TLOGO)")},
                {"version", Str("Version read")},
                {"status", Str("Object status")},
                {"properties", {{"type", "object"}, {"description", "Root attributes"}}},
                {"media_type", Str("Document format SAP served")},
                {"infoobject", InfoObjectSchema()},
                {"hcpr", HcprSchema()},
                {"trfn", TrfnSchema()},
                {"dtp", DtpSchema()},
                {"rsds", RsdsSchema()},
                {"warnings", ArrayOf(Str("Warning"),
                                     "What of the definition was not understood or read")}},
               {"name", "type"});
}

}  // namespace

size_t ApplyToolOutputSchemas(ToolRegistry& registry) {
    // The tools whose results a model must branch on rather than quote.
    // Everything else stays text + structuredContent without a declared
    // schema; adding one is cheap when a tool proves to need it.
    const std::vector<std::pair<std::string, json>> schemas = {
        {"bw_read_object", BwObjectSchema()},
        {"bw_read_adso", AdsoSchema()},
        {"bw_read_iobj", InfoObjectSchema()},
        {"bw_read_hcpr", HcprSchema()},
        {"bw_read_transformation", TrfnSchema()},
        {"bw_read_dtp", DtpSchema()},
        {"bw_read_rsds", RsdsSchema()},
        {"adt_run_tests", RunTestsSchema()},
        {"adt_run_atc", RunAtcSchema()},
        {"adt_check_syntax", CheckSyntaxSchema()},
        {"adt_activate", ActivateSchema()},
        {"adt_read_table", ReadTableSchema()},
        {"adt_publish_service", ServicePublishSchema()},
        {"adt_unpublish_service", ServicePublishSchema()},
        {"catalog_search", CatalogSearchSchema()},
        {"catalog_lineage", CatalogLineageSchema()},
        {"catalog_lineage_diagram", CatalogLineageDiagramSchema()},
        {"catalog_edges", CatalogEdgesSchema()},
        {"abapgit_status", AbapGitReportSchema()},
        {"abapgit_deploy", AbapGitReportSchema()},
        {"abapgit_export", AbapGitReportSchema()},
        {"abapgit_delete", AbapGitReportSchema()},
    };

    size_t applied = 0;
    for (const auto& [name, schema] : schemas) {
        if (registry.SetOutputSchema(name, schema)) {
            ++applied;
        }
    }
    return applied;
}

}  // namespace erpl_adt
