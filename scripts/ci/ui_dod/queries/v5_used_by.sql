-- What refers to $name, one line per (kind, near end).
SELECT DISTINCT e.kind, f.technical_name, f.display_name
FROM edges e
JOIN entities t ON t.id = e.to_id
JOIN entities f ON f.id = e.from_id
WHERE t.technical_name = $name
ORDER BY f.technical_name, e.kind;
