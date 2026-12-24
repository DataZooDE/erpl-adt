SELECT f.name, f.formula FROM fields f JOIN entities e ON e.id = f.entity_id
WHERE e.technical_name = $name AND f.formula IS NOT NULL AND f.formula <> ''
ORDER BY f.name;
