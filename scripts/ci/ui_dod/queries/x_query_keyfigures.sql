SELECT t.name, t.component_type, t.formula FROM bw_query_components t JOIN entities e ON e.id = t.entity_id WHERE e.technical_name = $name
  AND ((t.role = 'member' AND t.component_type IN ('selection', 'formula'))
       OR t.component_type IN ('RESTRICTEDMEASURE', 'CALCULATEDMEASURE'))
ORDER BY t.ordinal
