"""Check real Tekko libretro PSP autotest files against a pinned test checkout."""
import csv
import hashlib
import subprocess
import sys
from pathlib import Path

TESTS = (
    "cpu/cpu_alu/cpu_alu", "cpu/cpu_alu/cpu_branch", "cpu/cpu_alu/cpu_branch2",
    "cpu/icache/icache", "cpu/lsu/lsu", "gpu/bounding/vertexaddr",
    "gpu/displaylist/state", "gpu/displaylist/alignment", "gpu/commands/blocktransfer",
)


def main(checkout, captures):
    rev = subprocess.check_output(["git", "-C", checkout, "rev-parse", "HEAD"], text=True).strip()
    if rev != "4374348477b425f48f99c8fd58a853c439f78acd":
        raise ValueError("unexpected pspautotests revision")
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow(("test", "expected_bytes", "actual_bytes", "actual_sha256", "comparison"))
    failed = False
    for name in TESTS:
        ref = subprocess.check_output(["git", "-C", checkout, "show", f"HEAD:tests/{name}.expected"])
        out = (captures / (Path(name).name + ".out")).read_bytes()
        result = "mismatch"
        if out and out == ref:
            result = "exact"
        elif name in ("cpu/icache/icache", "cpu/lsu/lsu") and out == ref + b"\n":
            result = "extra final LF"
        else:
            failed = True
        writer.writerow((name, len(ref), len(out), hashlib.sha256(out).hexdigest(), result))
    return int(failed)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("usage: psp-check-output.py PSPAUTOTESTS CAPTURE_DIR")
    sys.exit(main(Path(sys.argv[1]), Path(sys.argv[2])))
