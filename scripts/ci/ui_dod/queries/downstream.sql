-- Everything an entity feeds into: the data flow edges catalog_lineage follows,
-- nearest first. $id: entity id, $max_depth: hops (the tool's default is 5).
WITH RECURSIVE kinds AS (
  SELECT unnest(['lineage', 'field_mapping', 'uses', 'xref', 'elem-provider', 'hcpr_input']) AS kind),
flow(to_id, depth) AS (
  SELECT to_id, 1 FROM edges WHERE from_id = $id AND kind IN (SELECT kind FROM kinds)
  UNION
  SELECT e.to_id, f.depth + 1 FROM edges e JOIN flow f ON e.from_id = f.to_id
   WHERE e.kind IN (SELECT kind FROM kinds) AND f.depth < $max_depth)
SELECT t.technical_name, min(f.depth) AS depth
  FROM flow f JOIN entities t ON t.id = f.to_id
 GROUP BY t.technical_name
 ORDER BY depth, t.technical_name;
