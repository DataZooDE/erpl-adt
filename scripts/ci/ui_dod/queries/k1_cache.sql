SELECT (SELECT max(version) FROM schema_version) AS schema_version,
       (SELECT count(*) FROM entities) AS entity_count,
       (SELECT strftime(finished_at, '%Y-%m-%d %H:%M:%S') FROM sync_runs WHERE (status = 'ok' OR (status = 'partial' AND manifest_json NOT LIKE '%"incomplete_scopes":["%'))
        ORDER BY started_at DESC, id DESC LIMIT 1) AS synced_at
