"""Fixtures of the SQL DoD harness. Every expected value in a test comes from `sql`."""

import sys
from pathlib import Path

import pytest

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent)]

import export_fixtures  # noqa: E402
import fixture_catalog  # noqa: E402
import mcp_client  # noqa: E402
import sqlq  # noqa: E402


@pytest.fixture(scope="session")
def erpl_binary() -> Path:
    binary = export_fixtures.default_binary()
    if not binary.is_file():
        pytest.fail(f"no erpl-adt binary at {binary}: build it or set ERPL_ADT_BINARY")
    return binary


@pytest.fixture(scope="session")
def fixture_db(erpl_binary, tmp_path_factory) -> Path:
    return fixture_catalog.build(erpl_binary, tmp_path_factory.mktemp("catalog"))


@pytest.fixture(scope="session")
def pinned_db(fixture_db, tmp_path_factory) -> Path:
    return export_fixtures.pin(fixture_db, tmp_path_factory.mktemp("pinned"))


@pytest.fixture(scope="session")
def sql(fixture_db) -> sqlq.Sql:
    return sqlq.Sql(fixture_db)


@pytest.fixture(scope="session")
def mcp(erpl_binary, fixture_db):
    """`catalog webui` on a copy of fixture_db. A test that writes starts its own
    with mcp_client.serve_copy()."""
    with mcp_client.serve_copy(erpl_binary, fixture_db) as server:
        yield server
