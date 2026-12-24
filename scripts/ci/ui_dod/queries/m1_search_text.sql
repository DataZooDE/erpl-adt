-- What a plain word finds: the entities that name it.
SELECT id, technical_name, display_name FROM entities
WHERE technical_name ILIKE '%' || $text || '%' OR display_name ILIKE '%' || $text || '%'
ORDER BY technical_name;
