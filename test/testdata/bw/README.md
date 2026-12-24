# BW test fixtures: where they come from

No customer data is in here. Keep it that way: capture only from a developer
trial, and only SAP-delivered content or objects made for the test.

| Files | Origin |
|---|---|
| `live_*` | Answers captured from a local A4H ABAP developer trial, read only, with `scripts/capture_bw_fixture.sh`. Some are trimmed (`*_trimmed`). `live_query_*_parsed_*.json` are parser output for the query capture next to them. |
| `live_hcpr_ZSDC01.xml` | A CompositeProvider of a local demo package created on that trial (`$TMP`, InfoArea `ZPN_SD`, user `DEVELOPER`). The names (`ZSDC01`, `ZSDR01`, `ZCUSTOMER`, ...) are invented demo objects. It is not on a fresh trial, so it cannot be captured again elsewhere. |
| `*_spec.xml` and the hand-written `bw_*.xml` | Written by hand after SAP's simple transformations (the shape of the documents the backend renders) or after `docs/bw-protocol-spec.md`. Used where the trial serves no such document (TRFN, DTP, RSDS, joins). |
