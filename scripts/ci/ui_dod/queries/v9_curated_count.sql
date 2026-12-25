-- What catalog_stats calls curated (not the same predicate as the pill).
SELECT count(*) AS n FROM entities WHERE biz_definition IS NOT NULL;
