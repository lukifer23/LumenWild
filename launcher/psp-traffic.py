"""Summarize Tekko upload counters between the same flips as psp-speed.py."""
import csv
from pathlib import Path
import sys


def interval(path, first, last, columns):
    rows = {}
    for line in path.read_text().splitlines():
        timestamp, *values = line.split()
        if timestamp in (first, last):
            if timestamp in rows or len(values) != columns:
                raise ValueError(f"ambiguous or incomplete sample in {path}")
            rows[timestamp] = list(map(int, values))
    delta = [b - a for a, b in zip(rows[first], rows[last])]
    if min(delta) < 0:
        raise ValueError(f"counter reset or wrap in {path}")
    return delta


def summarize(path):
    tag = path.name.removesuffix("-data")
    rows = [line.split() for line in path.read_text().splitlines()]
    first, last = rows[0][0], rows[-1][0]
    flips = int(rows[-1][3]) - int(rows[0][3])
    if flips <= 0 or float(last) <= float(first):
        raise ValueError(f"invalid interval for {tag}")
    render = interval(path.with_name(tag + "-render"), first, last, 16)
    result = [tag, flips, render[11], render[15],
              *(round(render[i] / (1000 * flips), 3) for i in (10, 14, 2))]
    if tag.endswith("-controlv"):
        return result + [""] * 8
    traffic = interval(path.with_name(tag + "-traffic"), first, last, 6)
    sent, avoided = sum(traffic[:2]), sum(traffic[2:4])
    return result + traffic + [round(sent / flips), round(100 * avoided / (sent + avoided), 2)]


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit("usage: psp-traffic.py RUN-data [RUN-data ...]")
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow(("run", "core_flips", "draws", "upload_calls", "draw_ms_per_flip",
                  "upload_ms_per_flip", "fence_ms_per_flip", "vertex_bytes", "index_bytes",
                  "vertex_bytes_reused", "index_bytes_reused", "attrib_calls_saved",
                  "empty_uploads_saved", "bytes_per_flip", "reuse_pct"))
    for name in sys.argv[1:]:
        out.writerow(summarize(Path(name)))
