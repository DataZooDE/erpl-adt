SELECT t.role AS axis, t.name FROM bw_query_components t JOIN entities e ON e.id = t.entity_id WHERE e.technical_name = $name AND t.role IN ('rows', 'columns', 'free') ORDER BY t.ordinal
