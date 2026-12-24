SELECT t.node, t.input, t.target_field, t.source_field, t.constant, t.is_null
FROM bw_hcpr_mappings t JOIN entities e ON e.id = t.entity_id WHERE e.technical_name = $name ORDER BY t.node, t.input, t.ordinal
