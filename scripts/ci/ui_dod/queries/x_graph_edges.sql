-- The data flow edges between the entities of a lineage picture. $ids: their ids.
SELECT DISTINCT from_id, to_id, kind FROM edges
 WHERE list_contains($ids, from_id) AND list_contains($ids, to_id)
   AND kind IN ('lineage', 'field_mapping', 'uses', 'xref', 'elem-provider', 'hcpr_input')
 ORDER BY from_id, to_id, kind;
