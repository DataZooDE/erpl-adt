-- The field rows of one lineage arrow: every entry of the field mappings of the data flow
-- edges from $from_id to $to_id. A row of the panel is a target field and a rule (else a
-- source field); a rule with several source fields is one row.
WITH entries AS (
  SELECT e.kind, m
    FROM edges e, unnest(CAST(e.field_mapping AS JSON[])) AS t(m)
   WHERE e.from_id = $from_id AND e.to_id = $to_id AND e.field_mapping IS NOT NULL
     AND e.kind IN ('hcpr_input', 'lineage', 'field_mapping', 'xref', 'elem-provider'))
SELECT kind, m->>'to_field' AS to_field,
       coalesce(m->>'rule', '=' || coalesce(m->>'from_field', '')) AS rule,
       list(DISTINCT m->>'from_field' ORDER BY m->>'from_field')
         FILTER (WHERE coalesce(m->>'from_field', '') <> '') AS from_fields
  FROM entries
 WHERE coalesce(m->>'to_field', '') <> ''
 GROUP BY ALL
 ORDER BY to_field, rule;
