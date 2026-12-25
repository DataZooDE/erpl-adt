-- The data flow edges out of the objects of the chain.
SELECT f.technical_name AS "from", t.technical_name AS "to", e.kind
  FROM edges e
  JOIN entities f ON f.id = e.from_id
  JOIN entities t ON t.id = e.to_id
 WHERE e.kind IN ('lineage', 'hcpr_input', 'xref', 'elem-provider')
 ORDER BY 1, 2, 3;
