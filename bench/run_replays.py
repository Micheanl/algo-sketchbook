"""Run the paired CPU-only benchmarks against the archived row intervals."""

import argparse
import csv
import hashlib
import io
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
from zipfile import ZipFile

here = Path(__file__).resolve().parent
seeds = (981, 1367, 2819, 4919, 7919)


def unpack(folder, dataset, archive):
    base = here / "results" / dataset
    clips = json.loads((base / "sources.json").read_text())["clips"]
    paths = []
    with ZipFile(base / archive) as zipped:
        for clip in clips:
            name = clip["name"] + ".txt"
            data = zipped.read(name)
            if hashlib.sha256(data).hexdigest() != clip["trace_sha256"]:
                raise ValueError(f"Stale trace: {name}")
            path = folder / name
            path.write_bytes(data)
            paths.append(path)
    return sorted(paths)


def run(exe, args, seed=981):
    result = subprocess.run([exe, *args], check=True, text=True, capture_output=True,
                            env=dict(os.environ, SKETCH_SEED=str(seed)))
    return result.stdout


def measure(builds, out, inputs):
    samples = {name: io.StringIO(newline="") for name in builds}
    counts = None
    for name, build in builds.items():
        operations = run(build / "replay_time", ["--counts", "--synthetic", *inputs])
        if counts is not None and counts != operations:
            raise ValueError("Operation counts differ across builds")
        counts = operations
        heap = run(build / "replay_heap", ["--synthetic", *inputs])
        (out / f"{name}-heap.csv").write_text(heap)
    (out / "counts.csv").write_text(counts)
    for i, seed in enumerate(seeds):
        shift = 3 * i % len(inputs)
        paths = inputs[shift:] + inputs[:shift]
        for name in list(builds)[::1 if i % 2 == 0 else -1]:
            print(f"{name} seed {seed}", flush=True)
            data = run(builds[name] / "replay_time", paths, seed)
            reader = csv.reader(io.StringIO(data))
            writer = csv.writer(samples[name], lineterminator="\n")
            header = next(reader)
            if i == 0:
                writer.writerow(["seed", *header])
            for row in reader:
                writer.writerow([seed, *row])
    for name, build in builds.items():
        (out / f"{name}-time.csv").write_text(samples[name].getvalue())
        data = run(build / "replay_time", ["--synthetic"])
        (out / f"{name}-synthetic.csv").write_text(data)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("gcc", type=Path)
    parser.add_argument("clang", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory() as tmp:
        inputs = unpack(Path(tmp), "frontier", "rows.zip")
        inputs += unpack(Path(tmp), "replay", "unseen.zip")
        measure({"gcc": args.gcc.resolve(), "clang": args.clang.resolve()}, args.output, inputs)
