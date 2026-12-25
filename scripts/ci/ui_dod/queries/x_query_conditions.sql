SELECT json_extract_string(c, '$.tokens[0].operator') AS operator,
       json_extract_string(c, '$.tokens[0].from_value.value') AS value
FROM (SELECT unnest(CAST(json_extract(t.definition, '$.main_component.conditions') AS JSON[])) AS c FROM bw_query_components t JOIN entities e ON e.id = t.entity_id WHERE e.technical_name = $name AND t.role = 'component')
