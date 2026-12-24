SELECT i.exception_aggregation
FROM bw_infoobjects i JOIN entities e ON e.id = i.entity_id
WHERE e.technical_name = $name;
