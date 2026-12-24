SELECT json_extract_string(v, '$.technical_name') AS name, json_extract_string(v, '$.info_object') AS info_object,
       json_extract_string(v, '$.description.value') AS description,
       json_extract_string(v, '$.input_type') AS input_type, json_extract_string(v, '$.proc_type') AS proc_type
FROM (SELECT unnest(CAST(json_extract(t.definition, '$.sub_components') AS JSON[])) AS v FROM bw_query_components t JOIN entities e ON e.id = t.entity_id WHERE e.technical_name = $name AND t.role = 'component')
WHERE json_extract_string(v, '$.kind') = 'Variable'
