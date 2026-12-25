-- The runs as the Sync status rows show them; their summary text is run_labels.sql.
SELECT id, status, scope, mode, strftime(finished_at, '%Y-%m-%d %H:%M') AS finished
FROM sync_runs ORDER BY started_at DESC, id DESC;
