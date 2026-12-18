"""Compare full RGBA hashes at shared guest counts from physical PSP runs."""
from collections import defaultdict
import csv
from pathlib import Path
import re
import sys


def read_frames(path):
    counts = defaultdict(set)
    for line in path.read_text().splitlines():
        count, digest = line.split()
        if not re.fullmatch("[0-9a-f]{64}", digest):
            raise ValueError(f"invalid SHA-256 in {path}")
        counts[int(count)].add(digest)
    return counts


def compare(root, reference, variants):
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow(("game", "build", "vcount", "rgba_sha256"))
    failed = False
    for game in ("gow", "gta"):
        for build in [reference, *variants]:
            frames = read_frames(root / f"{game}-{build}-pixels")
            for count, hashes in frames.items():
                for digest in sorted(hashes):
                    writer.writerow((game, build, count, digest))
            if build == reference:
                base = frames
                continue
            shared = base.keys() & frames.keys()
            different = sorted(c for c in shared if frames[c] != base[c])
            print(game, build, len(shared), "shared counts, differences", different, file=sys.stderr)
            failed |= not shared or bool(different)
    return int(failed)


if __name__ == "__main__":
    if len(sys.argv) < 4:
        sys.exit("usage: psp-compare-frames.py CAPTURE_DIR REFERENCE BUILD [BUILD ...]")
    sys.exit(compare(Path(sys.argv[1]), sys.argv[2], sys.argv[3:]))
