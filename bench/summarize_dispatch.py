"""Validate all three studies and report the ratio of summed per-input medians."""

import argparse
import csv
import io
import sys
from collections import defaultdict
from pathlib import Path
from statistics import median
from zipfile import ZipFile

HERE = Path(__file__).resolve().parent / "results/dispatch"
PHASES = {"frozen": ("", "adaptive", 11),
          "retuned": ("final/", "final", 7),
          "release": ("moving/", "release", 4)}


def read(folder, name):
    if (folder / name).exists():
        data = (folder / name).read_text()
    else:
        with ZipFile(folder / "samples.zip") as raw:
            data = raw.read(name).decode()
    return list(csv.DictReader(io.StringIO(data)))


def timings(folder, compiler, phase):
    prefix, _, method_count = PHASES[phase]
    samples = defaultdict(list)
    for part in ("time", "known"):
        for row in read(folder, f"{prefix}{compiler}-{part}.csv"):
            key = row["input"], row["method"], row.get("seed", "known")
            samples[key].append((int(row["round"]), int(row["total_ns"]) / int(row["calls"]) / 1000))
    runs = defaultdict(dict)
    for (name, method, seed), values in samples.items():
        if [i for i, _ in values] != list(range(1, 12)):
            raise ValueError((name, method, seed))
        runs[name, method][seed] = median(v for _, v in values)
    heap = {(r["input"], r["method"]): int(r["peak_bytes"])
            for r in read(folder, f"{prefix}{compiler}-heap.csv")}
    if set(heap) != set(runs) or len(runs) != 58 * method_count:
        raise ValueError("Mismatch between timer and heap samples")
    for key, group in runs.items():
        if set(group) not in ({"known"}, {"317", "1367", "4919"}):
            raise ValueError(key)
    return runs, heap


def sets(folder):
    inputs = [row["input"] for row in read(folder, "counts.csv")]
    with ZipFile(HERE / "inputs.zip") as z:
        for split in ("synthetic", "authentic"):
            manifest = csv.DictReader(io.StringIO(z.read(split + "/matrix.csv").decode()))
            by_fee = defaultdict(list)
            for row in manifest:
                by_fee[row["fee"]].append(row["label"])
            for fee, names in by_fee.items():
                yield f"{split}_{fee}", names
    yield "mixed", inputs[-11:]
    for name in inputs:
        yield name, [name]


def summarize(folder, output):
    writer = csv.writer(output, lineterminator="\n")
    writer.writerow(["phase", "compiler", "case", "method", "time_us", "G_over_method",
                     "R_over_method", "min_G_ratio", "max_G_ratio", "peak_bytes"])
    for phase in PHASES:
        for cc in ("gcc", "clang"):
            runs, heap = timings(folder, cc, phase)
            methods = sorted({method for _, method in runs})
            for label, names in sets(folder):
                totals = {m: sum(median(runs[k, m].values()) for k in names) for m in methods}
                for m in methods:
                    times = list(runs[names[0], m])
                    paired = [sum(runs[k, "grouped_h"][s] for k in names) /
                              sum(runs[k, m][s] for k in names) for s in times]
                    writer.writerow([phase, cc, label, m, f"{totals[m]:.6f}",
                                     *(f"{totals[ref] / totals[m]:.6f}" for ref in
                                       ("grouped_h", "old_r")),
                                     f"{min(paired):.6f}", f"{max(paired):.6f}",
                                     max(heap[k, m] for k in names)])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path, nargs="?", default=HERE)
    args = parser.parse_args()
    summarize(args.folder, sys.stdout)
