SELECT domain, object_type, object_subtype, count(*) AS n FROM entities
WHERE object_subtype IS NOT NULL GROUP BY ALL ORDER BY ALL;
