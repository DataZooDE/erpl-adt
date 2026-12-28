SELECT t.position, t.step_type, t.variant, json_extract_string(t.objects, '$[0].name') AS object,
       t.load_source, t.load_target, json_extract_string(t.after_success, '$[0].variant') AS after
FROM bw_chain_steps t JOIN entities e ON e.id = t.entity_id WHERE e.technical_name = $name ORDER BY t.ordinal
