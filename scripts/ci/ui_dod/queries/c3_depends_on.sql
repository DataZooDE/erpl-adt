-- What $name refers to, with the far end's names (NULL: not in the catalog).
SELECT DISTINCT e.kind, t.technical_name AS to_technical_name, t.object_type AS to_object_type,
       t.display_name AS to_display_name
FROM edges e
JOIN entities f ON f.id = e.from_id
LEFT JOIN entities t ON t.id = e.to_id
WHERE f.technical_name = $name
ORDER BY e.kind, to_technical_name;
