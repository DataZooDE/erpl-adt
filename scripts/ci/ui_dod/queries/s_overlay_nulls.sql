SELECT biz_definition IS NULL AS definition_null, biz_owner
FROM entities WHERE technical_name = $name;
