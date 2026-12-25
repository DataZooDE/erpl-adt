SELECT t.source_name, t.source_type, t.target_name, t.target_type FROM bw_trfn_settings t JOIN entities e ON e.id = t.entity_id WHERE e.technical_name = $name
