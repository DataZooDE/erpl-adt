-- The sidebar's DOMAINS: every domain it lists, also the ones without entities.
SELECT d.domain, coalesce(c.n, 0) AS n
FROM (VALUES (1, 'ABAP'), (2, 'DDIC'), (3, 'CDS'), (4, 'BW')) d(pos, domain)
LEFT JOIN (SELECT domain, count(*) AS n FROM entities GROUP BY domain) c ON c.domain = d.domain
ORDER BY d.pos;
