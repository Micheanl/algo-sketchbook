"""Summarize independent benchmark runs in microseconds per complete replay."""

import csv
import sys
from collections import defaultdict
from pathlib import Path
from statistics import median

prefixes = ("launcher", "sidebar", "suggestions", "terminal")
tails = tuple(name + "_tail" for name in prefixes)
external = ("artboards", "grid", "sections")


def load(folder, compiler):
    runs = defaultdict(list)
    with (folder / f"{compiler}-time.csv").open() as file:
        for row in csv.DictReader(file):
            key = row["input"], row["method"], row["seed"]
            runs[key].append(int(row["total_ns"]) / int(row["calls"]) / 1000)
    cases = defaultdict(dict)
    for (name, method, seed), times in runs.items():
        if len(times) != 11:
            raise ValueError(f"Incomplete run: {name}, {method}, {seed}")
        cases[name, method][seed] = median(times)
    return cases


def summarize(compiler, cases, out):
    methods = sorted({method for _, method in cases})
    sets = {key: (key,) for key in prefixes + tails + external}
    sets.update(tuning=prefixes, later=tails, projects=external, unseen=tails + external)
    for label, clips in sets.items():
        totals = {}
        for method in methods:
            values = [cases[key, method] for key in clips]
            if any(len(v) != 5 or v.keys() != values[0].keys() for v in values):
                raise ValueError(f"Incomplete seeds for {label}, {method}")
            totals[method] = sum(median(v.values()) for v in values)
        for method in methods:
            ratios = [cases[key, "history"][seed] / elapsed for key in clips
                      for seed, elapsed in cases[key, method].items()]
            out.writerow([compiler, label, method, f"{totals[method]:.4f}",
                          f"{totals['history'] / totals[method]:.4f}",
                          f"{min(ratios):.4f}", f"{max(ratios):.4f}"])


if __name__ == "__main__":
    folder = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).parent / "results/replay"
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow(["compiler", "set", "method", "total_us", "history_over_method",
                     "min_clip_seed_ratio", "max_clip_seed_ratio"])
    for compiler in ("gcc", "clang"):
        summarize(compiler, load(folder, compiler), writer)
