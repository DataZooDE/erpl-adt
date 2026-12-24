SELECT display_name, domain, object_type, technical_name, package_or_infoarea
FROM entities WHERE technical_name = $name
