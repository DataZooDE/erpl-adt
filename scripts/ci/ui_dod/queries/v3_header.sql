-- The header of the entity page. `curated` is isCurated (the pill), not the stats count.
SELECT e.id, e.display_name, e.domain, e.object_type, e.technical_name,
       strftime(e.extracted_at, '%Y-%m-%d %H:%M:%S') AS extracted_at,
       EXISTS (SELECT 1 FROM bw_unknown_parts u WHERE u.entity_id = e.id) AS incomplete,
       (e.biz_curated_by IS NOT NULL OR e.biz_curated_at IS NOT NULL) AS curated
FROM entities e WHERE e.technical_name = $name
