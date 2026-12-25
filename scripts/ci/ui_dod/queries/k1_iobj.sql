SELECT i.iobj_type, i.aggregation, i.exception_aggregation, i.exception_ref_iobj, i.unit_iobj
FROM bw_infoobjects i JOIN entities e ON e.id = i.entity_id WHERE e.technical_name = $name
