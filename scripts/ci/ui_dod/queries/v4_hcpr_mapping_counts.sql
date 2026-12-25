SELECT t.node, t.input, count(*) AS n FROM bw_hcpr_mappings t JOIN entities e ON e.id = t.entity_id WHERE e.technical_name = $name GROUP BY t.node, t.input ORDER BY t.node, t.input
