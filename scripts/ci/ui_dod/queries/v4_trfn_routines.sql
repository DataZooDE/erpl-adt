SELECT t.kind, t.class_name, t.method, t.field FROM bw_trfn_routines t JOIN entities e ON e.id = t.entity_id WHERE e.technical_name = $name ORDER BY t.ordinal
