"""The catalog shows a BW data flow end to end.

Needs the demo flow on the system, made once by

    scripts/a4h/create_lineage_flow.py create

and removed by the same script with `cleanup`. These tests only read.

    DataSource -> transformation and DTP -> ADSO -> CompositeProvider -> query
"""

import duckdb
import pytest

pytestmark = [pytest.mark.bw, pytest.mark.live]

AREA = "ZERPL_LINEAGE"


@pytest.fixture(scope="module")
def flow(cli, tmp_path_factory):
    db = str(tmp_path_factory.mktemp("flow") / "flow.duckdb")
    result = cli.run("catalog", "sync", db, "--sid", "A4H", "--infoarea", AREA, timeout=600)
    assert result.returncode == 0, result.stderr
    with duckdb.connect(db, read_only=True) as con:
        nodes = dict(con.execute(
            "SELECT technical_name, object_type FROM entities WHERE domain = 'BW'").fetchall())
        if "ZERPL_HCPR" not in nodes:
            pytest.skip(f"InfoArea {AREA} is not there: scripts/a4h/create_lineage_flow.py create")
        edges = con.execute("""
            SELECT s.object_type, s.technical_name, e.kind, t.object_type, t.technical_name
            FROM edges e JOIN entities s ON s.id = e.from_id JOIN entities t ON t.id = e.to_id
            WHERE e.kind NOT IN ('uses_iobj', 'attribute', 'compounding', 'unit_of', 'exception_ref')
        """).fetchall()
    return {"nodes": nodes, "edges": set(edges)}


def only(flow, object_type):
    names = [name for name, kind in flow["nodes"].items() if kind == object_type]
    assert len(names) == 1, f"{object_type}: {names}"
    return names[0]


def test_every_step_of_the_flow_is_an_entity(flow):
    assert flow["nodes"]["ZERPL_DS_SALES"] == "RSDS"
    assert flow["nodes"]["ZERPL_SAL"] == "ADSO"
    assert flow["nodes"]["ZERPL_HCPR"] == "HCPR"
    assert flow["nodes"]["ZERPL_Q_SALES"] == "ELEM"
    only(flow, "TRFN")
    only(flow, "DTPA")


def test_edges_follow_the_data_and_none_points_back(flow):
    source = ("RSDS", "ZERPL_DS_SALES")
    adso = ("ADSO", "ZERPL_SAL")
    hcpr = ("HCPR", "ZERPL_HCPR")
    query = ("ELEM", "ZERPL_Q_SALES")
    expected = {(*adso, "hcpr_input", *hcpr), (*adso, "xref", *hcpr), (*hcpr, "lineage", *query)}
    for pipe in ("TRFN", "DTPA"):
        middle = (pipe, only(flow, pipe))
        expected |= {(*source, "lineage", *middle), (*middle, "lineage", *adso)}
    assert flow["edges"] == expected
