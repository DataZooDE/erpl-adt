SELECT id, status, added, changed, removed, unchanged FROM sync_runs
ORDER BY started_at DESC, id DESC;
