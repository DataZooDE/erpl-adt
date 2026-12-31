"""The export says how BW objects behave, not only that they exist.

Against SAP-delivered demo content (0D_FC_*, 0D_NW_*, 0TCT_*) and objects the
tests create and delete themselves. TRFN, DTPA and RSDS have no test here: a
NetWeaver based BW (the trial) serves none of these documents; their readers are
covered by unit tests on fixtures.
"""

import json
import re
import uuid

import duckdb
import pytest

from test_25_mcp_smoke import mcp_call, tool_error

pytestmark = pytest.mark.bw

NW_AREA = "0D_NW_DEMO"
# The Analytic Engine demo: non-cumulative key figures, exception aggregation,
# stock coverage and compounding.
AE_AREA = "0RSFC_AE_DEMO"
CUBE = "0D_FC_C01"


def expect_exit(result, expected=0):
    if result.returncode != expected:
        pytest.fail(f"exit {result.returncode}, expected {expected}: "
                    f"{result.stdout[-800:]}{result.stderr[-1500:]}", pytrace=False)


def version_of(media_type):
    match = re.search(r"-v(\d+)_(\d+)_(\d+)\+xml", media_type)
    assert match, media_type
    return tuple(int(part) for part in match.groups())


def query_db(path, sql, *params):
    with duckdb.connect(str(path), read_only=True) as db:
        return db.execute(sql, list(params)).fetchall()


def build_catalog(cli, db, areas, *flags):
    args = ["catalog", "build", "--sid", "A4H", "--db", db, *flags]
    for area in areas:
        args += ["--infoarea", area]
    result = cli.run(*args, timeout=900)
    expect_exit(result)
    return json.loads(result.stdout)


def entity_id(db, object_type, name):
    rows = query_db(db, "SELECT id FROM entities WHERE object_type = ? AND technical_name = ?",
                    object_type, name)
    assert len(rows) == 1, f"{object_type} {name}: {rows}"
    return rows[0][0]


# ---------------------------------------------------------------------------
# InfoObjects
# ---------------------------------------------------------------------------

def check_price(d):
    assert d["iobj_type"] == "KYF"
    aggregation = d["exception_aggregation"]
    assert (aggregation["type"], aggregation["ref_characteristic"]) == ("AV0", "0CALDAY")
    assert [c["name"] for c in aggregation["referenced_characteristic"]] == ["0CALDAY"]
    assert d["unit_iobj"] == "0CURRENCY"


def check_stock(d):
    assert (d["inflow"], d["outflow"]) == ("0D_FC_K_IN", "0D_FC_K_OUT")
    assert d["exception_aggregation"]["type"] == "LAS"
    assert d["inventory"] == "noncumulative_inflow_outflow"


def check_account(d):
    assert d["inventory"] == "noncumulative_value_change"
    assert d["exception_aggregation"]["type"] == "AV1"
    assert d["value_change"] == "0D_FC_K_DLT"


def check_coverage(d):
    assert d["fixed_unit"] == "MON"
    coverage = d["stock_coverage"]
    assert coverage["stock_keyfigure"] and coverage["demand_keyfigure"]
    assert coverage["periods"] == 10
    assert coverage["time_granularity"] == "0CALMONTH"


def check_customer(d):
    assert d["master_data"]["enabled"] is True
    assert d["text_properties"]["enabled"] is True
    assert d["hierarchies"]["enabled"] is True
    industry = {a["name"]: a for a in d["attributes"]}["0D_FC_INDUS"]
    assert (industry["type"], industry["time_dependent"]) == ("NAV", True)


def check_area(d):
    assert d["compounding"] == ["0D_FC_DREG"]


IOBJS = {
    "0D_FC_PRICE": check_price,
    "0D_FC_N_STK": check_stock,
    "0D_FC_N_ACC": check_account,
    "0D_FC_STCV2": check_coverage,
    "0D_FC_CUST": check_customer,
    "0D_FC_DAREA": check_area,
}


