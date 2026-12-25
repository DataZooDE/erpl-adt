SELECT t.node, t.node_type FROM bw_hcpr_nodes t JOIN entities e ON e.id = t.entity_id WHERE e.technical_name = $name ORDER BY t.ordinal
