SELECT t.model_type, t.activate_data, t.write_changelog, t.unique_records, t.direct_update, t.planning_mode,
       t.is_ncum, t.snapshot, t.cube_delta_only
FROM bw_adso_settings t JOIN entities e ON e.id = t.entity_id WHERE e.technical_name = $name
