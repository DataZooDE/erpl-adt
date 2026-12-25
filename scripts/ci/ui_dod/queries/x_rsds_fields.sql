SELECT t.name, t.data_type, t.conversion_routine, t.transfer FROM bw_rsds_fields t JOIN entities e ON e.id = t.entity_id WHERE e.technical_name = $name ORDER BY t.ordinal
