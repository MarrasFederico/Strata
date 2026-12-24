"""Gyro's local -noPLE files use a separate Flash-Next n-gram table."""

import struct
from pathlib import Path

from strata_control import gguf_preflight
from tools.gguf_reader import GGUFFile

TENSOR = "per_layer_token_embd.weight"


def is_table(path: Path) -> bool:
    """A table is a single tensor, not a second model or another family's n-gram table."""
    try:
        if not path.is_file():
            return False
        with path.open("rb") as f:
            if f.read(16) != struct.pack("<4sIQ", b"GGUF", 3, 1):   # skip model shards without reading their tokenizers
                return False
        if TENSOR not in gguf_preflight.tensor_types(path):   # bound metadata reads before loading a sibling header
            return False
        t, = GGUFFile(path).tensors
        return t.name == TENSOR and t.shape == [160, 320001536]
    except (OSError, ValueError, struct.error):
        return False


def separate_table(model: Path, explicit: Path | None = None) -> Path:
    if explicit is not None:
        if not explicit.is_file():
            raise ValueError(f"--ple-gguf file not found: {explicit}")
        if is_table(explicit):
            return explicit
        raise ValueError(f"--ple-gguf {explicit} is not a Flash-Next table")
    tables = [p for p in sorted(model.parent.glob("*.gguf")) if p != model and is_table(p)]
    if not tables:
        raise ValueError(f"{model.name} has no {TENSOR} tensor and there is no separate Flash-Next table beside it")
    if any(not p.samefile(tables[0]) for p in tables[1:]):
        raise ValueError(f"more than one Flash-Next table in {model.parent}; keep only the one to use beside the model")
    return tables[0]
