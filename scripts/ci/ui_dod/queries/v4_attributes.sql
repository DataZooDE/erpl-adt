SELECT t.attribute_iobj, t.attr_type, t.time_dependent, t.nav_name
FROM bw_iobj_attributes t JOIN entities e ON e.id = t.entity_id WHERE e.technical_name = $name ORDER BY t.ordinal
