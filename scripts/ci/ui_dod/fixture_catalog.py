"""The DoD fixture catalog: three `catalog sync` runs against the fake BW server.

Runs 1 and 2 are served older descriptions of two objects, run 3 the fixture
files as they are. So the run history reads added / unchanged / changed, and the
final content equals the fixtures.
"""

import os
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import fake_bw_sap  # noqa: E402

SYNC_TIMEOUT_SECONDS = 120

# (route, fixture, description) of the two objects that change in run 3.
CHANGED = (
    ("/modeling/iobj/0d_fc_price/", "live_iobj_0D_FC_PRICE.xml",
     b"Price per Unit of Measure (Analytic Engine - Demo)"),
    ("/modeling/hcpr/zsdc01/", "live_hcpr_ZSDC01.xml", b"Sales: orders and billing"),
)


def _older_versions() -> dict[str, bytes]:
    overrides = {}
    for route, fixture, description in CHANGED:
        body = (fake_bw_sap.FIXTURES / fixture).read_bytes()
        assert description in body, f"{fixture} no longer says {description!r}"
        overrides[route] = body.replace(description, description + b" (old)")
    return overrides


def _sync(binary: Path, db: Path, overrides) -> None:
    server = fake_bw_sap.serve(overrides)
    try:
        result = subprocess.run(
            [str(binary), "--host", "127.0.0.1", "--port", str(server.server_port),
             "--user", "DOD", "--password", "dod", "--client", "001",
             "catalog", "sync", str(db), "--sid", "A4H",
             "--infoarea", fake_bw_sap.INFOAREA],
            capture_output=True, text=True, timeout=SYNC_TIMEOUT_SECONDS,
            cwd=db.parent, env=dict(os.environ, DATAZOO_DISABLE_TELEMETRY="1"),
        )
    finally:
        server.shutdown()
        server.server_close()
    if result.returncode != 0:
        raise RuntimeError(f"catalog sync failed: {result.stderr[-2000:]}")


def _next_second() -> None:
    """sync_runs.started_at has whole seconds; two runs must not tie."""
    now = int(time.time())
    while int(time.time()) == now:
        time.sleep(0.05)


def build(binary: Path, out_dir: Path) -> Path:
    """Build out_dir/fixture.duckdb and return its path."""
    out_dir.mkdir(parents=True, exist_ok=True)
    db = out_dir.resolve() / "fixture.duckdb"
    db.unlink(missing_ok=True)
    older = _older_versions()
    for overrides in (older, older, None):
        _sync(Path(binary).resolve(), db, overrides)
        _next_second()
    return db
