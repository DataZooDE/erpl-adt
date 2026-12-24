-- What $name refers to, one line per (kind, far end).
SELECT DISTINCT e.kind, t.technical_name, t.display_name
FROM edges e
JOIN entities f ON f.id = e.from_id
JOIN entities t ON t.id = e.to_id
WHERE f.technical_name = $name
ORDER BY t.technical_name, e.kind;