@pytest.mark.parametrize("name", IOBJS)
class TestInfoObjects:

    def test_read_iobj(self, cli, bw_available, name):
        data = cli.run_ok("bw", "read-iobj", name)
        assert data["name"] == name
        assert version_of(data["media_type"]) >= (2, 3, 0)
        IOBJS[name](data)

    def test_read_shows_the_same(self, cli, bw_available, name):
        data = cli.run_ok("bw", "read", "IOBJ", name)
        IOBJS[name](data["infoobject"])

    def test_mcp(self, cli, bw_available, name):
        [answer] = mcp_call(cli, [("bw_read_iobj", {"name": name})])
        assert tool_error(answer) is None, tool_error(answer)
        IOBJS[name](json.loads(answer["result"]["content"][0]["text"]))


def test_read_iobj_text_output(cli, bw_available):
    result = cli.run_no_json("bw", "read-iobj", "0D_FC_PRICE")
    expect_exit(result)
    for expected in ("AV0", "0CALDAY", "0CURRENCY"):
        assert expected in result.stdout


# ---------------------------------------------------------------------------
# Queries and providers
# ---------------------------------------------------------------------------

class TestQueries:

    def test_restricted_member(self, cli, bw_available):
        data = cli.run_ok("bw", "read-query", "0D_FC_NW_C01_Q0007")
        member = {m["name"]: m for m in data["members"]}["0D_NW_NETV"]
        assert member["key_figure"] == "0D_NW_NETV"
        assert member["restrictions"] == [{
            "characteristic": "0D_NW_VERS",
            "selections": [{"operator": "Equal", "low": "0", "low_text": "Actual", "exclude": False}]}]

    def test_calculated_key_figure_exception_aggregation(self, cli, bw_available):
        data = cli.run_ok("bw", "read-query", "0TCT_CKF_Q0107_02")
        expected = {"type": "CNT", "ref_characteristic": "0TCTLPRNAME"}
        assert data["exception_aggregation"] == expected
        assert data["definition"]["exception_aggregation"] == expected


class TestExportCube:

    @pytest.fixture(scope="class")
    def fields(self, cli, bw_available):
        data = cli.run_ok("bw", "export-cube", CUBE, "--no-elem-edges")
        provider = next(o for o in data["objects"] if o["name"] == CUBE)
        return {f["name"]: f for f in provider["fields"]}

    def test_keys(self, fields):
        assert sum(1 for f in fields.values() if f.get("key")) == 15

    def test_key_figure(self, fields):
        sales = fields["0D_FC_NETSA"]
        assert (sales["role"], sales["aggregation"], sales["unit_element"]) == (
            "key_figure", "SUM", "0CURRENCY")
        assert not sales.get("key")

    def test_roles(self, fields):
        assert fields["0CALMONTH"]["role"] == "time_characteristic"
        assert fields["0CURRENCY"]["role"] == "unit"
        assert fields["0D_FC_CUST__0D_FC_COUN"]["role"] == "navigation_attribute"
        assert fields["0D_FC_DAREA"]["compounding"] == ["0D_FC_DREG"]


# ---------------------------------------------------------------------------
# Catalog
# ---------------------------------------------------------------------------

@pytest.fixture(scope="module")
def catalog_db(cli, bw_available, tmp_path_factory):
    db = tmp_path_factory.mktemp("catalog") / "bw.duckdb"
    build_catalog(cli, db, [NW_AREA, AE_AREA])
    return db


