SELECT f.name, f.role, f.data_type FROM fields f
JOIN entities e ON e.id = f.entity_id WHERE e.technical_name = $name ORDER BY f.name
