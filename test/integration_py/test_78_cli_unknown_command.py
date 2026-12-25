"""Unknown commands behind a boolean flag, through the real binary. No SAP."""
import json
import os
from pathlib import Path
import subprocess

import pytest

ROOT = Path(__file__).resolve().parents[2]


def invoke(tmp_path, *args):
    binary = Path(os.environ.get("ERPL_ADT_BINARY", ROOT / "build" / "erpl-adt")).resolve()
    env = {key: value for key, value in os.environ.items()
           if not key.startswith(("SAP_", "ERPL_ADT_", "SAPRFC_TRACE_"))}
    env.update(HOME=str(tmp_path), USERPROFILE=str(tmp_path), SAP_HOST="127.0.0.1", SAP_PORT="1",
               DATAZOO_DISABLE_TELEMETRY="1")
    return subprocess.run([str(binary), *args], cwd=tmp_path, env=env, capture_output=True,
                          text=True, encoding="utf-8", timeout=20)


def test_json_flag_before_an_unknown_command_answers_in_json(tmp_path):
    result = invoke(tmp_path, "--json", "bogus")
    assert result.returncode == 2, result.stdout + result.stderr
    error = json.loads(result.stderr)
    assert "bogus" in json.dumps(error)


@pytest.mark.parametrize("flag", ["--insecure", "--https"])
def test_a_boolean_flag_does_not_swallow_the_unknown_command(tmp_path, flag):
    result = invoke(tmp_path, flag, "bogus")
    assert result.returncode == 2, result.stdout + result.stderr
    assert "bogus" in result.stderr
