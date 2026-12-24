-- The fields table of the entity page: the cells as shown. A BW field without a length states its
-- precision in the annotations (CURR(17,2)).
SELECT f.name,
       f.is_key,
       coalesce(replace(f.role, '_', ' '), '') AS role,
       coalesce(
         f.data_type
         || coalesce('(' || coalesce(f.length, TRY_CAST(json_extract(f.annotations, '$.precision') AS INTEGER))
                         || coalesce(',' || nullif(f.decimals, 0), '') || ')', ''),
         '') AS type,
       coalesce(f.description, '') AS description
FROM fields f JOIN entities e ON e.id = f.entity_id
WHERE e.technical_name = $name ORDER BY f.name
