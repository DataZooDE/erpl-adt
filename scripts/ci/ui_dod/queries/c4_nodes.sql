-- The nodes of catalog_lineage_diagram on one side of $id with their nearest
-- depth (negative upstream). `uses` from a function module is a dependency, not
-- a data flow. $id: entity id, $max_depth: hops, $up: against the edges.
WITH RECURSIVE flow AS (
  SELECT e.from_id, e.to_id FROM edges e LEFT JOIN entities f ON f.id = e.from_id
   WHERE e.kind IN ('lineage', 'field_mapping', 'uses', 'xref', 'elem-provider', 'hcpr_input')
     AND NOT (e.kind = 'uses' AND coalesce(f.object_type, '') = 'FUGR/FF')),
walk(id, depth) AS (
  SELECT $id, 0
  UNION
  SELECT CASE WHEN $up THEN e.from_id ELSE e.to_id END, w.depth + 1
    FROM walk w JOIN flow e ON CASE WHEN $up THEN e.to_id ELSE e.from_id END = w.id
   WHERE w.depth < $max_depth)
SELECT w.id, coalesce(t.technical_name, w.id) AS technical_name,
       coalesce(t.object_type, '') AS object_type,
       min(w.depth) * CASE WHEN $up THEN -1 ELSE 1 END AS depth
  FROM walk w LEFT JOIN entities t ON t.id = w.id
 GROUP BY ALL
 ORDER BY min(w.depth), technical_name, w.id;
