# duckdb overlay port

DuckDB 2.0.1; the pinned vcpkg baseline only has 1.4.3. erpl-adt needs 2.x so
that extensions built for it (anofox_visualization) load at run time.

Derived from the upstream vcpkg `duckdb` port:

- static linkage only; `excel`, `httpfs` and `iceberg` features dropped (they
  pin out-of-tree sources and erpl-adt uses none of them);
- `json` and `icu`, which 2.0 links by default, are linked only as features, as
  in the 1.4.3 build;
- `vcpkg-static.diff`: the MSVC runtime comes from the triplet, only
  `duckdb_static` is built and installed, and the linked extensions and
  capabilities travel with it.

A program that links it calls `duckdb_register_static_extensions()` before it
opens a database; without that there is no `core_functions`, `parquet`,
INSTALL or LOAD.

To update: bump `version`, set the SHA512 of the release tarball and check that
the patch still applies.
