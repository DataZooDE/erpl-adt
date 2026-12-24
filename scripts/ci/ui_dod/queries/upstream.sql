-- Everything that feeds into an entity: the data flow edges catalog_lineage
-- follows with direction "up", nearest first. $id: entity id, $max_depth: hops.
WITH RECURSIVE kinds AS (
  SELECT unnest(['lineage', 'field_mapping', 'uses', 'xref', 'elem-provider', 'hcpr_input']) AS kind),
flow(from_id, depth) AS (
  SELECT from_id, 1 FROM edges WHERE to_id = $id AND kind IN (SELECT kind FROM kinds)
  UNION
  SELECT e.from_id, f.depth + 1 FROM edges e JOIN flow f ON e.to_id = f.from_id
   WHERE e.kind IN (SELECT kind FROM kinds) AND f.depth < $max_depth)
SELECT t.technical_name, min(f.depth) AS depth
  FROM flow f JOIN entities t ON t.id = f.from_id
 GROUP BY t.technical_name
 ORDER BY depth, t.technical_name;
