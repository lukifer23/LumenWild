"""Summarize QA GLES commands at the endpoints used by psp-speed.py."""
import csv
from pathlib import Path
import sys

COLUMNS = (
    "passes", "clears", "partial_clears", "fb_texture_commands", "program_binds",
    "draw_commands", "blend", "depth_write", "color_mask_zero", "empty_scissor",
    "texture_shader", "test_sampler_declared", "fog_shader", "discard_shader",
    "clamp_shader", "unknown_program", "program_creations", "copy_or_blit",
    "draws_skipped", "texture_subimages",
)


def analyze(path):
    tag = path.name.removesuffix("-data")
    flips = [row.split() for row in path.read_text().splitlines()]
    first, last = flips[0], flips[-1]
    count = int(last[3]) - int(first[3])
    if count <= 0 or float(last[0]) <= float(first[0]):
        raise ValueError(f"invalid capture for {tag}")
    steps = {}
    for line in path.with_name(tag + "-pixels").read_text().splitlines():
        t, *values = line.split()
        if t in (first[0], last[0]):
            if len(values) != len(COLUMNS) or t in steps:
                raise ValueError(f"invalid counters for {tag}")
            steps[t] = list(map(int, values))
    delta = [b - a for a, b in zip(steps[first[0]], steps[last[0]])]
    if min(delta) < 0 or delta[5] == 0:
        raise ValueError(f"empty or reset counters for {tag}")
    return [tag, count, round(delta[0] / count, 3), *delta]


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit("usage: psp-pixels.py RUN-data [RUN-data ...]")
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow(("run", "core_flips", "passes_per_flip", *COLUMNS))
    for arg in sys.argv[1:]:
        writer.writerow(analyze(Path(arg)))
