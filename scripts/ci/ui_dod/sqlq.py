"""SQL against a catalog file through the `duckdb` CLI (read-only).

The Python duckdb module is not used. The CLI must read files written by the
DuckDB that erpl-adt links (2.0.1), so it has to be 2.0 or newer.
"""

import json
import os
import re
import subprocess
from pathlib import Path

QUERIES = Path(__file__).resolve().parent / "queries"
_PARAM = re.compile(r"\$([A-Za-z_]\w*)")


def _literal(value) -> str:
    if value is None:
        return "NULL"
    if isinstance(value, bool):
        return "true" if value else "false"
    if isinstance(value, int):
        return str(value)
    if isinstance(value, str):
        return "'" + value.replace("'", "''") + "'"
    if isinstance(value, (list, tuple)):
        return "[" + ", ".join(_literal(v) for v in value) + "]"
    raise TypeError(f"cannot pass {type(value).__name__} to SQL")


def render(sql: str, params: dict) -> str:
    """Replace every $name with the quoted literal of params[name]."""
    return _PARAM.sub(lambda m: _literal(params[m.group(1)]), sql)


def cli(db: Path, sql: str, *, readonly: bool = True) -> str:
    # AI_AGENT makes the CLI print an "agent mode" banner.
    env = {k: v for k, v in os.environ.items() if k != "AI_AGENT"}
    command = ["duckdb", "-bail", "-json", str(db), "-c", sql]
    if readonly:
        command.insert(1, "-readonly")
    result = subprocess.run(command, capture_output=True, text=True, timeout=60, env=env)
    if result.returncode != 0:
        raise RuntimeError(f"duckdb failed on {db}: {result.stderr.strip()}\n{sql}")
    return result.stdout


def run(db: Path, sql: str) -> list[dict]:
    """The rows of one SELECT."""
    out = cli(db, sql)
    start = next((m.start() for m in re.finditer(r"^\[", out, re.MULTILINE)), None)
    if start is None or out[start:].strip() == "[{]":  # older CLIs print [{] for no rows
        return []
    return json.loads(out[start:])


def query(db: Path, sql: str, /, **params) -> list[dict]:
    return run(db, render(sql, params))


class Sql:
    """`sql("name", param=…)` runs queries/name.sql against one catalog file."""

    def __init__(self, db: Path):
        self.db = db

    def __call__(self, query_name: str, /, **params) -> list[dict]:
        return query(self.db, (QUERIES / f"{query_name}.sql").read_text(), **params)

    def id_of(self, technical_name: str) -> str:
        rows = query(self.db, "SELECT id FROM entities WHERE technical_name = $name",
                     name=technical_name)
        if len(rows) != 1:
            raise LookupError(f"{len(rows)} entities named {technical_name!r}")
        return rows[0]["id"]

    def name_of(self, entity_id: str) -> str:
        rows = query(self.db, "SELECT technical_name FROM entities WHERE id = $id", id=entity_id)
        if not rows:
            raise LookupError(f"no entity {entity_id!r}")
        return rows[0]["technical_name"]
