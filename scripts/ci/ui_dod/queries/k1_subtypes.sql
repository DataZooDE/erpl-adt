SELECT object_type, object_subtype, count(*) AS n FROM entities
WHERE object_subtype IS NOT NULL AND object_subtype <> ''
GROUP BY ALL ORDER BY ALL
