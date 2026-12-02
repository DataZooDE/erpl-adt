"""The live suite may restart SAP only when BW is proven to be switched off."""

import pathlib
import sys
import unittest
from unittest import mock

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "integration_py"))

import bw_activation  # noqa: E402

SYSTEM = ("localhost", 50000, "U", "P", "001")


class Probe(unittest.TestCase):
    def ensure(self, answers):
        """Run ensure_bw_activated; `answers` are (ok, output) of `bw discover`."""
        answers = iter(answers)
        last = [(False, "")]

        def cli(*_args, **_kwargs):
            last[0] = next(answers, last[0])
            return last[0]

        with mock.patch.object(bw_activation, "_cli", cli), \
                mock.patch.object(bw_activation.time, "sleep"), \
                mock.patch.object(bw_activation, "_may_activate", return_value=(True, "test")), \
                mock.patch.object(bw_activation, "_switch_on_icf_nodes",
                                  return_value=(True, "")) as switch, \
                mock.patch.object(bw_activation, "_restart_instance",
                                  return_value=(False, "stop here")) as restart:
            result = bw_activation.ensure_bw_activated(*SYSTEM, log=lambda _message: None)
        self.assertEqual(switch.called, restart.called)
        return result, restart.called

    def test_busy_system_is_not_restarted(self):
        for output in ("", "HTTP 500: SAP server error", "Request timed out", "connection refused"):
            self.assertEqual(self.ensure([(False, output)]), (False, False), output)

    def test_busy_system_that_recovers(self):
        self.assertEqual(self.ensure([(False, "HTTP 500"), (False, ""), (True, "")]), (True, False))

    def test_inactive_node_is_activated(self):
        hint = "Activate the BW Modeling API in transaction SICF"
        self.assertEqual(self.ensure([(False, hint)]), (False, True))


if __name__ == "__main__":
    unittest.main()
