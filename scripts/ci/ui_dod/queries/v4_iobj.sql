SELECT t.iobj_type, t.aggregation, t.exception_aggregation, t.exception_ref_iobj, t.unit_iobj, t.fixed_unit,
       t.fixed_currency, t.decimals, t.inventory_type, t.inflow_iobj, t.outflow_iobj
FROM bw_infoobjects t JOIN entities e ON e.id = t.entity_id WHERE e.technical_name = $name
