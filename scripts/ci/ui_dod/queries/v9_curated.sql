-- The business overlay of one entity, and whether it counts as curated by a steward.
SELECT biz_definition, biz_owner, biz_lob, biz_confidentiality,
       (biz_curated_by IS NOT NULL OR biz_curated_at IS NOT NULL) curated
FROM entities WHERE technical_name = $name;
