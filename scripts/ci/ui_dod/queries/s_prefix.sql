-- Names that start with the text but are not it.
SELECT technical_name FROM entities
WHERE starts_with(lower(technical_name), lower($text)) AND lower(technical_name) <> lower($text)
ORDER BY technical_name;
