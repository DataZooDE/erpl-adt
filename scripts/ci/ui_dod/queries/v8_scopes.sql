SELECT domain, package_or_infoarea AS scope, count(*) AS n
FROM entities WHERE package_or_infoarea IS NOT NULL GROUP BY ALL ORDER BY ALL;
