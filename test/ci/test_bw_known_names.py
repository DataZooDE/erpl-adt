"""The committed table of known BW names must be what its generator writes."""

import pathlib
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
GENERATOR = ROOT / "scripts" / "gen_bw_known_names.py"
COMMITTED = ROOT / "src" / "adt" / "bw_known_names.cpp"


class KnownNames(unittest.TestCase):
    def test_committed_file_is_current(self):
        with tempfile.TemporaryDirectory() as directory:
            target = pathlib.Path(directory) / "bw_known_names.cpp"
            subprocess.run([sys.executable, str(GENERATOR), str(target)], check=True)
            # splitlines: a checkout may have converted the line endings.
            self.assertEqual(
                target.read_text().splitlines(), COMMITTED.read_text().splitlines(),
                "run: python3 scripts/gen_bw_known_names.py")


if __name__ == "__main__":
    unittest.main()
