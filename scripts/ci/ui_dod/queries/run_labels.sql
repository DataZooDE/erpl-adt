-- The text a sync run is summed up with: non-zero counts, "No changes" if none.
SELECT id, status, scope,
       coalesce(nullif(concat_ws(' · ',
         CASE WHEN changed   > 0 THEN changed   || ' changed'   END,
         CASE WHEN added     > 0 THEN added     || ' added'     END,
         CASE WHEN removed   > 0 THEN removed   || ' removed'   END,
         CASE WHEN unchanged > 0 THEN unchanged || ' unchanged' END), ''), 'No changes') AS label
FROM sync_runs ORDER BY started_at DESC, id DESC;
