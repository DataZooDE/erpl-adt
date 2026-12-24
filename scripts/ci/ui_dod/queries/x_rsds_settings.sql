SELECT t.source_system, t.rsds_type, t.delta_process, t.application_component,
       json_extract_string(t.adapter, '$.name') AS adapter,
       json_extract_string(t.segments, '$[0].technical_segment_info.psa_version') AS psa_version
FROM bw_rsds_settings t JOIN entities e ON e.id = t.entity_id WHERE e.technical_name = $name
