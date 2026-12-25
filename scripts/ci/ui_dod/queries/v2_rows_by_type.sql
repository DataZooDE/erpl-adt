SELECT technical_name, display_name, object_subtype FROM entities
WHERE domain = $domain AND object_type = $type ORDER BY technical_name;
