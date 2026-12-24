SELECT json_extract_string(t.definition, '$.info_provider') AS provider FROM bw_query_components t JOIN entities e ON e.id = t.entity_id WHERE e.technical_name = $name AND t.role = 'component'
