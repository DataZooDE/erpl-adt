-- The predicates of DuckDbCatalogStore::Stats().
SELECT (SELECT count(*) FROM entities) AS entity_count,
       (SELECT count(*) FROM fields) AS field_count,
       (SELECT count(*) FROM edges) AS edge_count,
       (SELECT count(*) FROM edges WHERE resolution != 'resolved') AS unresolved_edge_count,
       (SELECT count(*) FROM entities WHERE biz_definition IS NOT NULL) AS curated_entity_count;
