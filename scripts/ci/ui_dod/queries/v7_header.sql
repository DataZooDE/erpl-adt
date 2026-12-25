-- The entity the Relationships view is about.
SELECT technical_name, display_name, domain, object_type FROM entities WHERE technical_name = $name;
