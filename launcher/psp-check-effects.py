"""Report both PSP reference discrepancies and changes from the Tekko control."""
import csv
import hashlib
from itertools import zip_longest
from pathlib import Path
import subprocess
import sys

TESTS = ("gpu/commands/fog", "gpu/commands/blend", "gpu/commands/blend565",
         "gpu/transfer/overlap")


def differences(left, right):
    return sum(a != b for a, b in zip_longest(left.splitlines(), right.splitlines()))


def main(checkout, captures):
    rev = subprocess.check_output(["git", "-C", checkout, "rev-parse", "HEAD"], text=True).strip()
    if rev != "4374348477b425f48f99c8fd58a853c439f78acd":
        raise ValueError("unexpected pspautotests revision")
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow(("test", "psp_bytes", "control_bytes", "candidate_bytes", "control_sha256",
                  "candidate_sha256", "different_lines_vs_psp", "different_lines_vs_control"))
    changed = False
    for name in TESTS:
        ref = subprocess.check_output(["git", "-C", checkout, "show", f"HEAD:tests/{name}.expected"])
        control, candidate = [(captures / f"{tag}-{Path(name).name}.out").read_bytes()
                              for tag in ("base", "narrow")]
        if not control or not candidate:
            raise ValueError(f"empty capture for {name}")
        out.writerow((name, len(ref), len(control), len(candidate),
                      hashlib.sha256(control).hexdigest(), hashlib.sha256(candidate).hexdigest(),
                      differences(ref, candidate), differences(control, candidate)))
        changed |= control != candidate
    return int(changed)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("usage: psp-check-effects.py PSPAUTOTESTS CAPTURE_DIR")
    sys.exit(main(Path(sys.argv[1]), Path(sys.argv[2])))
