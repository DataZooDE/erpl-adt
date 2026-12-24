-- The sidebar's footer. "synced" is the end of the last run that read its whole scope
-- (catalog_stats cache_synced_at); a later partial run shows as the warning dot instead.
SELECT (SELECT max(version) FROM schema_version) AS schema_version,
       (SELECT count(*) FROM entities) AS entity_count,
       (SELECT strftime(finished_at, '%H:%M') FROM sync_runs WHERE (status = 'ok' OR (status = 'partial' AND manifest_json NOT LIKE '%"incomplete_scopes":["%'))
        ORDER BY started_at DESC, id DESC LIMIT 1) AS synced,
       (SELECT status FROM sync_runs ORDER BY started_at DESC, id DESC LIMIT 1) AS last_status;
