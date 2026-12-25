-- What refers to $name, with the near end's names (NULL: not in the catalog).
SELECT DISTINCT e.kind, f.technical_name AS from_technical_name, f.object_type AS from_object_type,
       f.display_name AS from_display_name
FROM edges e
JOIN entities t ON t.id = e.to_id
LEFT JOIN entities f ON f.id = e.from_id
WHERE t.technical_name = $name
ORDER BY e.kind, from_technical_name;