class TestCatalog:

    def test_schema_and_tables(self, catalog_db):
        assert query_db(catalog_db, "SELECT max(version) FROM schema_version") == [(5,)]
        for table in ("bw_infoobjects", "bw_iobj_attributes", "bw_iobj_compounding",
                      "bw_texts", "bw_provider_fields", "bw_query_components"):
            assert query_db(catalog_db, f"SELECT count(*) FROM {table}")[0][0] > 0, table

    @pytest.mark.parametrize("table", ["bw_infoobjects", "bw_provider_fields",
                                       "bw_query_components"])
    def test_every_row_has_its_definition(self, catalog_db, table):
        assert query_db(catalog_db,
                        f"SELECT count(*) FROM {table} WHERE definition IS NULL") == [(0,)]

    def test_definition_is_the_typed_object(self, catalog_db):
        assert query_db(
            catalog_db,
            "SELECT json_extract_string(i.definition, '$.name') FROM bw_infoobjects i "
            "JOIN entities e ON e.id = i.entity_id WHERE e.technical_name = '0D_FC_PRICE'"
        ) == [("0D_FC_PRICE",)]

    def test_delivered_content_is_completely_known(self, catalog_db):
        # Live documents, unlike the fixtures the table of known names is made
        # from: a row here is a false "schema_complete: false".
        assert query_db(
            catalog_db,
            "SELECT e.object_type, e.technical_name, u.path FROM bw_unknown_parts u "
            "JOIN entities e ON e.id = u.entity_id ORDER BY ALL") == []

    def test_provider_fields_have_roles_and_keys(self, catalog_db):
        roles = dict(query_db(catalog_db,
                              "SELECT role, count(*) FROM bw_provider_fields GROUP BY role"))
        assert roles.get("key_figure", 0) > 0
        assert query_db(catalog_db,
                        "SELECT count(*) FROM fields WHERE role = 'key_figure'")[0][0] > 0
        assert query_db(catalog_db, "SELECT count(*) FROM fields WHERE is_key")[0][0] > 0

    def test_exception_aggregation_annotation(self, catalog_db):
        [(annotations,)] = query_db(
            catalog_db,
            "SELECT f.annotations FROM fields f JOIN entities e ON e.id = f.entity_id "
            "WHERE e.technical_name = '0D_FC_PRICE' AND f.name = '0D_FC_PRICE'")
        assert json.loads(annotations)["exception_aggregation"] == {
            "type": "AV0", "ref_characteristic": "0CALDAY"}

    @pytest.mark.parametrize("kind, source, target", [
        ("noncumulative_flow", "0D_FC_N_STK", "0D_FC_K_IN"),
        ("noncumulative_flow", "0D_FC_N_STK", "0D_FC_K_OUT"),
        ("noncumulative_flow", "0D_FC_N_ACC", "0D_FC_K_DLT"),
        ("stock_coverage", "0D_FC_STCV2", "0CALMONTH"),
        ("compounding", "0D_FC_DAREA", "0D_FC_DREG"),
        ("attribute", "0D_FC_CUST", "0D_FC_INDUS"),
        ("exception_ref", "0D_FC_PRICE", "0CALDAY"),
        ("unit_of", "0D_FC_PRICE", "0CURRENCY"),
    ])
    def test_edges(self, catalog_db, kind, source, target):
        assert query_db(
            catalog_db,
            "SELECT count(*) FROM edges g JOIN entities a ON a.id = g.from_id "
            "JOIN entities b ON b.id = g.to_id WHERE g.kind = ? AND a.technical_name = ? "
            "AND b.technical_name = ?", kind, source, target) == [(1,)]

    def test_catalog_get_shows_bw_block(self, cli, catalog_db):
        data = cli.run_ok("catalog", "get", catalog_db,
                          entity_id(catalog_db, "IOBJ", "0D_FC_PRICE"))
        assert data["bw"]["infoobject"]["exception_ref_iobj"] == "0CALDAY"
        assert data["fields"][0]["role"] == "key_figure"

    def test_mcp_catalog_get(self, cli, catalog_db):
        identifier = entity_id(catalog_db, "IOBJ", "0D_FC_N_STK")
        [answer] = mcp_call(cli, [("catalog_get", {"id": identifier})],
                            flags=("--catalog-db", str(catalog_db)))
        assert tool_error(answer) is None, tool_error(answer)
        data = json.loads(answer["result"]["content"][0]["text"])
        assert data["bw"]["infoobject"]["inflow_iobj"] == "0D_FC_K_IN"

    def test_sync_removes_nothing_when_nothing_changed(self, cli, catalog_db):
        result = cli.run("catalog", "sync", catalog_db, "--sid", "A4H",
                         "--infoarea", NW_AREA, "--infoarea", AE_AREA, timeout=900)
        expect_exit(result)
        data = json.loads(result.stdout)
        assert (data["added"], data["changed"], data["removed"]) == (0, 0, 0)
        assert data["unchanged"] > 0


# ---------------------------------------------------------------------------
# Round trip: what the export says is enough to build the object again
# ---------------------------------------------------------------------------

