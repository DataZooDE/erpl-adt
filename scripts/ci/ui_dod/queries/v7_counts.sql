-- How many edges each dependency lens of $id has: what paging through it must add up to.
-- A data flow edge (from -> to: the data moves) makes `to` depend on `from`;
-- every other edge makes `from` depend on `to`.
WITH directed AS (
  SELECT e.kind, e.from_id, e.to_id,
         e.kind IN ('hcpr_input', 'lineage', 'field_mapping', 'xref', 'elem-provider')
         OR (e.kind = 'uses' AND coalesce(o.object_type, '') <> 'FUGR/FF') AS flow
  FROM edges e LEFT JOIN entities o ON o.id = e.from_id),
dependency AS (  -- user_id depends on used_id
  SELECT kind, if(flow, to_id, from_id) AS user_id, if(flow, from_id, to_id) AS used_id
  FROM directed)
SELECT count(*) FILTER (WHERE used_id = $id) AS used_by,
       count(*) FILTER (WHERE user_id = $id) AS depends_on
FROM dependency;
