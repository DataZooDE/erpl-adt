SELECT id, technical_name, object_type, object_subtype,
       (biz_curated_by IS NOT NULL OR biz_curated_at IS NOT NULL) curated
FROM entities ORDER BY technical_name, id;