FIELDS = [  # name, InfoObject's ABAP type, extra attributes, extra children
    ("0D_FC_CUST", "/BI0/OID_FC_CUST", "", ""),
    ("0CALMONTH", "/BI0/OICALMONTH", "", ""),
    ("0CURRENCY", "/BI0/OICURRENCY", ' aggregationBehavior="NONE"', ""),
    ("0D_FC_PRICE", "/BI0/OID_FC_PRICE", ' aggregationBehavior="SUM"',
     "<unitCurrencyElement>#///0CURRENCY</unitCurrencyElement>"),
    ("0D_FC_NETSA", "/BI0/OID_FC_NETSA", ' aggregationBehavior="SUM"',
     "<unitCurrencyElement>#///0CURRENCY</unitCurrencyElement>"),
]
KEYS = ["0D_FC_CUST", "0CALMONTH"]
UNION_FIELDS = ["0D_FC_CUST", "0CALMONTH", "0CURRENCY", "0D_FC_PRICE"]

AREA_XML = """<?xml version="1.0" encoding="utf-8"?>
<InfoArea:infoArea name="{name}" parentInfoArea=""
 xmlns:InfoArea="http://www.sap.com/bw/modeling/BwInfoArea.ecore">
<longDescription>erpl-adt round trip test</longDescription>
<tlogoProperties adtcore:name="{name}" adtcore:type="AREA" adtcore:language="EN"
 adtcore:responsible="DEVELOPER" xmlns:adtcore="http://www.sap.com/adt/core">
<adtcore:packageRef adtcore:name="$TMP"/></tlogoProperties></InfoArea:infoArea>"""


def adso_xml(name, area, names=None, changelog=True, label="erpl-adt round trip"):
    given = [f for f in FIELDS if names is None or f[0] in names]
    elements = "".join(
        f'<element xsi:type="adso:AdsoElement" name="{field}" infoObjectName="{field}" '
        f'sidDeterminationMode="S" dimension="#///GROUP1"{attributes}>'
        f'<inlineType globalElementName="{element}"/>{children}</element>'
        for field, element, attributes, children in given)
    keys = "".join(f"<keyElement>#///{key}</keyElement>" for key in KEYS
                   if any(f[0] == key for f in given))
    return f"""<?xml version="1.0" encoding="utf-8"?>
<adso:dataStore schemaVersion="" name="{name}" activateData="true"
 writeChangelog="{str(changelog).lower()}"
 xmlns:adso="http://www.sap.com/bw/modeling/adso.ecore"
 xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance"
 xmlns:BwCore="http://www.sap.com/bw/modeling/BwCore.ecore"
 xmlns:adtcore="http://www.sap.com/adt/core"><endUserTexts label="{label}"/>
<tlogoProperties adtcore:name="{name}" adtcore:type="ADSO" adtcore:masterLanguage="EN"
 adtcore:responsible="DEVELOPER"><adtcore:packageRef adtcore:name="$TMP"/>
<infoArea>{area}</infoArea></tlogoProperties>{elements}{keys}
<dimension name="GROUP1"><descriptions label="Group 1"/></dimension></adso:dataStore>"""


