# catalog_v4_duckdb143

A catalog file (schema version 4) written by an erpl-adt build that links
DuckDB 1.4.3: one `catalog sync` of the `scripts/ci/ui_dod` fixture server
(`fixture_catalog._sync`). `test/storage/test_duckdb_engine.cpp` checks that the
current build still opens it. Packed because a DuckDB file is mostly empty
blocks. It cannot be regenerated with a newer build: that writes a newer format.
