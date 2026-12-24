"""Run with python3 test_packing.py and a C++20 compiler. No CUDA toolkit or model required."""

import struct
import subprocess
import tempfile
from pathlib import Path

# Bytes per 256 elements for F32, Q8_0, Q4_K and IQ3_S.
BLOCK_BYTES = {0: 1024, 8: 272, 12: 144, 21: 110}


def pack(fmt: str, *values: int) -> bytes:
    return struct.pack("<" + fmt, *values)


def gguf_string(value: str) -> bytes:
    encoded = value.encode("ascii")
    return pack("Q", len(encoded)) + encoded


def align32(buf: bytes) -> bytes:
    return buf + bytes(-len(buf) % 32)


def make_gguf(path: Path, stacked: bool, over_cap: bool) -> None:
    # Single-layer fixture with F32 norms, Q4_K/IQ3_S weights, and optional stacked Q8_0 K/V.
    # Six 128-wide heads put all attention projections above the 256 x 512 packing limit.
    meta = {
        "block_count": 1,
        "embedding_length": 256,
        "feed_forward_length": 512,
        "attention.head_count": 6 if over_cap else 2,
        "attention.head_count_kv": 6 if over_cap else 1,
        "attention.key_length": 128,
    }
    metadata = gguf_string("general.architecture") + pack("I", 8) + gguf_string("muse-glimmer")
    for key, value in meta.items():
        metadata += gguf_string("muse-glimmer." + key) + pack("II", 4, value)

    norms = (
        "attn_norm",
        "post_attention_norm",
        "ffn_norm",
        "post_ffw_norm",
        "attn_q_norm",
        "attn_k_norm",
    )
    q = meta["attention.head_count"] * meta["attention.key_length"]
    kv = meta["attention.head_count_kv"] * meta["attention.key_length"]
    tensors = [
        ("token_embd", 0, [256, 16]),
        ("output_norm", 0, [256]),
        ("output", 12, [256, 16]),
    ]
    tensors += [("blk.0." + name, 0, [256]) for name in norms]
    tensors += [
        ("blk.0.attn_q", 12, [256, q]),
        ("blk.0.attn_gate", 12, [256, q]),
        ("blk.0.attn_output", 21, [q, 256]),
        ("blk.0.attn_k", 8 if stacked else 12, [256, kv]),
        ("blk.0.attn_v", 8 if stacked else 21, [256, kv]),
        ("blk.0.ffn_gate", 12, [256, 512]),
        ("blk.0.ffn_up", 21, [256, 512]),
        ("blk.0.ffn_down", 12, [512, 256]),
    ]

    data = b""
    for name, qtype, dims in tensors:
        data = align32(data)
        metadata += (
            gguf_string(name + ".weight")
            + pack("I", len(dims))
            + pack("Q" * len(dims), *dims)
            + pack("IQ", qtype, len(data))
        )
        count = dims[0] * (dims[1] if len(dims) > 1 else 1)
        data += bytes(count * BLOCK_BYTES[qtype] // 256)

    header = align32(b"GGUF" + pack("IQQ", 3, len(tensors), len(meta) + 1) + metadata)
    path.write_bytes(header + data)


def main() -> None:
    here = Path(__file__).resolve().parent
    engine = here.parents[1]
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        for layout in ("split", "stacked", "large"):
            make_gguf(work / (layout + ".gguf"), layout == "stacked", layout == "large")
        subprocess.run([
            "c++", "-std=c++20", "-I", here / "stubs", "-I", engine / "src/glimmer",
            "-I", engine / "include", here / "check.cpp", "-o", work / "check",
        ], check=True)
        subprocess.run([work / "check"], cwd=work, check=True)


if __name__ == "__main__":
    main()
