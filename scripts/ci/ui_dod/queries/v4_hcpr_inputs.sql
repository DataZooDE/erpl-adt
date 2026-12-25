SELECT t.node, t.input, t.provider, t.provider_type, t.alias FROM bw_hcpr_inputs t JOIN entities e ON e.id = t.entity_id WHERE e.technical_name = $name ORDER BY t.node, t.ordinal
