import argparse
import csv
import hashlib
import io
import json
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile

from run_dispatch import inputs
from run_replays import run

base = Path(__file__).resolve().parent / "results/turn"
blind_seeds = (317, 1367, 4919, 7879, 9631)
target_seeds = blind_seeds + (10501, 12049, 13421, 15017)
digests = {
    "frames.zip": "115994728f6e8cf99635cea9f4635bf5c12131f2b08bb77f6b1b1a2d26ea9436",
    "sources.json": "a1b1240b0547a22feb2b8a082f0fb2fadac8a9ace6ad8bda2f9ccef3e3836045",
    "selection.json": "6bfffba1b05b22d2e53137cbb7ee2a74081f5ca6ddd0cb8a10d75d30ed1438f0",
}


def check(data, digest):
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError("input digest mismatch")


replica = {
    "frames.zip": "36fec318d2c4882a87cea3a7503a771bf32b12e2e67690eb9a4c4eb5447dd5c7",
    "sources.json": "e4f82eb31c9a7803565860c60e8bd5abce9492cf44e5bf81f6bebb4da885d441",
    "selection.json": "89b48b02f281ff9b098a3c6c71fb08ecf1a282a85ebd42108d47c07b60022da8",
}
followup = ("confirm", "repeat", "check")


def blind(folder, archive, is_replica=False):
    for name, digest in (replica if is_replica else digests).items():
        check((archive / name).read_bytes(), digest)
    clips = json.loads((archive / "sources.json").read_text())["clips"]
    cases = []
    with ZipFile(archive / "frames.zip") as z:
        if len(clips) != (4 if is_replica else 7) or len(z.namelist()) != len(clips):
            raise ValueError("unexpected number of clips")
        for clip in clips:
            name = clip["name"]
            data = z.read(name + ".txt")
            check(data, clip["trace_sha256"])
            pairs = clip["pairs"]
            seen = set()
            prev = (0, -1)
            rows = data.splitlines()
            for row in rows:
                pair, y, l, r = map(int, row.split())
                if not (1 <= pair <= pairs and (pair, y) > prev and 0 <= y < clip["height"]
                        and 0 <= l < r <= clip["width"]):
                    raise ValueError((name, row))
                seen.add(pair)
                prev = pair, y
            missing = sorted(set(range(1, pairs + 1)) - seen)
            if (missing != clip["empty_pairs"] or len(rows) != clip["rows"]
                    or pairs != clip["frames"] - 1):
                raise ValueError(name)
            for fee in (3, 12, 256):
                path = folder / f"{name}_f{fee}.txt"
                path.write_bytes(data)
                cases.append((fee, pairs, path))
    return cases


def flags(cases):
    for fee, pairs, path in cases:
        yield f"--fee={fee}"
        if pairs:
            yield f"--pairs={pairs}"
        yield path


def measure(builds, out, cases, seeds):
    target = "confirm" if out.name in followup else "turn"
    names = {path.stem for _, _, path in cases}
    if len(names) != len(cases):
        raise ValueError("duplicate input")
    out.mkdir(parents=True, exist_ok=True)
    for label, build in builds.items():
        raw = run(build / (target + "_heap"), list(flags(cases)))
        if {r["input"] for r in csv.DictReader(io.StringIO(raw))} != names:
            raise ValueError("missing plans")
        (out / f"{label}-heap.csv").write_text(raw)
    for i, seed in enumerate(seeds):
        shift = 11 * i % len(cases)
        args = list(flags(cases[shift:] + cases[:shift]))
        for label in list(builds)[::1 if i % 2 == 0 else -1]:
            print(out.name, label, seed, flush=True)
            raw = run(builds[label] / (target + "_time"), args, seed)
            with (out / f"{label}-time.csv").open("a" if i else "w", newline="") as file:
                reader = csv.reader(io.StringIO(raw))
                writer = csv.writer(file, lineterminator="\n")
                header = next(reader)
                if not i:
                    writer.writerow(["seed", *header])
                for row in reader:
                    writer.writerow([seed, *row])


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("gcc", type=Path)
    parser.add_argument("clang", type=Path)
    parser.add_argument("out", type=Path)
    parser.add_argument("--study", choices=["target", "known", "blind", *followup], required=True)
    parser.add_argument("--archive", type=Path)
    args = parser.parse_args()
    with TemporaryDirectory() as tmp:
        folder = Path(tmp)
        if args.study in ("blind", "confirm", "repeat"):
            confirm = args.study == "confirm"
            archive = args.archive or base / ("replica" if confirm else "frames")
            cases = blind(folder, archive, confirm)
            seeds = blind_seeds
        else:
            cases = [(fee, 0, path) for fee, path in inputs(folder)]
            seeds = blind_seeds[:3]
            if args.study in ("target", "check"):
                cases = [case for case in cases if case[2].stem == "shuttle_f256"]
                seeds = target_seeds
        measure({"gcc": args.gcc.resolve(), "clang": args.clang.resolve()},
                args.out / args.study, cases, seeds)