def union_xml(name, area, providers):
    types = {"0D_FC_CUST": "CHAR", "0CALMONTH": "NUMC", "0CURRENCY": "CUKY",
             "0D_FC_PRICE": "CURR"}
    elements = ""
    for field in UNION_FIELDS:
        attributes = ' aggregationBehavior="SUM"' if field == "0D_FC_PRICE" else ""
        unit = ("<unitCurrencyElement>#///0CURRENCY</unitCurrencyElement>"
                if field == "0D_FC_PRICE" else "")
        elements += (
            f'<element xsi:type="BwCore:BwElement" name="{field}" infoObjectName="{field}" '
            f'dimension="#///DEFAULT"{attributes}><endUserTexts label="{field}"/>'
            f'<inlineType name="{types[field]}" globalElementName="{field}"/>{unit}</element>')
    mappings = "".join(
        f'<mapping xsi:type="Type:ElementMapping" targetName="{f}" sourceName="{f}"/>'
        for f in UNION_FIELDS)
    inputs = "".join(
        f'<input xsi:type="Composite:CompositeInput" name="{provider}" alias="U1.ADSO.{i}" '
        f'selectAll="false"><entity>{provider}.composite#//</entity>{mappings}</input>'
        for i, provider in enumerate(providers, 1))
    return f"""<?xml version="1.0" encoding="utf-8"?>
<Composite:compositeView schemaVersion="1.13" name="{name}" defaultNode="#///U1"
 xmlns:Composite="http://www.sap.com/bw/modeling/CompositeModel.ecore"
 xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance"
 xmlns:BwCore="http://www.sap.com/bw/modeling/BwCore.ecore"
 xmlns:Type="http://www.sap.com/ndb/DataModelType.ecore"
 xmlns:View="http://www.sap.com/ndb/ViewModelView.ecore"
 xmlns:adtcore="http://www.sap.com/adt/core"><endUserTexts label="erpl-adt union test"/>
<viewNode xsi:type="View:Union" name="U1">{elements}{inputs}</viewNode>
<tlogoProperties adtcore:name="{name}" adtcore:type="HCPR" adtcore:masterLanguage="EN"
 adtcore:responsible="DEVELOPER"><adtcore:packageRef adtcore:name="$TMP"/>
<infoArea>{area}</infoArea></tlogoProperties><dimension name="DEFAULT"/></Composite:compositeView>"""


class Sandbox:
    """The objects a test creates; deleted again, newest first."""

    def __init__(self, cli, folder):
        self.cli = cli
        self.folder = folder
        self.objects = []

    def new_name(self, prefix):
        # ADSO names have at most 9 characters.
        return (prefix + uuid.uuid4().hex[:5]).upper()

    def create(self, object_type, name, xml, activate=True):
        payload = self.folder / f"{name}.xml"
        payload.write_text(xml, encoding="utf-8")
        self.objects.append((object_type, name))  # before the call: clean up halves too
        expect_exit(self.cli.run("bw", "create", object_type, name, "--package", "$TMP",
                                 "--file", payload))
        if activate:
            expect_exit(self.cli.run("bw", "activate", object_type, name))

    def exists(self, object_type, name):
        for version in ("a", "m"):
            result = self.cli.run("bw", "read", object_type, name, "--version", version)
            if result.returncode == 0:
                return True
            expect_exit(result, 2)
        return False

    def change(self, object_type, name, xml):
        payload = self.folder / f"{name}_changed.xml"
        payload.write_text(xml, encoding="utf-8")
        session = str(self.folder / f"session_{name}.json")
        lock = self.cli.run("bw", "lock", object_type, name, session_file=session)
        expect_exit(lock)
        saved = self.cli.run("bw", "save", object_type, name, "--lock-handle",
                             json.loads(lock.stdout)["lock_handle"], "--file", payload,
                             session_file=session)
        self.cli.run("bw", "unlock", object_type, name, session_file=session)
        expect_exit(saved)
        expect_exit(self.cli.run("bw", "activate", object_type, name))

    def delete(self, object_type, name):
        """True if the object is gone."""
        if not self.exists(object_type, name):
            return True
        session = str(self.folder / f"session_{name}.json")
        lock = self.cli.run("bw", "lock", object_type, name, session_file=session)
        if lock.returncode == 0:
            self.cli.run("bw", "delete", object_type, name, "--lock-handle",
                         json.loads(lock.stdout)["lock_handle"], session_file=session)
        return not self.exists(object_type, name)

    def delete_all(self):
        left = [f"{object_type} {name}" for object_type, name in reversed(self.objects)
                if not self.delete(object_type, name)]
        assert not left, f"could not delete: {left}"


@pytest.fixture(scope="module")
def sandbox(cli, bw_has_adso, tmp_path_factory):
    box = Sandbox(cli, tmp_path_factory.mktemp("roundtrip"))
    try:
        yield box
    finally:
        box.delete_all()


@pytest.fixture(scope="module")
def original(sandbox):
    """An InfoArea of its own with one activated ADSO, and its catalog."""
    area = sandbox.new_name("ZERA")
    sandbox.create("AREA", area, AREA_XML.format(name=area), activate=False)
    name = sandbox.new_name("ZERM")
    sandbox.create("ADSO", name, adso_xml(name, area))
    db = sandbox.folder / "original.duckdb"
    feed = build_catalog(sandbox.cli, db, [area], "--include-raw-source")
    return {"area": area, "name": name, "db": db, "feed": feed}


