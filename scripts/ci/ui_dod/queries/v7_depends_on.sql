-- What $name depends on, with the other end's names (NULL: not in the catalog).
-- A data flow edge (from -> to: the data moves) makes `to` depend on `from`;
-- every other edge makes `from` depend on `to`.
WITH directed AS (
  SELECT e.kind, e.from_id, e.to_id,
         e.kind IN ('hcpr_input', 'lineage', 'field_mapping', 'xref', 'elem-provider')
         OR (e.kind = 'uses' AND coalesce(o.object_type, '') <> 'FUGR/FF') AS flow
  FROM edges e LEFT JOIN entities o ON o.id = e.from_id),
dependency AS (  -- user_id depends on used_id
  SELECT kind, flow, if(flow, to_id, from_id) AS user_id, if(flow, from_id, to_id) AS used_id
  FROM directed)
SELECT DISTINCT d.flow, d.kind, o.technical_name AS other_technical_name, o.object_type AS other_object_type,
       o.display_name AS other_display_name
FROM dependency d
JOIN entities s ON s.id = d.user_id
LEFT JOIN entities o ON o.id = d.used_id
WHERE s.technical_name = $name
-- The data flow comes first.
ORDER BY d.flow DESC, other_technical_name, d.kind;
