"""Summarize timed OpenGL work and sampled ARM code for Tekko QA runs."""
import csv
from collections import Counter
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

SCOPES = ("queue", "fence", "sync", "swap_callback", "render", "draw", "read", "upload")


def instructions(path):
    rows = list(struct.iter_unpack("<II", path.read_bytes()))
    if not rows or any(offset >= 0x1000000 or offset % 4 for offset, _ in rows):
        raise ValueError(f"invalid JIT capture in {path}")
    with tempfile.NamedTemporaryFile() as stream:
        for _, word in rows:
            stream.write(struct.pack("<I", word))
        stream.flush()
        output = subprocess.check_output([
            os.getenv("ARM_OBJDUMP", "arm-none-linux-gnueabihf-objdump"),
            "-D", "-z", "-b", "binary", "-m", "arm", stream.name
        ], text=True)
    codes = [line.split("\t", 2)[2].strip() for line in output.splitlines()
             if line.count("\t") >= 2]
    if len(codes) != len(rows):
        raise ValueError(f"disassembly count mismatch for {path}")
    return Counter(code.split()[0] for code in codes)


def analyze(path):
    tag = path.name.removesuffix("-data")
    times = [row.split()[0] for row in path.read_text().splitlines()]
    render = path.with_name(tag + "-render")
    steps = {t: list(map(int, values)) for t, *values in
             (line.split() for line in render.read_text().splitlines())}
    start, end = steps[times[0]], steps[times[-1]]
    if len(start) != 16 or len(end) != 16 or float(times[0]) >= float(times[-1]):
        raise ValueError(f"bad trace interval for {tag}")
    delta = [b - a for a, b in zip(start, end)]
    if min(delta) < 0:
        raise ValueError(f"counter reset for {tag}")
    ops = instructions(path.with_name(tag + "-ops"))
    return [tag, round(float(times[-1]) - float(times[0]), 4),
            *(d if i % 2 else d / 1000 for i, d in enumerate(delta)),
            sum(ops.values()), *(ops[k] for k in ("ldr", "str", "vldr", "bic", "add", "subs", "blt"))]


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit("usage: psp-render.py RUN-data [RUN-data ...]")
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow(["run", "seconds", *(k + s for k in SCOPES for s in ("_ms", "_calls")),
                  "jit_samples", "ldr", "str", "vldr", "bic", "add", "subs", "blt"])
    for name in sys.argv[1:]:
        out.writerow(analyze(Path(name)))
