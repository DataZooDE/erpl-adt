"""Field lineage shows what SQL says.

FL1: the rows of an arrow's panel (catalog_lineage_edge) equal its field mappings in SQL, for
every arrow of a lineage picture. FL2: the boxes and arrows of a field's way
(catalog_field_lineage_diagram) equal a recursive walk over the field mappings in SQL. FL3: the
tree names every query element group the catalog has. The kit side is
test/components/lineage/*.dod.test.ts.
"""

import re
from pathlib import Path

import pytest

TYPES = Path(__file__).resolve().parents[3] / "packages" / "erpl-adt-ui" / "src" / "components" / \
    "shared" / "types.ts"


def _arrows(mcp, sql, name):
    got = mcp.tool("catalog_lineage_diagram", {"id": sql.id_of(name), "direction": "both",
                                               "max_depth": 5})
    return sorted({(e["from_id"], e["to_id"]) for e in got["edges"]})


@pytest.mark.parametrize("name", ["ZSDR01", "ZSDC01", "ZQ_SALES_OVERVIEW"])
def test_fl1_every_arrow_lists_the_fields_sql_has(sql, mcp, name):
    arrows = _arrows(mcp, sql, name)
    assert arrows, f"no arrow around {name}"
    with_fields = 0
    for from_id, to_id in arrows:
        got = mcp.tool("catalog_lineage_edge", {"from_id": from_id, "to_id": to_id})
        want = sql("fl_arrow_fields", from_id=from_id, to_id=to_id)
        rows = sorted((r["to_field"], tuple(r["from_fields"])) for r in got["fields"])
        assert rows == sorted((w["to_field"], tuple(w["from_fields"] or ())) for w in want), \
            (from_id, to_id)
        # An arrow without rows says why.
        assert got["fields"] or got.get("note"), (from_id, to_id)
        with_fields += bool(rows)
    assert with_fields, f"no arrow around {name} carries fields"


def test_fl1_a_rule_with_two_source_fields_is_one_row(sql, mcp):
    got = mcp.tool("catalog_lineage_edge", {"from_id": sql.id_of("ZTRFN_COMPLEX"),
                                            "to_id": sql.id_of("ZSDR01")})
    formula = [r for r in got["fields"] if r["to_field"] == "AMOUNT_LOC"]
    assert [sorted(r["from_fields"]) for r in formula] == [["AMOUNT", "WAERS"]]
    assert formula[0]["kind"] == "formula" and formula[0]["changes"] is True
    assert got["transformation"]["technical_name"] == "ZTRFN_COMPLEX"


def test_fl1_a_dtp_maps_no_fields_and_names_its_transformation(sql, mcp):
    dtp = sql.id_of("ZDTP_ERP_SALES")
    target = next(e["to_id"] for e in mcp.tool("catalog_edges", {"id": dtp, "max_results": 50})
                  ["edges"] if e["kind"] == "lineage")
    got = mcp.tool("catalog_lineage_edge", {"from_id": dtp, "to_id": target})
    assert got["fields"] == [] and "maps no fields" in got["note"]
    assert got["dtp"]["technical_name"] == "ZDTP_ERP_SALES"


@pytest.mark.parametrize("name,field", [("ZSDR01", "MATERIAL"), ("ZSDR01", "AMOUNT_LOC"),
                                        ("ZSDC01", "0CALDAY"), ("ZRSDS_ERP", "MATNR"),
                                        ("ZQ_SALES_OVERVIEW", "0CALMONTH")])
@pytest.mark.parametrize("direction", ["up", "down", "both"])
def test_fl2_the_way_of_a_field_equals_the_sql_walk(sql, mcp, name, field, direction):
    start = sql.id_of(name)
    got = mcp.tool("catalog_field_lineage_diagram", {"id": start, "field": field,
                                                     "direction": direction, "max_depth": 10})
    want = sql("fl_field_walk", id=start, field=field, direction=direction, max_depth=10)
    assert sorted({(e["from_id"], e["to_id"]) for e in got["edges"]}) == \
        sorted((w["step_from"], w["step_to"]) for w in want)
    keys = {f"{start}#{field}"} | {w["step_from"] for w in want} | {w["step_to"] for w in want}
    assert sorted(n["id"] for n in got["nodes"]) == sorted(keys)
    assert got["renderer"] == "anofox", got.get("reason")
    assert got["truncated"] is False
    assert want or direction != "both", "the case shows nothing"


def test_fl2_a_constant_is_named_not_dropped(sql, mcp):
    got = mcp.tool("catalog_field_lineage_diagram", {"id": sql.id_of("ZSDR01"),
                                                     "field": "FIXED_FLAG", "direction": "up"})
    assert [c["constant"] for c in got.get("constants", [])] == ["X"]


def test_fl3_every_query_element_group_has_a_name(sql, mcp):
    names = re.search(r"ELEM: \{([^}]*)\}", TYPES.read_text()).group(1)
    named = set(re.findall(r"([A-Z]+): '", names))
    subtypes = [s for s in mcp.tool("catalog_object_subtypes", {})["subtypes"]
                if s["object_type"] == "ELEM"]
    want = [r for r in sql("v2_subtype_tree") if r["object_type"] == "ELEM"]
    assert sorted((s["object_subtype"], s["count"]) for s in subtypes) == \
        sorted((r["object_subtype"], r["n"]) for r in want)
    assert {s["object_subtype"] for s in subtypes} <= named
    assert {"REP", "CKF", "RKF", "STR", "VAR"} <= named
