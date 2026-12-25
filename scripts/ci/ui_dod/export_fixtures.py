#!/usr/bin/env python3
"""Record the payloads and the SQL answers of every case against the pinned catalog.

For each Case in cases/*.py:
  <name>.payload.json   {"case", "calls": [{"tool", "arguments", "structuredContent"}]}
                        (a tool error has "isError": true and "text" instead)
  <name>.expected.json  {<query key>: rows, <id key>: entity id}
both written to packages/erpl-adt-ui/test/fixtures (--out for elsewhere).

Usage: export_fixtures.py [--binary build/erpl-adt] [--out <dir>] [--only <case> ...]
"""

import argparse
import importlib.util
import json
import os
import shutil
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
sys.path.insert(0, str(HERE))

import fixture_catalog  # noqa: E402
import mcp_client  # noqa: E402
import sqlq  # noqa: E402

FIXTURES_DIR = REPO / "packages" / "erpl-adt-ui" / "test" / "fixtures"


def default_binary() -> Path:
    return Path(os.environ.get("ERPL_ADT_BINARY") or REPO / "build" / "erpl-adt").resolve()


def pin(db: Path, out_dir: Path) -> Path:
    """A copy of db with the sync's timestamps replaced (pin_clock.sql)."""
    out_dir.mkdir(parents=True, exist_ok=True)
    pinned = out_dir / "pinned.duckdb"
    shutil.copy(db, pinned)
    sqlq.cli(pinned, (HERE / "pin_clock.sql").read_text(), readonly=False)
    return pinned


def load_cases() -> list:
    cases = []
    for path in sorted((HERE / "cases").glob("*.py")):
        spec = importlib.util.spec_from_file_location(f"ui_dod_case_{path.stem}", path)
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        cases.extend(module.CASES)
    names = [c.name for c in cases]
    duplicates = sorted({n for n in names if names.count(n) > 1})
    if duplicates:
        raise ValueError(f"case names used twice: {duplicates}")
    return cases


def _resolve(value, sql: sqlq.Sql):
    if isinstance(value, str) and value.startswith("$id:"):
        return sql.id_of(value[len("$id:"):])
    if isinstance(value, dict):
        return {k: _resolve(v, sql) for k, v in value.items()}
    if isinstance(value, (list, tuple)):
        return [_resolve(v, sql) for v in value]
    return value


def _write(path: Path, data: dict) -> None:
    text = json.dumps(data, indent=1, sort_keys=True, ensure_ascii=False) + "\n"
    path.write_text(text, encoding="utf-8")


def export(binary: Path, pinned_db: Path, out_dir: Path = FIXTURES_DIR,
           only=None) -> None:
    cases = load_cases()
    if only:
        unknown = set(only) - {c.name for c in cases}
        if unknown:
            raise ValueError(f"no such case: {sorted(unknown)}")
        cases = [c for c in cases if c.name in only]
    out_dir.mkdir(parents=True, exist_ok=True)
    sql = sqlq.Sql(pinned_db)
    with mcp_client.serve_copy(binary, pinned_db) as server:
        for case in cases:
            calls = []
            for tool, arguments in case.calls:
                arguments = _resolve(arguments, sql)
                if tool == "catalog_get":
                    # As the UI kit asks: the default answer is cut for models.
                    arguments = {"sections": ["all"], **arguments}
                result = server.call(tool, arguments)
                record = {"tool": tool, "arguments": arguments}
                if result.get("isError"):
                    record.update(isError=True, text=result["content"][0]["text"])
                else:
                    record["structuredContent"] = result["structuredContent"]
                calls.append(record)
            expected = {key: sql.id_of(name) for key, name in case.ids.items()}
            for entry in case.queries:
                key, query_name, params = entry if len(entry) == 3 else (entry[0], *entry)
                if key in expected:
                    raise ValueError(f"case {case.name}: key {key!r} used twice")
                expected[key] = sql(query_name, **_resolve(params, sql))
            _write(out_dir / f"{case.name}.payload.json", {"case": case.name, "calls": calls})
            _write(out_dir / f"{case.name}.expected.json", expected)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--binary", type=Path, default=default_binary())
    parser.add_argument("--out", type=Path, default=FIXTURES_DIR)
    parser.add_argument("--only", nargs="+", help="export these cases only")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="ui-dod-export-") as scratch:
        db = fixture_catalog.build(args.binary.resolve(), Path(scratch))
        export(args.binary.resolve(), pin(db, Path(scratch)), args.out, only=args.only)
    return 0


if __name__ == "__main__":
    sys.exit(main())
