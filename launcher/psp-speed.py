"""Summarize captured Tekko PPSSPP runs. Pass one or more *-data paths."""
import csv
import math
import struct
import sys
from collections import Counter
from pathlib import Path


def samples(prefix):
    """Group sampled ARM PCs by executable mapping, including unnamed code."""
    regions = []
    for line in prefix.with_name(prefix.name + "-maps").read_text().splitlines():
        span, mode, _, _, _, *names = line.split()
        if "x" not in mode:
            continue
        low, high = (int(x, 16) for x in span.split("-"))
        regions.append((low, high, Path(names[0]).name if names else "anonymous"))
    raw = prefix.with_name(prefix.name + "-prof").read_bytes()
    counts = Counter()
    for _, pc in struct.iter_unpack("<II", raw):
        module = next((name for lo, hi, name in regions if lo <= pc < hi), "unknown")
        counts[module.split("-")[0]] += 1
    if not counts or counts["sample.so"] or counts["meter.so"]:
        raise ValueError(f"{prefix} missing samples or unfiltered probe")
    return (sum(counts.values()), counts["ppsspp_libretro.so"],
            counts["libgallium"], counts["anonymous"], counts["libc.so.6"])


def measure(path, *, timings_only=False):
    rows = [line.split() for line in path.read_text().splitlines()]
    if not rows or any(len(row) != 5 for row in rows):
        raise ValueError(f"{path} requires timed counters and guest frequency")
    if len({row[4] for row in rows}) != 1 or int(rows[0][4]) <= 0:
        raise ValueError(f"{path} guest frequency missing or changed")
    times = [float(row[0]) for row in rows]
    gaps = [1000 * (b - a) for a, b in zip(times, times[1:])]
    vcounts = [int(row[2]) for row in rows]
    flips = [int(row[3]) for row in rows]
    if not gaps or min(gaps) <= 0 or vcounts[-1] <= vcounts[0]:
        raise ValueError(f"{path} has no usable timing interval")
    for counts in (vcounts, flips):
        if counts != sorted(counts):
            raise ValueError(f"{path} counters reset during capture")
    seconds = times[-1] - times[0]
    run = path.name.removesuffix("-data")
    cpu = path.with_name(run + "-cpu").read_text().splitlines()
    emu = [sum(map(int, line.split()[-2:])) for line in cpu if "(EmuThread)" in line]
    start, end = emu
    timing = (run, len(rows), round(seconds, 3), vcounts[-1] - vcounts[0],
            round((vcounts[-1] - vcounts[0]) / seconds / 0.5994, 2),
            round((flips[-1] - flips[0]) / seconds, 2),
            round(len(gaps) / seconds, 2),
            round(sorted(gaps)[math.ceil(.95 * len(gaps)) - 1], 1),
            end - start, int(rows[-1][4]))
    return timing if timings_only else (*timing, *samples(path.with_name(run)))


if __name__ == "__main__":
    timings_only = sys.argv[1:2] == ["--timings-only"]
    paths = sys.argv[2:] if timings_only else sys.argv[1:]
    if not paths:
        sys.exit("usage: psp-speed.py [--timings-only] RUN-data [RUN-data ...]")
    out = csv.writer(sys.stdout, lineterminator="\n")
    header = ("run", "samples", "seconds", "vcount_delta", "speed_pct",
                  "core_flips_s", "submits_s", "p95_gap_ms", "emu_thread_ticks",
                  "guest_hz")
    if not timings_only:
        header += ("pc_samples", "ppsspp", "gallium", "anonymous", "libc")
    out.writerow(header)
    for name in paths:
        out.writerow(measure(Path(name), timings_only=timings_only))
