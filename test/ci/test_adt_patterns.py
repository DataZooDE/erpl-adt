"""The source check must catch each pattern it exists for, and accept the fix."""

import pathlib
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))

import check_adt_patterns as check  # noqa: E402


def rules(source):
    return [rule for _, rule, _ in check.violations(source)]


class PlantedViolations(unittest.TestCase):
    def test_hand_built_404(self):
        # The code that caused #133.
        self.assertEqual(rules('''
        return Result<TableInfo, Error>::Err(Error{
            "GetTableDefinition", table_name, 404,
            "Table not found", std::nullopt,
            ErrorCategory::NotFound});'''), ["hand-built-404"])
        self.assertEqual(rules('Error error{operation, uri, 404, what};'), ["hand-built-404"])
        self.assertEqual(rules('error.http_status = 404;'), ["hand-built-404"])
        self.assertEqual(rules('Error::NotFound("GetTable", name, "Table not found", body)'), [])
        self.assertEqual(rules('if (http.status_code == 404) {'), [])

    def test_private_name(self):
        for pattern in (r'R"(^\s*(key\s+)?([a-zA-Z_]\w*)\s*:)"',
                        r'R"(TYPE\s+([A-Za-z_][A-Za-z0-9_\-]*))"',
                        'R"(to\\s+\n([A-Za-z_][\\w]*))"'):
            self.assertEqual(rules(pattern), ["private-name"], pattern)
        self.assertEqual(rules('R"(TYPE\\s+)" ERPL_ABAP_NAME'), [])
        self.assertEqual(rules(r'R"(from\s+([A-Za-z_/][\w/]*))"'), [])  # allows namespaces

    def test_raw_name_in_url(self):
        for code in ('auto url = "/sap/bc/adt/ddic/tables/" + args.positional[0];',
                     'path = "/sap/bw/modeling/adso/" + name + "/a";',
                     'url = "/sap/bc/adt/x?parent_name=" +\n          package_name;',
                     'session.Get(kTablesPath + name, headers);'):
            self.assertEqual(rules(code), ["raw-name-in-url"], code)
        for code in ('auto url = "/sap/bc/adt/ddic/tables/" + UrlEncode(name);',
                     'path = "/sap/bc/adt/oo/classes/" + encoded;',
                     'session.Get(kTablesPath + UrlEncode(name), headers);',
                     'url = kSearchPath + "?operation=x";'):
            self.assertEqual(rules(code), [], code)

    def test_unchecked_root(self):
        # Crashed on a body that holds only an XML declaration.
        self.assertEqual(rules('auto* el = doc.RootElement()->FirstChildElement("x");'),
                         ["unchecked-root"])
        self.assertEqual(rules('auto* root = doc.RootElement(); if (!root) return;'), [])

    def test_a_reason_is_required(self):
        bad = 'auto url = "/sap/bc/adt/a/" + id;'
        self.assertEqual(rules(f"// adt-pattern-ok: a GUID from SAP\n{bad}"), [])
        self.assertEqual(rules(f"{bad}  // adt-pattern-ok: a GUID from SAP"), [])
        self.assertEqual(rules(f"// adt-pattern-ok: a GUID\n// from SAP\n{bad}"), [])
        self.assertEqual(rules(f"// adt-pattern-ok:\n{bad}"), ["raw-name-in-url"])
        self.assertEqual(rules(f"// adt-pattern-ok: other line\n\n{bad}"), ["raw-name-in-url"])

    def test_exit_codes(self):
        with tempfile.TemporaryDirectory() as folder:
            source = pathlib.Path(folder) / "a.cpp"
            self.assertEqual(check.main(["check", folder]), 2)  # nothing checked is not "clean"
            source.write_text("int a;\n")
            self.assertEqual(check.main(["check", folder]), 0)
            source.write_text('auto a = "/sap/bc/adt/a/" + name;\n')
            self.assertEqual(check.main(["check", folder]), 1)


class RealSource(unittest.TestCase):
    def test_source_is_clean(self):
        self.assertEqual(check.main(["check", str(ROOT / "src")]), 0)


if __name__ == "__main__":
    unittest.main()
