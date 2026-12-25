SELECT system_sid, domain, package_or_infoarea, changed_by, changed_at, extracted_at
FROM entities WHERE technical_name = $name;
