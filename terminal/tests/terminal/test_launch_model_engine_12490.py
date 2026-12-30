"""#12490: the Advanced step of `strata launch` reads the settings of the engine the model runs on. A model with its own engine
(Qwen4: components/shapes/q4_lite/engine) got the Strata engine's list, or "The engine is not installed yet" on a PC that has only
the model's engine, with every setting of the launch marked as a typing mistake."""

from __future__ import annotations

import os
import unittest
from pathlib import Path
from unittest import mock

from strata_cli.launch.app import Ctx
from strata_control import engine_component as ec, shape_engine
from tests.terminal.launch_support import Home
from tests.terminal.test_engine_component import make_package, rewrite, speak_about_pc
from tests.terminal.test_launch_tui import make_ctx

HELP = "  --prefill N          prompt chunk size (default 2048)\n  --kv fp16|int8       KV storage\n"


class TheModelsOwnEngine(unittest.TestCase):
    def setUp(self):
        self.home = Home().__enter__()
        self.addCleanup(self.home.__exit__, None, None, None)
        speak_about_pc(self)
        self.root = Path(os.environ["STRATA_COMPONENTS_DIR"])
        self.cfg = {"exe": shape_engine.reference("q4_lite"), "args": ["--kv", "int8", "--prefill", "auto"]}
        self.asked: list[str] = []
        for p in (mock.patch.dict(os.environ, {ec.ENV_BACKEND: "cuda"}),
                  mock.patch.object(Ctx, "base_config", lambda ctx: self.cfg),
                  mock.patch("strata_cli.launch.params.engine_help_text", side_effect=lambda exe: self.asked.append(str(exe)) or HELP)):
            p.start()
            self.addCleanup(p.stop)
        self.ctx = make_ctx()
        self.ctx.settings.family, self.ctx.settings.model = "qwen", "IQ3_XXS"

    def shape_package(self, version: str) -> Path:
        folder = make_package(shape_engine.root("q4_lite", self.root), version=version)
        rewrite(folder, id=shape_engine.component_id("q4_lite"), shape="q4_lite")
        return folder

    def test_only_the_models_engine_is_installed(self):
        folder = self.shape_package("0.1.97")
        rows = {r.name: r for r in self.ctx.advanced_rows()}
        self.assertEqual([Path(exe).parent for exe in self.asked], [folder])
        self.assertEqual(self.ctx.engine_note, "")
        self.assertEqual(self.ctx.engine_flags, ["--kv", "--prefill"])
        self.assertNotIn("not in this engine's list", rows["--kv"].description)

    def test_the_models_engine_goes_before_the_strata_engine(self):
        make_package(self.root, version="0.1.98")
        folder = self.shape_package("0.1.97")
        self.assertEqual(Path(self.ctx.engine_exe()).parent, folder)

    def test_a_model_of_the_strata_engine_keeps_it(self):
        folder = make_package(self.root, version="0.1.98")
        self.shape_package("0.1.97")
        self.cfg = {"exe": "component:strata-engine", "args": []}
        self.assertEqual(Path(self.ctx.engine_exe()).parent, folder)

    def test_no_engine_at_all(self):
        self.ctx.advanced_rows()
        self.assertIn("The engine is not installed yet", self.ctx.engine_note)

    def test_the_package_is_looked_up_once_until_it_changes(self):
        self.shape_package("0.1.97")
        with mock.patch.object(ec, "resolve", side_effect=ec.resolve) as resolve:
            for _ in range(20):
                self.ctx.engine_exe()
            self.assertEqual(resolve.call_count, 1)
            newer = self.shape_package("0.1.98")
            self.assertEqual(Path(self.ctx.engine_exe()).parent, newer)


if __name__ == "__main__":
    unittest.main()
