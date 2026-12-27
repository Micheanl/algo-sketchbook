"""Reproduce the fee-stratified tests using only numeric traces stored in the repository."""

import argparse
import csv
import hashlib
import io
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile

from run_replays import run, unpack

root = Path(__file__).resolve().parent / "results/dispatch"
manifest = "58242d836f1a6c0c840c9794fb445c40afba52d35d4a45e2bd36f2c2c311d07d"
seeds = [317, 1367, 4919]


def inputs(folder):
    matrix = []
    with ZipFile(root / "inputs.zip") as z:
        entries = z.read("SHA256SUMS")
        if hashlib.sha256(entries).hexdigest() != manifest:
            raise ValueError("Wrong input manifest")
        for row in entries.decode().splitlines():
            digest, name = row.split("  ")
            if hashlib.sha256(z.read(name)).hexdigest() != digest:
                raise ValueError(name)
        for source in ["synthetic", "authentic"]:
            for r in csv.DictReader(io.StringIO(z.read(source + "/matrix.csv").decode())):
                content = z.read(source + "/" + r["file"])
                path = folder / (r["label"] + ".txt")
                if hashlib.sha256(content).hexdigest() != r["sha256"]:
                    raise ValueError(path.name)
                path.write_bytes(content)
                matrix.append((r["fee"], path))
    for dataset, archive in [("frontier", "rows.zip"), ("replay", "unseen.zip")]:
        matrix.extend(("3", path) for path in unpack(folder, dataset, archive))
    return matrix


def paths(matrix):
    return [arg for fee, file in matrix for arg in ("--fee=" + fee, str(file))]


def measure(builds, out, cases, target):
    counts = None
    for label, build in builds.items():
        args = ["--synthetic", *paths(cases)]
        work = run(build / (target + "_time"), ["--counts", *args])
        if counts is not None and counts != work:
            raise ValueError("Work counts differ between compilers")
        counts = work
        heap = run(build / (target + "_heap"), args)
        (out / f"{label}-heap.csv").write_text(heap)
        print(label, "all plans agree", flush=True)
    if target == "dispatch":
        (out / "counts.csv").write_text(counts)
    else:
        if counts != (root / "counts.csv").read_text():
            raise ValueError("Control counts changed")

    for i, seed in enumerate(seeds):
        shift = (17 * i) % len(cases)
        args = paths(cases[shift:] + cases[:shift])
        for label in list(builds)[::1 if i % 2 == 0 else -1]:
            print(label, seed, flush=True)
            raw = run(builds[label] / (target + "_time"), args, seed)
            with (out / f"{label}-time.csv").open("a" if i else "w", newline="") as file:
                writer = csv.writer(file, lineterminator="\n")
                reader = csv.reader(io.StringIO(raw))
                header = next(reader)
                if not i:
                    writer.writerow(["seed", *header])
                for row in reader:
                    writer.writerow([seed, *row])
    for label, build in builds.items():
        (out / f"{label}-known.csv").write_text(run(build / (target + "_time"), ["--synthetic"]))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("gcc", type=Path)
    parser.add_argument("clang", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--retime", action="store_true", help="benchmark the follow-up revision")
    parser.add_argument("--moving", action="store_true", help="benchmark the monotone extension")
    args = parser.parse_args()
    target = "moving" if args.moving else "retime" if args.retime else "dispatch"
    args.output.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory() as tmp:
        measure({"gcc": args.gcc.resolve(), "clang": args.clang.resolve()},
                args.output, inputs(Path(tmp)), target)
