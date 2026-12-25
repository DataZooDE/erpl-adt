-- The calculated fields of $name: the rows of the Drivers lens.
SELECT f.name, f.formula
FROM fields f JOIN entities e ON e.id = f.entity_id
WHERE e.technical_name = $name AND coalesce(f.formula, '') <> ''
ORDER BY f.name;
