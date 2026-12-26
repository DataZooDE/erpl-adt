-- What a catalog holds of the A4H demo flow (InfoArea ZERPL_LINEAGE) to rebuild query ZERPL_Q_SALES, hop by hop:
--   DataSource ZERPL_DS_SALES > transformation > DTP > ADSO ZERPL_SAL > CompositeProvider ZERPL_HCPR > query.
-- One row per item: how many rows the catalog has, and `ok`, `MISSING` or `not on A4H` (what the system
-- cannot give, with the reason). Run against a catalog synced with --infoarea ZERPL_LINEAGE:
--   duckdb -readonly catalog.duckdb -f scripts/ci/zerpl_completeness.sql
WITH
ids AS (
    SELECT object_type, technical_name, id FROM entities
    WHERE (object_type, technical_name) IN (('RSDS', 'ZERPL_DS_SALES'), ('TRFN', '0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG'),
                                            ('DTPA', 'DTP_04TFNXDAAVGWBNWRLUQWMB4A1'), ('ADSO', 'ZERPL_SAL'),
                                            ('HCPR', 'ZERPL_HCPR'), ('ELEM', 'ZERPL_Q_SALES'))
),
id AS (SELECT object_type, max(id) AS id FROM ids GROUP BY ALL),
rsds AS (SELECT id FROM id WHERE object_type = 'RSDS'),
trfn AS (SELECT id FROM id WHERE object_type = 'TRFN'),
dtp AS (SELECT id FROM id WHERE object_type = 'DTPA'),
adso AS (SELECT id FROM id WHERE object_type = 'ADSO'),
hcpr AS (SELECT id FROM id WHERE object_type = 'HCPR'),
query AS (SELECT id FROM id WHERE object_type = 'ELEM'),
-- A lineage edge with a field mapping between two hops, and the fields it maps.
flow(item, from_id, to_id) AS (
    SELECT 'RSDS > TRFN', (SELECT id FROM rsds), (SELECT id FROM trfn) UNION ALL
    SELECT 'TRFN > ADSO', (SELECT id FROM trfn), (SELECT id FROM adso) UNION ALL
    SELECT 'ADSO > HCPR', (SELECT id FROM adso), (SELECT id FROM hcpr) UNION ALL
    SELECT 'HCPR > QUERY', (SELECT id FROM hcpr), (SELECT id FROM query)
),
checks(hop, item, n, missing_note) AS (
    SELECT '0 objects', 'entities of the flow (6 expected)', (SELECT count(*) FROM id), NULL UNION ALL

    SELECT '1 RSDS', 'fields with type', (SELECT count(*) FROM bw_rsds_fields WHERE entity_id = (SELECT id FROM rsds)
                                          AND data_type IS NOT NULL), NULL UNION ALL
    SELECT '1 RSDS', 'settings (source system, adapter)', (SELECT count(*) FROM bw_rsds_settings
                                                          WHERE entity_id = (SELECT id FROM rsds)), NULL UNION ALL

    SELECT '2 TRFN', 'settings (source, target)', (SELECT count(*) FROM bw_trfn_settings
                                                   WHERE entity_id = (SELECT id FROM trfn)), NULL UNION ALL
    SELECT '2 TRFN', 'source fields', (SELECT count(*) FROM bw_trfn_fields WHERE entity_id = (SELECT id FROM trfn)
                                       AND side = 'source'), NULL UNION ALL
    SELECT '2 TRFN', 'target fields', (SELECT count(*) FROM bw_trfn_fields WHERE entity_id = (SELECT id FROM trfn)
                                       AND side = 'target'), NULL UNION ALL
    SELECT '2 TRFN', 'rules with a type', (SELECT count(*) FROM bw_trfn_rules WHERE entity_id = (SELECT id FROM trfn)
                                           AND rule_type IS NOT NULL), NULL UNION ALL
    SELECT '2 TRFN', 'rules with source and target fields',
           (SELECT count(*) FROM bw_trfn_rules WHERE entity_id = (SELECT id FROM trfn)
            AND len(target_fields) > 0), NULL UNION ALL
    SELECT '2 TRFN', 'routines (start/end/expert/field) with source',
           (SELECT count(*) FROM bw_trfn_routines WHERE entity_id = (SELECT id FROM trfn) AND abap_source IS NOT NULL),
           'none in this transformation: every rule is direct, time or conversion' UNION ALL
    SELECT '2 TRFN', 'fields of the structures beyond those the rules use', NULL,
           'not on A4H: no BW Modeling TRFN resource (404); RSTRANFIELD has the rule fields only' UNION ALL

    SELECT '3 DTP', 'source, target, extraction mode, settings',
           (SELECT count(*) FROM bw_dtp_settings WHERE entity_id = (SELECT id FROM dtp)
            AND source_name IS NOT NULL AND target_name IS NOT NULL AND request_selection_mode IS NOT NULL), NULL UNION ALL
    SELECT '3 DTP', 'filters', (SELECT count(*) FROM bw_dtp_filters WHERE entity_id = (SELECT id FROM dtp)),
           'not on A4H: no BW Modeling DTPA resource (404); the filter is in the compressed cluster RSBKCMD' UNION ALL

    SELECT '4 ADSO', 'fields with type', (SELECT count(*) FROM bw_provider_fields WHERE entity_id = (SELECT id FROM adso)
                                          AND data_type IS NOT NULL), NULL UNION ALL
    SELECT '4 ADSO', 'key fields', (SELECT count(*) FROM bw_provider_fields WHERE entity_id = (SELECT id FROM adso)
                                    AND is_key), NULL UNION ALL
    SELECT '4 ADSO', 'settings (model type, activation, change log)',
           (SELECT count(*) FROM bw_adso_settings WHERE entity_id = (SELECT id FROM adso)), NULL UNION ALL

    SELECT '5 HCPR', 'inputs', (SELECT count(*) FROM bw_hcpr_inputs WHERE entity_id = (SELECT id FROM hcpr)), NULL UNION ALL
    SELECT '5 HCPR', 'field mappings', (SELECT count(*) FROM bw_hcpr_mappings WHERE entity_id = (SELECT id FROM hcpr)),
           NULL UNION ALL
    SELECT '5 HCPR', 'fields', (SELECT count(*) FROM bw_provider_fields WHERE entity_id = (SELECT id FROM hcpr)), NULL
    UNION ALL

    SELECT '6 QUERY', 'rows', (SELECT count(*) FROM bw_query_components WHERE entity_id = (SELECT id FROM query)
                               AND role = 'rows'), NULL UNION ALL
    SELECT '6 QUERY', 'columns', (SELECT count(*) FROM bw_query_components WHERE entity_id = (SELECT id FROM query)
                                  AND role = 'columns'), NULL UNION ALL
    SELECT '6 QUERY', 'key figures', (SELECT count(*) FROM bw_query_components WHERE entity_id = (SELECT id FROM query)
                                      AND role = 'key_figure'), NULL UNION ALL
    SELECT '6 QUERY', 'free characteristics', (SELECT count(*) FROM bw_query_components
                                               WHERE entity_id = (SELECT id FROM query) AND role = 'free'),
           'none in this query' UNION ALL
    SELECT '6 QUERY', 'filters', (SELECT count(*) FROM bw_query_components WHERE entity_id = (SELECT id FROM query)
                                  AND role = 'filter'), 'none in this query' UNION ALL
    SELECT '6 QUERY', 'variables', (SELECT count(*) FROM entities e JOIN edges g ON g.to_id = e.id
                                    WHERE g.from_id = (SELECT id FROM query) AND e.object_subtype = 'VAR'),
           'none in this query'
),
edge_checks AS (
    SELECT '7 edges' AS hop, 'fields mapped ' || f.item AS item,
           (SELECT max(json_array_length(e.field_mapping::JSON)) FROM edges e
            WHERE e.from_id = f.from_id AND e.to_id = f.to_id AND e.kind IN ('lineage', 'hcpr_input')
              AND e.field_mapping IS NOT NULL AND e.field_mapping <> '') AS n,
           NULL AS missing_note
    FROM flow f
)
SELECT hop, item, n,
       CASE WHEN coalesce(n, 0) > 0 THEN 'ok'
            WHEN missing_note LIKE 'not on A4H%' THEN 'not on A4H'
            WHEN missing_note IS NOT NULL THEN 'none'
            ELSE 'MISSING' END AS status,
       CASE WHEN coalesce(n, 0) > 0 THEN NULL ELSE missing_note END AS note
FROM (SELECT * FROM checks UNION ALL SELECT * FROM edge_checks)
ORDER BY hop, item;
