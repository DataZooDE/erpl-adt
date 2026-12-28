SELECT t.start_type, t.start_date, t.start_time, t.repeats_every, t.step_count
FROM bw_chain_settings t JOIN entities e ON e.id = t.entity_id WHERE e.technical_name = $name
