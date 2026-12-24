-- The queries on one InfoProvider.
SELECT DISTINCT q.technical_name
  FROM edges e
  JOIN entities p ON p.id = e.from_id AND p.technical_name = $provider
  JOIN entities q ON q.id = e.to_id AND q.object_type = 'ELEM'
 ORDER BY 1;