@pytest.fixture(scope="module")
def copy(sandbox, original):
    """A second ADSO made from the exported raw XML of the first."""
    entity = next(e for e in original["feed"]["entities"]
                  if e["technical_name"] == original["name"])
    xml = json.loads(entity["raw_source"])["xml"]
    name = sandbox.new_name("ZERM")
    xml = xml.replace(original["name"], name).replace(original["name"].lower(), name.lower())
    sandbox.create("ADSO", name, xml)
    db = sandbox.folder / "copy.duckdb"
    build_catalog(sandbox.cli, db, [original["area"]], "--include-raw-source")
    return {"name": name, "db": db}


def provider_fields(db, name):
    return query_db(
        db,
        "SELECT p.name, p.info_object, p.role, p.is_key, p.aggregation, p.unit_element "
        "FROM bw_provider_fields p JOIN entities e ON e.id = p.entity_id "
        "WHERE e.object_type = 'ADSO' AND e.technical_name = ? ORDER BY p.ordinal", name)


def adso_settings(db, name):
    return query_db(
        db,
        "SELECT s.model_type, s.activate_data, s.write_changelog, s.unique_records, "
        "s.direct_update, s.planning_mode, s.is_ncum, s.snapshot, s.cube_delta_only "
        "FROM bw_adso_settings s JOIN entities e ON e.id = s.entity_id "
        "WHERE e.technical_name = ?", name)


EXPECTED_FIELDS = [
    ("0D_FC_CUST", "0D_FC_CUST", "characteristic", True),
    ("0CALMONTH", "0CALMONTH", "time_characteristic", True),
    ("0CURRENCY", "0CURRENCY", "unit", False),
    ("0D_FC_PRICE", "0D_FC_PRICE", "key_figure", False),
    ("0D_FC_NETSA", "0D_FC_NETSA", "key_figure", False),
]


@pytest.mark.bw_write
class TestRoundTrip:

    def test_export_says_what_was_built(self, cli, original):
        name, db = original["name"], original["db"]
        rows = provider_fields(db, name)
        assert [row[:4] for row in rows] == EXPECTED_FIELDS
        assert [row[4:] for row in rows[3:]] == [("SUM", "0CURRENCY")] * 2
        assert adso_settings(db, name)[0][:3] == ("standard", True, True)
        assert query_db(db, "SELECT count(*) FROM bw_raw")[0][0] >= 1
        data = cli.run_ok("bw", "read-adso", name)
        assert data["model_type"] == "standard"
        assert [(f["name"], f["info_object"], f["role"], bool(f.get("key")))
                for f in data["fields"]] == EXPECTED_FIELDS

    def test_copy_from_export_is_the_same(self, cli, original, copy):
        assert copy["name"] != original["name"]
        assert provider_fields(copy["db"], copy["name"]) == provider_fields(
            original["db"], original["name"])
        assert adso_settings(copy["db"], copy["name"]) == adso_settings(
            original["db"], original["name"])
        first = cli.run_ok("bw", "read-adso", original["name"])
        second = cli.run_ok("bw", "read-adso", copy["name"])
        assert first["model_type"] == second["model_type"]

        def settings(data):
            own = {"fieldNamePrefix"}  # derived from the object's name
            return {k: v for k, v in data["settings"].items() if k not in own}

        assert settings(first) == settings(second)

    def test_composite_provider_union(self, cli, sandbox, original, copy):
        name = sandbox.new_name("ZERC")
        providers = [original["name"], copy["name"]]
        sandbox.create("HCPR", name, union_xml(name, original["area"], providers))

        data = cli.run_ok("bw", "read-hcpr", name)
        assert version_of(data["media_type"]) >= (1, 13, 0)
        [node] = data["nodes"]
        assert sorted(i["alias"] for i in node["inputs"]) == ["U1.ADSO.1", "U1.ADSO.2"]
        for given in node["inputs"]:
            assert [(m["source"], m["target"]) for m in given["mappings"]] == [
                (f, f) for f in UNION_FIELDS]

        db = sandbox.folder / "union.duckdb"
        build_catalog(cli, db, [original["area"]])
        assert query_db(db, "SELECT node_type FROM bw_hcpr_nodes")[0][0].upper().endswith(
            "UNION")
        assert query_db(db, "SELECT count(*) FROM bw_hcpr_mappings") == [
            (2 * len(UNION_FIELDS),)]
        assert sorted(n for (n,) in query_db(
            db,
            "SELECT a.technical_name FROM edges g JOIN entities a ON a.id = g.from_id "
            "JOIN entities b ON b.id = g.to_id WHERE g.kind = 'hcpr_input' "
            "AND b.technical_name = ?", name)) == sorted(providers)


