# BW test fixtures: where they come from

No customer data is in here. Keep it that way: capture only from a developer
trial, and only SAP-delivered content or objects made for the test.

| Files | Origin |
|---|---|
| `live_*` | Answers captured from a local A4H ABAP developer trial, read only, with `scripts/capture_bw_fixture.sh`. Some are trimmed (`*_trimmed`). `live_query_*_parsed_*.json` are parser output for the query capture next to them. |
| `live_hcpr_ZSDC01.xml` | A CompositeProvider of a local demo package created on that trial (`$TMP`, InfoArea `ZPN_SD`, user `DEVELOPER`). The names (`ZSDC01`, `ZSDR01`, `ZCUSTOMER`, ...) are invented demo objects. It is not on a fresh trial, so it cannot be captured again elsewhere. |
| `schema/*_full.xml`, `schema/*_coverage.tsv` | Generated, not captured: one document per BW type that holds every element and attribute of SAP's schema (the BW modeling tools' EMF models, the backend's simple transformations for CompositeProviders and DataSources). The values are placeholders (`V0001`, `true`, `7`). `*_coverage.tsv` says, per path, what the readers made of it when the file was generated (`member`, `raw` = only in an `extra`/settings map, `lost`). See `docs/bw-rich-metadata-concept.md` §8. |
| `*_spec.xml` and the hand-written `bw_*.xml` | Written by hand after SAP's simple transformations (the shape of the documents the backend renders) or after `docs/bw-protocol-spec.md`. Used where the trial serves no such document (TRFN, DTP, RSDS, joins). |

The `live_*ZERPL*` files (`live_nodes_`, `live_xref_`, `live_rsds_`, `live_adso_`, `live_hcpr_`, `live_query_`) are the
demo flow of `scripts/a4h/create_lineage_flow.py`, captured from the A4H trial: InfoArea `ZERPL_LINEAGE`, invented
names. `live_xref_*_receive.xml` and `*_send.xml` are the where-used lists with `association=005` and `004`.

`live_dp_<TABLE>_ZERPL.xml` are data preview answers (`POST /sap/bc/adt/datapreview/freestyle`) for the BW tables of the
demo flow's transformation and DTP (`RSTRAN*`, `RSBKDTP*`), and `live_trfn_ZERPL_404.xml` / `live_dtpa_ZERPL_404.xml`
what A4H answers for the BW Modeling TRFN and DTPA routes, which it does not have. `RSTRAN*` hold an `M` and an `A`
version of the transformation.
