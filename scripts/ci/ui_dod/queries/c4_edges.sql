-- The edges of catalog_lineage_diagram on one side of $id: every data flow edge
-- that leaves a node nearer than $max_depth, in the direction of the walk.
WITH RECURSIVE flow AS (
  SELECT e.from_id, e.to_id, e.kind FROM edges e LEFT JOIN entities f ON f.id = e.from_id
   WHERE e.kind IN ('lineage', 'field_mapping', 'uses', 'xref', 'elem-provider', 'hcpr_input')
     AND NOT (e.kind = 'uses' AND coalesce(f.object_type, '') = 'FUGR/FF')),
walk(id, depth) AS (
  SELECT $id, 0
  UNION
  SELECT CASE WHEN $up THEN e.from_id ELSE e.to_id END, w.depth + 1
    FROM walk w JOIN flow e ON CASE WHEN $up THEN e.to_id ELSE e.from_id END = w.id
   WHERE w.depth < $max_depth)
SELECT DISTINCT e.from_id, e.to_id, e.kind
  FROM flow e JOIN walk w ON w.id = CASE WHEN $up THEN e.to_id ELSE e.from_id END
 WHERE w.depth < $max_depth
 ORDER BY e.from_id, e.to_id, e.kind;
