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
                {"all_passed", Bool("True when nothing failed")},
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
    return Obj({{"activated", Int("Messages that are not errors")},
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
        {"package_or_infoarea", Str("ABAP package, or the InfoArea that was synced")},
        {"abap_package", Str("ABAP package of a BW object, when known")},
        {"biz_definition", Str("Curated business definition")},
        {"biz_owner", Str("Curated business owner")},
        {"biz_lob", Str("Curated line of business")},
        {"biz_confidentiality", Str("Curated confidentiality classification")},
        {"biz_curated_by", Str("Who last curated this entity")},
        {"biz_curated_at", Str("When it was last curated, ISO 8601")},
        {"extracted_at", Str("When it was last extracted from SAP, ISO 8601")},
        {"changed_at", Str("Last change timestamp in SAP, ISO 8601")},
        {"source_table", Str("Source table the row came from")},
    };
    if (with_score) {
        properties["score"] = Num("Relevance score for this hit");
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

// -- catalog_lineage --------------------------------------------------------
json CatalogLineageSchema() {
    const json edge = Obj({{"id", Str("Edge id")},
                           {"from_id", Str("Source entity id")},
                           {"to_id", Str("Target entity id")},
                           {"kind", Str("Relationship kind")},
                           {"resolution", Str("How the edge was resolved")},
                           // Stored JSON, passed through: arrays or objects.
                           {"field_mapping", {{"description", "Field-level mapping, when known"}}},
                           {"detail", {{"description", "Kind-specific detail"}}},
                           {"depth", Int("Hops from the start entity, 1 is a direct edge")}},
                          {"from_id", "to_id", "kind"});
    return Obj({{"chain", ArrayOf(edge, "Lineage edges of all branches, nearest first")},
                {"truncated", Bool("True when the flow goes on behind the last edges shown")},
                {"truncated_by", Str("max_depth or max_edges, when truncated")}},
               {"chain", "truncated"});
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

}  // namespace

size_t ApplyToolOutputSchemas(ToolRegistry& registry) {
    // The tools whose results a model must branch on rather than quote.
    // Everything else stays text + structuredContent without a declared
    // schema; adding one is cheap when a tool proves to need it.
    const std::vector<std::pair<std::string, json>> schemas = {
        {"adt_run_tests", RunTestsSchema()},
        {"adt_run_atc", RunAtcSchema()},
        {"adt_check_syntax", CheckSyntaxSchema()},
        {"adt_activate", ActivateSchema()},
        {"adt_read_table", ReadTableSchema()},
        {"adt_publish_service", ServicePublishSchema()},
        {"adt_unpublish_service", ServicePublishSchema()},
        {"catalog_search", CatalogSearchSchema()},
        {"catalog_lineage", CatalogLineageSchema()},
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
