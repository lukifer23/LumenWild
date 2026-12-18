"""Report DRM page-flip submission intervals for isolated handheld runs."""

import csv
import statistics
import sys
from pathlib import Path


def measure(path):
    times = [float(line) for line in path.read_text().splitlines()]
    intervals = [1000 * (b - a) for a, b in zip(times, times[1:])]
    if len(intervals) < 20 or not all(0 < d < float("inf") for d in intervals):
        raise ValueError(f"{path}: need at least 21 increasing timestamps")
    values = (
        times[-1] - times[0],
        1000 / statistics.mean(intervals),
        statistics.median(intervals),
        statistics.quantiles(intervals, n=20)[18],
        max(intervals),
    )
    return [path.stem, len(times)] + [f"{x:.3f}" for x in values]


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit("Pass one or more files of monotonic timestamps in seconds")
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow(["run", "submissions", "elapsed_s", "submissions_per_s",
                  "median_ms", "p95_ms", "max_ms"])
    for name in sys.argv[1:]:
        out.writerow(measure(Path(name)))
