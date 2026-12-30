"""Tests for tools/quant_quality.py without starting an engine.

    python -m unittest tools.test_quant_quality_args
"""
from __future__ import annotations

import contextlib
import io
import json
import sys
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import quant_quality as QQ  # noqa: E402


class EngineArgs(unittest.TestCase):
    def test_drops_prefill_head_alias(self):
        # A run config with MTP carries --prefill-head-alias --short-read 0; the yardstick replaces --short-read,
        # and the engine refuses --prefill-head-alias without --short-read 0, so it stopped before READY (#5553).
        cfg = {"exe": "strata", "args": ["--pack", "P", "--prefill-head-alias", "--short-read", "0", "--kv", "int8"]}
        cmd = QQ.engine_args(cfg, None, 1000)
        self.assertNotIn("--prefill-head-alias", cmd)
        self.assertEqual(cmd.count("--short-read"), 1)
        self.assertEqual(cmd[cmd.index("--short-read") + 1], "1064")


class PromptComparison(unittest.TestCase):
    def test_missing_logits_do_not_look_like_a_perfect_kl_score(self):
        import numpy as np

        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            run = root / "candidate"
            run.mkdir()
            (root / "index.json").write_text(json.dumps({"requests": [{}, {}]}))
            args = SimpleNamespace(ref=root, runs=[run])
            output = io.StringIO()
            with contextlib.redirect_stdout(output):
                with self.assertRaisesRegex(SystemExit, "candidate.*STRATA_DUMP_FIRST_LOGITS"):
                    QQ.cmd_pcompare(args)
            self.assertNotIn("KL mean", output.getvalue())

            for directory in (root, run):
                np.array([1.0, 2.0], dtype=np.float32).tofile(directory / "first.0")
            warning = io.StringIO()
            with contextlib.redirect_stderr(warning), contextlib.redirect_stdout(output):
                self.assertEqual(QQ.cmd_pcompare(args), 0)
            self.assertIn("1 of 2", warning.getvalue())
            self.assertIn("KL mean 0.00000", output.getvalue())


if __name__ == "__main__":
    unittest.main()
