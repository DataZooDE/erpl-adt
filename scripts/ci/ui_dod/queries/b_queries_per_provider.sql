-- The queries (ELEM) on every InfoProvider. A query's edge from its provider is
-- lineage when it carries the fields the query reads, xref or elem-provider otherwise.
SELECT p.technical_name AS provider, count(DISTINCT q.id) AS queries
  FROM edges e
  JOIN entities p ON p.id = e.from_id
  JOIN entities q ON q.id = e.to_id AND q.object_type = 'ELEM'
 WHERE e.kind IN ('xref', 'elem-provider', 'lineage')
 GROUP BY p.technical_name
 ORDER BY p.technical_name;
