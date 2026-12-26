"""L1 DoD of C4: the lineage diagram shows the SQL walk, and every node of it."""

import html
import re

import pytest

DEPTH = 8
CASES = [("ZRSDS_ERP", "down"), ("ZSDC01", "up"), ("ZQ_SALES_OVERVIEW", "up"),
         ("ZSDC01", "both")]


def _by_sql(sql, name, direction):
    nodes, edges = {}, set()
    for side in ("down", "up") if direction == "both" else (direction,):
        params = {"id": sql.id_of(name), "max_depth": DEPTH, "up": side == "up"}
        for row in sql("c4_nodes", **params):
            depth = nodes.get(row["id"], (row["depth"],))[0]
            depth = min(depth, row["depth"], key=abs)
            nodes[row["id"]] = (depth, row["technical_name"], row["object_type"])
        edges |= {(r["from_id"], r["to_id"], r["kind"]) for r in sql("c4_edges", **params)}
    return nodes, edges


def _diagram(mcp, sql, name, direction, **arguments):
    return mcp.tool("catalog_lineage_diagram", {"id": sql.id_of(name), "direction": direction,
                                                "max_depth": DEPTH, **arguments})


@pytest.mark.parametrize("name,direction", CASES)
def test_nodes_and_edges_are_the_sql_walk(sql, mcp, name, direction):
    nodes, edges = _by_sql(sql, name, direction)
    assert len(nodes) > 3 and edges
    got = _diagram(mcp, sql, name, direction)
    assert {n["id"]: (n["depth"], n["technical_name"], n["object_type"])
            for n in got["nodes"]} == nodes
    assert len(got["nodes"]) == len(nodes)
    assert {(e["from_id"], e["to_id"], e["kind"]) for e in got["edges"]} == edges
    assert len(got["edges"]) == len(edges)
    assert got["truncated"] is False


@pytest.mark.parametrize("variant", ["light", "dark"])
@pytest.mark.parametrize("name,direction", CASES)
def test_the_picture_has_every_node_and_edge(sql, mcp, name, direction, variant):
    got = _diagram(mcp, sql, name, direction, variant=variant)
    if got["renderer"] != "anofox":
        pytest.skip(got["reason"])
    nodes, edges = _by_sql(sql, name, direction)
    drawn = {html.unescape(i) for i in re.findall(r' data-node="([^"]*)"', got["svg"])}
    assert drawn == set(nodes)
    drawn = {(html.unescape(a), html.unescape(b)) for a, b in
             re.findall(r' data-from="([^"]*)" data-to="([^"]*)"', got["svg"])}
    assert drawn == {(a, b) for a, b, _ in edges}
    assert not re.search(r"<script|<foreignObject| on[a-z]+=|href=|url\(", got["svg"])


def test_kinds_of_lanes(sql, mcp):
    got = _diagram(mcp, sql, "ZSDC01", "both")
    lanes = {n["object_type"]: n["lane"] for n in got["nodes"]}
    assert lanes["RSDS"] == "Source"
    assert lanes["TRFN"] == "Transformation"
    assert lanes["ADSO"] == "Storage"
    assert lanes["HCPR"] == "Virtual"
    assert lanes["ELEM"] == "Query"


@pytest.mark.parametrize("variant", ["light", "dark"])
def test_the_lines_say_what_they_are(sql, mcp, variant):
    got = _diagram(mcp, sql, "ZSDC01", "both", variant=variant)
    labels = {e["label"] for e in got["edges"]}
    assert all(label and len(label) <= 24 for label in labels), labels
    assert any(l.startswith("provides") for l in labels), labels
    assert any(l.startswith("union") for l in labels), labels
    assert any(l.startswith("transform") for l in labels), labels
    if got["renderer"] != "anofox":
        pytest.skip(got["reason"])
    texts = {html.unescape(t) for t in
             re.findall(r'<text[^>]*dp-edge-label"[^>]*>([^<]*)</text>', got["svg"])}
    assert labels <= texts, (labels, texts)
