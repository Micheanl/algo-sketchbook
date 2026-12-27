import csv
import io
import json
import sys
from collections import defaultdict
from pathlib import Path
from statistics import median
from zipfile import ZipFile

from run_turn import base, blind_seeds, target_seeds, followup

first_methods = ["G", "prior", "direct", "reverse", "guard", "new"]


def read(root, name):
    if (root / name).exists():
        raw = (root / name).read_text()
    else:
        with ZipFile(root / "samples.zip") as z:
            raw = z.read(name).decode()
    return csv.DictReader(io.StringIO(raw))


def cohorts(study):
    if study in ("target", "check"):
        return {"shuttle_f256": ["shuttle_f256"]}, target_seeds
    if study in ("blind", "repeat", "confirm"):
        folder = "replica" if study=="confirm" else "frames"
        clips = json.loads((base / folder / "sources.json").read_text())["clips"]
        return {f"frames_{fee}": [f"{c['name']}_f{fee}" for c in clips]
                for fee in (3, 12, 256)}, blind_seeds
    known = list(read(base.parent / "dispatch", "counts.csv"))[8:]
    groups = {"replays": [r["input"] for r in known[-11:]]}
    for fee in (3, 12, 256):
        groups[f"changing_{fee}"] = [r["input"] for r in known[:-11] if int(r["fee"]) == fee]
    return groups, blind_seeds[:3]


def results(root, study, cc):
    methods = ["G", "prior", "first", "new"] if study in followup else first_methods
    groups, seeds = cohorts(study)
    items = [s for names in groups.values() for s in names]
    if len(set(items)) != {"blind": 21, "known": 50, "target": 1, "check": 1, "repeat": 21, "confirm": 12}[study]:
        raise ValueError("missing cases")
    stem = f"{study}/{cc}"
    heap = {(r["input"], r["method"]): int(r["peak_bytes"])
            for r in read(root, stem + "-heap.csv")}
    keys = {(n, m) for n in items for m in methods}
    if set(heap) != keys:
        raise ValueError("missing heap results")
    raw = defaultdict(dict)
    for r in read(root, stem + "-time.csv"):
        key = r["input"], r["method"], int(r["seed"])
        k = int(r["round"])
        if k in raw[key] or int(r["total_ns"]) <= 0 or int(r["calls"]) <= 0:
            raise ValueError(r)
        raw[key][k] = int(r["total_ns"]) / int(r["calls"]) / 1000
    if set(raw) != {(n, m, s) for n, m in keys for s in seeds}:
        raise ValueError("missing or unexpected timing samples")
    if not all(set(x) == set(range(1, 12)) for x in raw.values()):
        raise ValueError("incomplete timing rounds")
    times = {key: median(v.values()) for key, v in raw.items()}
    groups.update({n: [n] for n in items})
    for name, names in groups.items():
        total = {m: sum(median(times[n, m, s] for s in seeds) for n in names) for m in methods}
        for m in methods:
            row = [study, cc, name, m, f"{total[m]:.6f}", max(heap[n, m] for n in names)]
            for ref in ("G", "prior"):
                paired = [sum(times[n, ref, s] for n in names) / sum(times[n, m, s] for n in names)
                          for s in seeds]
                row.extend([f"{x:.6f}" for x in (total[ref] / total[m], min(paired), max(paired))])
                row.append(sum(x > 1 for x in paired))
            yield row


if __name__ == "__main__":
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow(["study", "compiler", "input", "method", "us", "peak_bytes",
                  "G_ratio", "G_min", "G_max", "G_wins", "prior_ratio", "prior_min",
                  "prior_max", "prior_wins"])
    for study in ("target", "blind", "known", *followup):
        for cc in ("gcc", "clang"):
            out.writerows(results(Path(sys.argv[1]) if len(sys.argv) > 1 else base, study, cc))
