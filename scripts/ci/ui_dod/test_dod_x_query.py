"""X: the query block of the BW section says what SQL says.

L1: catalog_get (what the block reads) and the provider edge against bw_query_components.
L2 is packages/erpl-adt-ui/test/components/bw/query.dod.test.ts. L3 (`make ui-dod-browser`): the
BW section alone in chromium against the real /mcp (the page of test_dod_v4.py).
"""

import urllib.parse

import pytest

import browser
from test_dod_v4 import page, web  # noqa: F401  (fixtures)

QUERIES = ["ZQ_SALES_OVERVIEW", "ZQ_SALES_BY_CUSTOMER", "ZQ_STOCK_BY_PERIOD"]
AXES = {"rows": "Rows", "columns": "Columns", "free": "Free"}


def _get(sql, mcp, name):
    return mcp.tool("catalog_get", {"id": sql.id_of(name), "sections": ["all"]})["bw"]["query_components"]


@pytest.mark.parametrize("name", QUERIES)
def test_query_payload(sql, mcp, name):
    rows = sorted(_get(sql, mcp, name), key=lambda r: r["ordinal"])
    assert [(r["role"], r["name"]) for r in rows if r["role"] in AXES] == [
        (r["axis"], r["name"]) for r in sql("x_query_axes", name=name)]
    assert [(r["name"], r["formula"]) for r in rows if r["role"] == "filter" and "formula" in r] == [
        (r["name"], r["formula"]) for r in sql("x_query_filters", name=name)]
    definition = next(r for r in rows if r["role"] == "component")["definition"]
    assert definition["info_provider"] == sql("x_query_provider", name=name)[0]["provider"]
    variables = [s for s in definition.get("sub_components", []) if s["kind"] == "Variable"]
    assert [(v["technical_name"], v["info_object"]) for v in variables] == [
        (r["name"], r["info_object"]) for r in sql("x_query_variables", name=name)]


@pytest.mark.parametrize("name", QUERIES)
def test_provider_is_an_edge_end(sql, mcp, name):
    edges = mcp.tool("catalog_edges", {"id": sql.id_of(name), "direction": "in",
                                       "max_results": 500})["edges"]
    provider = sql("x_query_provider", name=name)[0]["provider"]
    feeds = {e["from_technical_name"]: e["from_id"] for e in edges
             if e["kind"] in ("xref", "elem-provider", "lineage")}
    assert feeds == {provider: sql.id_of(provider)}


@browser.browser_test
@pytest.mark.parametrize("name", QUERIES)
def test_query_on_screen(sql, page, name):  # noqa: F811
    lines = browser.text(page(name), actions=[{"wait": "ROWS, COLUMNS, FREE CHARACTERISTICS"}])
    for row in sql("x_query_axes", name=name):
        assert row["name"] in lines, row
    for row in sql("x_query_filters", name=name):
        assert row["formula"] in lines, row
    for row in sql("x_query_keyfigures", name=name):
        assert row["name"] in lines and row["formula"] in lines, row
    for row in sql("x_query_variables", name=name):
        assert row["name"] in lines, row


@browser.browser_test
def test_the_provider_navigates(sql, page):  # noqa: F811
    wanted = f"navigated {sql.id_of('ZSDC01')}"
    lines = browser.text(page("ZQ_SALES_OVERVIEW"), actions=[
        {"wait": "Provider"}, {"click": "ZSDC01"}, {"wait": wanted}])
    assert wanted in lines
