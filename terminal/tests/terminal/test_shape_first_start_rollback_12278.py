"""GitHub #12278: an unproven Qwen4 shape engine that crashes before its first READY goes back to the previous engine in the same start,
instead of crashing again at every launch. The engines here are small programs run through the real StrataEngine."""
from __future__ import annotations

import json
import os
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

TERMINAL = Path(__file__).resolve().parents[2]
if str(TERMINAL) not in sys.path:
    sys.path.insert(0, str(TERMINAL))

from serve import server  # noqa: E402
from strata_control import engine_component as ec, shape_engine  # noqa: E402

READY = "print('READY 4096 stop', flush=True); sys.stdin.read()"
SEGFAULT = "os.kill(os.getpid(), signal.SIGSEGV)"
KILLED = "os.kill(os.getpid(), signal.SIGKILL)"
REFUSED = "print('strata: this file is not a model', file=sys.stderr); sys.exit(1)"


@unittest.skipIf(os.name == "nt", "the fake engines are POSIX scripts")
class FirstStartRollback(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.comps = Path(tmp.name) / "components"
        self.folders = ec.engine_dir(shape_engine.root("q4_lite", self.comps))
        self.log = str(Path(tmp.name) / "engine.log")
        self.old = self.package("0.1.94", READY)
        # a real package is signed; here the folder the state pins is the one resolved
        for patch in (mock.patch.dict(os.environ, {ec.ENV_DIR: str(self.comps)}), mock.patch.object(server, "START_RETRIES", 0),
                      mock.patch.object(ec, "expand", lambda ref, cfg=None, **k: str(self.folders / self.state()["pinned"] / "strata"))):
            patch.start()
            self.addCleanup(patch.stop)

    def package(self, version: str, body: str) -> Path:
        folder = self.folders / f"{version}-linux-x86_64-hip-halo"
        folder.mkdir(parents=True)
        (folder / ec.MANIFEST).write_text(json.dumps({"schema_version": 2, "id": "strata-q4-lite", "version": version}), encoding="utf-8")
        exe = folder / "strata"
        exe.write_text(f"#!{sys.executable}\nimport os, signal, sys\n{body}\n", encoding="utf-8")
        exe.chmod(0o755)
        return exe

    def state(self) -> dict:
        return json.loads((shape_engine.root("q4_lite", self.comps) / ec.UPDATE_STATE).read_text(encoding="utf-8"))["engine"]

    def start(self, body: str, *, arch: str = "qwen4", unproven: bool = True, exe: Path | None = None):
        self.new = self.package("0.1.97", body)
        shape_engine.mark_unproven("q4_lite", self.new.parent.name, "0.1.97", previous_folder=self.old.parent.name, components=self.comps)
        if not unproven:
            shape_engine.mark_proven("q4_lite", prompt_tokens=9000, components=self.comps)
        cfg = {"arch": arch, "exe": "component:strata-q4-lite" if arch == "qwen4" else "engine", "args": [], "log": self.log}
        with mock.patch.object(server, "engine_args", lambda *a, **k: []), mock.patch.object(server, "loop_think_id_args", lambda *a: []), \
                mock.patch.object(server, "mtp_retry_args", lambda *a: None), mock.patch.object(server, "nodraft_retry_args", lambda *a: None):
            engine = server.start_engine_or_fallback(cfg, str(exe or self.new), [], dict(os.environ), False, None)
        self.addCleanup(engine.close)
        return engine

    def test_a_crash_before_ready_starts_the_previous_engine(self):
        engine = self.start(SEGFAULT)
        self.assertEqual((engine.max_context, engine.spawn[0]), (4096, str(self.old)))
        state = self.state()
        self.assertNotIn("unproven", state)
        self.assertEqual((state["pinned"], state["auto_rollback"], state["failed_unproven"]), (self.old.parent.name, True, ["0.1.97"]))

    def test_other_failures_keep_the_new_engine(self):
        for name, body in (("refused", REFUSED), ("killed", KILLED)):
            with self.subTest(name), self.assertRaises(server.EngineDied):
                self.start(body)
            self.assertIn("unproven", self.state())
            for item in (self.new, self.new.parent / ec.MANIFEST):
                item.unlink()
            self.new.parent.rmdir()

    def test_a_proven_engine_is_not_rolled_back(self):
        with self.assertRaises(server.EngineDied):
            self.start(SEGFAULT, unproven=False)
        self.assertNotIn("pinned", self.state())

    def test_another_program_or_model_does_not_touch_the_shape(self):
        own = self.package("9.9.9", SEGFAULT)
        with self.assertRaises(server.EngineDied):
            self.start(READY, exe=own)
        self.assertIn("unproven", self.state())


if __name__ == "__main__":
    unittest.main()
