"""Catalog search, against SQL: names first, then prefixes, texts, curation and typos."""

import mcp_client
import sqlq

NAME = "0D_FC_PRICE"


def search(server, query, **arguments):
    return server.tool("catalog_search", {"query": query, **arguments})


def names(server, query, **arguments):
    return [h["technical_name"] for h in search(server, query, **arguments)["hits"]]


def test_every_entity_is_first_for_its_technical_name(sql, mcp):
    for row in sql("s_entities"):
        for query in (row["technical_name"], row["technical_name"].lower()):
            top = search(mcp, query)["hits"][0]
            assert top["technical_name"] == row["technical_name"], query


def test_names_with_the_prefix_come_next(sql, mcp):
    checked = 0
    for row in sql("s_entities"):
        prefix = row["technical_name"][:-1]
        if len(prefix) < 3:
            continue
        want = [r["technical_name"] for r in sql("s_prefix", text=prefix)]
        got = names(mcp, prefix, max_results=500)
        exact = [n for n in got if n.lower() == prefix.lower()]
        assert got[len(exact):len(exact) + len(want)] == want, prefix
        checked += 1
    assert checked


def test_a_word_of_a_field_description_finds_the_object(sql, mcp):
    rows = sql("s_field_words")
    assert rows
    for row in rows:
        ids = [h["id"] for h in search(mcp, row["word"], max_results=500)["hits"]]
        assert row["entity_id"] in ids, row["word"]


def test_hits_say_their_type_subtype_and_curation(sql, mcp):
    want = {r["id"]: r for r in sql("s_entities")}
    hits = search(mcp, "", max_results=500)["hits"]
    assert len(hits) == len(want)
    for hit in hits:
        row = want[hit["id"]]
        assert (hit["object_type"], hit.get("object_subtype"), hit["curated"]) == (
            row["object_type"], row["object_subtype"], row["curated"])


def test_a_typo_finds_the_name(mcp):
    assert NAME in names(mcp, "0D_FC_PRIEC")


def test_curation_is_found_after_annotate_and_gone_after_clearing(erpl_binary, fixture_db, sql):
    entity = sql.id_of(NAME)
    with mcp_client.serve_copy(erpl_binary, fixture_db) as server:
        assert names(server, "haberdashery") == []
        server.tool("catalog_annotate", {"id": entity, "definition": "Haberdashery turnover",
                                         "owner": "Millinery"})
        assert names(server, "haberdashery") == [NAME]
        assert names(server, "millinery") == [NAME]
        assert search(server, "", curated_only=True)["hits"][0]["curated"] is True
        server.tool("catalog_annotate", {"id": entity, "definition": ""})
        assert names(server, "haberdashery") == []
        server.stop()
        assert sqlq.Sql(server.db)("s_overlay_nulls", name=NAME) == [
            {"definition_null": True, "biz_owner": "Millinery"}]


def test_pages_and_type_counts_agree(mcp):
    for query in ("price", "sales", "0D_FC", "0D_FC_PRIEC"):
        whole = names(mcp, query, max_results=500)
        paged, cursor = [], 0
        while cursor is not None:
            page = search(mcp, query, max_results=2, cursor=cursor)
            paged += [h["technical_name"] for h in page["hits"]]
            cursor = page["next_cursor"]
        assert paged == whole, query
        types = mcp.tool("catalog_object_types", {"query": query})["types"]
        assert sum(t["count"] for t in types) == len(whole), query
