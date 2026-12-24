SELECT t.name, t.formula,
       CASE json_extract_string(t.attributes, '$.usageType') WHEN 'asFilter' THEN 'Fixed' ELSE 'Default' END AS kind
FROM bw_query_components t JOIN entities e ON e.id = t.entity_id WHERE e.technical_name = $name AND t.role = 'filter' AND t.formula IS NOT NULL ORDER BY t.ordinal
