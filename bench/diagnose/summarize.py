import csv
import sys
from collections import defaultdict
from statistics import median

methods = (
    "grouped_h",
    "frozen",
    "narrow",
    "rem",
    "direct",
    "direct_skip",
    "tail",
    "both",
    "no_records",
    "no_records_direct",
)
cases = [(s, t) for s in ("0", "16", "32", "48") for t in ("317", "1367", "4919")]
fields = ("total_ns", "cycles", "instructions", "branches", "misses")
groups = defaultdict(dict)
for row in csv.DictReader(sys.stdin):
    key = row["method"], (row["shift"], row["seed"])
    iteration = int(row["round"])
    if row["input"] != "shuttle" or iteration in groups[key]:
        raise ValueError(row)
    groups[key][iteration] = [int(row[f]) / int(row["calls"]) for f in fields]

if set(groups) != {(m, k) for m in methods for k in cases}:
    raise ValueError("missing or unexpected process")
for rounds in groups.values():
    if set(rounds) != set(range(1, 12)):
        raise ValueError("incomplete process")
samples = {key: list(map(median, zip(*rows.values()))) for key, rows in groups.items()}
out = csv.writer(sys.stdout, lineterminator="\n")
out.writerow(["method", "us", *fields[1:], "min_G", "median_G", "max_G", "wins_G", "wins_narrow"])
for method in methods:
    times, *events = map(median, zip(*(samples[method, c] for c in cases)))
    ratios = [samples["grouped_h", c][0] / samples[method, c][0] for c in cases]
    gains = [samples["narrow", c][0] > samples[method, c][0] for c in cases]
    out.writerow(
        [
            method,
            f"{times / 1000:.2f}",
            *(f"{e:.0f}" for e in events),
            *(f"{f(ratios):.3f}" for f in (min, median, max)),
            sum(v > 1 for v in ratios),
            sum(gains),
        ]
    )
