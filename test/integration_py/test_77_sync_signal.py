"""Ctrl-C / SIGTERM in `catalog sync` against a stand-in SAP that holds an answer. No SAP."""
import os
from pathlib import Path
import signal
import subprocess
import sys
import threading
import time

import duckdb
import pytest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts" / "ci"))
import fake_bw_sap  # noqa: E402

pytestmark = pytest.mark.skipif(os.name == "nt", reason="POSIX signals")

# Longer than the 30 s after which the process used to be killed by SIGALRM.
HOLD_SECONDS = 33


def binary():
    return str(Path(os.environ.get("ERPL_ADT_BINARY", ROOT / "build" / "erpl-adt")).resolve())


@pytest.fixture
def fake_sap():
    server = fake_bw_sap.serve()
    held = threading.Event()
    state = {"hold": False}
    answer = server.RequestHandlerClass.do_GET

    def do_get(handler):
        if state["hold"] and "/modeling/adso/zt133e1/" in handler.path.lower():
            held.set()
            time.sleep(HOLD_SECONDS)
        answer(handler)

    server.RequestHandlerClass.do_GET = do_get
    yield server, state, held
    server.shutdown()


def command(server, db):
    return [binary(), "--host", "127.0.0.1", "--port", str(server.server_address[1]),
            "--user", "FAKE", "--client", "001", "catalog", "sync", str(db),
            "--sid", "A4H", "--infoarea", fake_bw_sap.INFOAREA]


def environment(home):
    env = {key: value for key, value in os.environ.items()
           if not key.startswith(("SAP_", "ERPL_ADT_", "SAPRFC_TRACE_"))}
    env.update(HOME=str(home), SAP_PASSWORD="fake", DATAZOO_DISABLE_TELEMETRY="1")
    return env


@pytest.mark.parametrize("number", [signal.SIGINT, signal.SIGTERM])
def test_signal_waits_for_the_request_in_progress_and_records_the_run(fake_sap, tmp_path, number):
    server, state, held = fake_sap
    db = tmp_path / "catalog.duckdb"
    env = environment(tmp_path)
    first = subprocess.run(command(server, db), cwd=tmp_path, env=env, capture_output=True,
                           text=True, timeout=60)
    assert first.returncode == 0, first.stdout + first.stderr

    state["hold"] = True
    process = subprocess.Popen(command(server, db), cwd=tmp_path, env=env, text=True,
                               stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    try:
        assert held.wait(30), "the sync never asked for the held object"
        process.send_signal(number)
        out, err = process.communicate(timeout=HOLD_SECONDS + 30)
    finally:
        if process.poll() is None:
            process.kill()
    assert process.returncode == 128 + number, out + err
    assert "Interrupted." in err
    with duckdb.connect(str(db), read_only=True) as connection:
        statuses = [row[0] for row in connection.execute(
            "SELECT status FROM sync_runs ORDER BY started_at, id").fetchall()]
    assert statuses[-1] == "interrupted", statuses
