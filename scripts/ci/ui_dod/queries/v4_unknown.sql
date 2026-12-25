SELECT t.path, t.total FROM bw_unknown_parts t JOIN entities e ON e.id = t.entity_id WHERE e.technical_name = $name ORDER BY t.ordinal
