-- The entities of a lineage picture: the start and everything on its data flow within
-- $max_depth hops, up and/or down ($direction: up | down | both). $id: entity id.
WITH RECURSIVE kinds AS (
  SELECT unnest(['lineage', 'field_mapping', 'uses', 'xref', 'elem-provider', 'hcpr_input']) AS kind),
down(id, depth) AS (
  SELECT to_id, 1 FROM edges WHERE from_id = $id AND $direction <> 'up' AND kind IN (SELECT kind FROM kinds)
  UNION
  SELECT e.to_id, f.depth + 1 FROM edges e JOIN down f ON e.from_id = f.id
   WHERE e.kind IN (SELECT kind FROM kinds) AND f.depth < $max_depth),
up(id, depth) AS (
  SELECT from_id, 1 FROM edges WHERE to_id = $id AND $direction <> 'down' AND kind IN (SELECT kind FROM kinds)
  UNION
  SELECT e.from_id, f.depth + 1 FROM edges e JOIN up f ON e.to_id = f.id
   WHERE e.kind IN (SELECT kind FROM kinds) AND f.depth < $max_depth),
reached AS (
  SELECT $id AS id, 0 AS depth
  UNION ALL SELECT id, depth FROM down
  UNION ALL SELECT id, depth FROM up)
SELECT t.id, t.technical_name, t.object_type, t.display_name, min(r.depth) AS depth
  FROM reached r JOIN entities t ON t.id = r.id
 GROUP BY ALL
 ORDER BY depth, t.technical_name;
