-- Rewrite every time the sync stamped, so recorded payloads do not differ from
-- one build of the fixture to the next. Times read from BW stay.
UPDATE entities SET extracted_at = TIMESTAMP '2026-12-24 09:00:00';
UPDATE edges SET extracted_at = TIMESTAMP '2026-12-24 09:00:00';
UPDATE schema_version SET applied_at = TIMESTAMP '2026-12-24 09:00:00';
CREATE TEMP TABLE pinned_runs AS
  SELECT id, row_number() OVER (ORDER BY started_at, id) AS n FROM sync_runs;
UPDATE sync_runs SET
  id = 'sync-pinned-' || p.n,
  started_at = TIMESTAMP '2026-12-24 09:00:00' + INTERVAL 5 MINUTE * (p.n - 1),
  finished_at = TIMESTAMP '2026-12-24 09:00:00' + INTERVAL 5 MINUTE * (p.n - 1)
FROM pinned_runs p WHERE sync_runs.id = p.id;
UPDATE sync_checkpoint SET started_at = TIMESTAMP '2026-12-24 09:10:00',
  updated_at = TIMESTAMP '2026-12-24 09:10:00';
UPDATE sync_checkpoint_items SET completed_at = TIMESTAMP '2026-12-24 09:10:00';
CHECKPOINT;
