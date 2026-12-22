"""The Glimmer pack's --gpus count and the devices Serve exposes must agree."""

import argparse
import json
from unittest import mock

import pytest

import setup as installer
from serve import server
from strata_control import glimmer_family as fam


@pytest.mark.parametrize("selection, expected", [
    ([2, 1], [2, 1]),
    ([2, 1, 0], [2, 1]),
    ([0, 1, 2], [1, 2]),  # roles put Main last
    ([{"index": 1}, {"index": 2}], [1, 2]),
    ([], 2),
])
def test_glimmer_selected_cards(tmp_path, monkeypatch, selection, expected):
    model = "GSQ-RCO-IQ3_XXS"
    gguf = tmp_path / fam.build_file(model)
    gguf.touch()
    (tmp_path / "tokenizer").mkdir()
    (tmp_path / "tokenizer/tokenizer.json").write_text("{}")
    gpu = dict(index=2, count=3, vram_gb=16, arch="sm_89", vendor="nvidia")
    a = argparse.Namespace(model=model, gguf_dir=str(gguf), context=65536, yes=True, gpu=2,
                           vision="no", mtp="off", host=None, api_key=None, browser=None)
    monkeypatch.setattr(installer, "SHAPE_ENGINE", {})
    for name, result in {"home": tmp_path, "data_folder_for": (tmp_path, False), "pip_install": None,
                         "engine_step": (None, tmp_path, {}, [], gpu, None), "write_run_script": tmp_path / "run"}.items():
        monkeypatch.setattr(installer, name, mock.Mock(return_value=result))
    installer.install_glimmer(a, fam.FAMILY, gpu, False, [], None, selection, 8080, 64, None)
    cfg = json.loads((tmp_path / f"strata-{fam.TAG}{model.lower()}.json").read_text())
    assert cfg["gpu"] == expected
    assert cfg["gpus_asked"]
    if selection:
        assert cfg["args"][cfg["args"].index("--gpus") + 1] == "2"
        assert server.child_env(cfg)["CUDA_VISIBLE_DEVICES"] == ",".join(map(str, expected))
    else:
        assert "--gpus" not in cfg["args"]
        assert server.child_env(cfg)["CUDA_VISIBLE_DEVICES"] == "2"
