SELECT array_to_string(CAST(json(t.target_fields) AS VARCHAR[]), ', ') AS targets,
       array_to_string(CAST(json(t.source_fields) AS VARCHAR[]), ', ') AS sources,
       coalesce(t.kind, t.rule_type) AS rule
FROM bw_trfn_rules t JOIN entities e ON e.id = t.entity_id WHERE e.technical_name = $name ORDER BY t.ordinal
