-- The steps of one field's way, up and/or down ($direction: up | down | both) within
-- $max_depth hops: each step is a field mapping entry of a lineage or CompositeProvider input
-- edge, from "<entity id>#<field>" to "<entity id>#<field>". $id: entity id, $field: field.
WITH RECURSIVE mapped AS (
  SELECT e.from_id, e.to_id, m->>'from_field' AS from_field, m->>'to_field' AS to_field
    FROM edges e, unnest(CAST(e.field_mapping AS JSON[])) AS t(m)
   WHERE e.kind IN ('lineage', 'hcpr_input') AND e.field_mapping IS NOT NULL
     AND coalesce(m->>'from_field', '') <> '' AND coalesce(m->>'to_field', '') <> ''),
up(entity, field, step_from, step_to, depth) AS (
  SELECT m.from_id, m.from_field, m.from_id || '#' || m.from_field, $id || '#' || $field, 1
    FROM mapped m WHERE m.to_id = $id AND m.to_field = $field AND $direction <> 'down'
  UNION
  SELECT m.from_id, m.from_field, m.from_id || '#' || m.from_field, u.entity || '#' || u.field,
         u.depth + 1
    FROM mapped m JOIN up u ON m.to_id = u.entity AND m.to_field = u.field
   WHERE u.depth < $max_depth),
down(entity, field, step_from, step_to, depth) AS (
  SELECT m.to_id, m.to_field, $id || '#' || $field, m.to_id || '#' || m.to_field, 1
    FROM mapped m WHERE m.from_id = $id AND m.from_field = $field AND $direction <> 'up'
  UNION
  SELECT m.to_id, m.to_field, d.entity || '#' || d.field, m.to_id || '#' || m.to_field,
         d.depth + 1
    FROM mapped m JOIN down d ON m.from_id = d.entity AND m.from_field = d.field
   WHERE d.depth < $max_depth)
SELECT DISTINCT step_from, step_to FROM (SELECT step_from, step_to FROM up
                                          UNION ALL SELECT step_from, step_to FROM down)
 ORDER BY ALL;