@pytest.mark.bw_write
class TestSyncFollowsChanges:
    """A catalog that is synced says what the system says now."""

    def test_changed_then_deleted(self, cli, sandbox):
        area = sandbox.new_name("ZERA")
        sandbox.create("AREA", area, AREA_XML.format(name=area), activate=False)
        kept, doomed = sandbox.new_name("ZERM"), sandbox.new_name("ZERM")
        first = ["0CALMONTH", "0CURRENCY", "0D_FC_PRICE"]
        sandbox.create("ADSO", kept, adso_xml(kept, area, first))
        sandbox.create("ADSO", doomed, adso_xml(doomed, area))
        db = sandbox.folder / "lifecycle.duckdb"
        build_catalog(cli, db, [area])
        kept_id, doomed_id = entity_id(db, "ADSO", kept), entity_id(db, "ADSO", doomed)

        def stored(object_type, name):
            return query_db(db, "SELECT count(*) FROM entities WHERE object_type = ? "
                                "AND technical_name = ?", object_type, name)[0][0]

        def sync():
            result = cli.run("catalog", "sync", db, "--sid", "A4H", "--infoarea", area,
                             timeout=900)
            expect_exit(result)
            summary = json.loads(result.stdout)
            assert summary["status"] == "ok", summary
            return summary

        assert [row[0] for row in provider_fields(db, kept)] == first
        assert adso_settings(db, kept)[0][2] is True
        for name in ("0D_FC_CUST", "0D_FC_INDUS", "0D_FC_NETSA"):
            assert stored("IOBJ", name) == 1, name

        sandbox.change("ADSO", kept, adso_xml(kept, area, first + ["0D_FC_NETSA"],
                                              changelog=False, label="erpl-adt changed"))
        assert sync()["removed"] == 0
        assert [row[0] for row in provider_fields(db, kept)] == first + ["0D_FC_NETSA"]
        assert len(adso_settings(db, kept)) == 1
        assert adso_settings(db, kept)[0][2] is False
        assert query_db(db, "SELECT display_name FROM entities WHERE id = ?", kept_id) == [
            ("erpl-adt changed",)]

        assert sandbox.delete("ADSO", doomed)
        assert sync()["removed"] >= 3  # the ADSO, 0D_FC_CUST and its attribute
        for table in ("bw_provider_fields", "bw_adso_settings", "fields"):
            assert query_db(db, f"SELECT count(*) FROM {table} WHERE entity_id = ?",
                            doomed_id) == [(0,)], table
        assert query_db(db, "SELECT count(*) FROM edges WHERE from_id = ? OR to_id = ?",
                        doomed_id, doomed_id) == [(0,)]
        assert stored("ADSO", doomed) == 0
        # Used by the deleted object only.
        for name in ("0D_FC_CUST", "0D_FC_INDUS"):
            assert stored("IOBJ", name) == 0, name
        assert query_db(db, "SELECT count(*) FROM bw_infoobjects b LEFT JOIN entities e "
                            "ON e.id = b.entity_id WHERE e.id IS NULL") == [(0,)]
        # Shared with the one that is left.
        for name in ("0CALMONTH", "0CURRENCY", "0D_FC_PRICE", "0D_FC_NETSA"):
            assert stored("IOBJ", name) == 1, name
        assert [row[0] for row in provider_fields(db, kept)] == first + ["0D_FC_NETSA"]
