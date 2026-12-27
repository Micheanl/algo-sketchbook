import argparse
import hashlib
import io
import json
import zipfile
from pathlib import Path
from urllib.request import Request, urlopen

HERE = Path(__file__).resolve().parent


def digest(data):
    return hashlib.sha256(data).hexdigest()


def download(clip):
    for key in ("url", "api"):
        try:
            request = Request(clip[key], headers={"Accept": "application/vnd.github.raw+json"})
            with urlopen(request, timeout=60) as response:
                data = response.read()
            if digest(data) == clip["sha256"]:
                return data
            raise ValueError(f"Source digest mismatch for {clip['name']}")
        except (OSError, ValueError):
            if key == "api":
                raise


def extract(data):
    from PIL import Image, ImageChops

    lines = []
    empty = []
    with Image.open(io.BytesIO(data), formats=["GIF"]) as image:
        width, height = image.size
        frames = image.n_frames
        old = image.convert("RGBA")
        for pair in range(1, frames):
            image.seek(pair)
            new = image.convert("RGBA")
            if new.size != (width, height):
                raise ValueError("Canvas size changed")
            diff = ImageChops.difference(old, new)
            old = new
            bounds = diff.getbbox(alpha_only=False)
            if not bounds:
                empty.append(pair)
                continue
            x0, y0, x1, y1 = bounds
            for y in range(y0, y1):
                span = diff.crop((x0, y, x1, y + 1)).getbbox(alpha_only=False)
                if span:
                    lines.append(f"{pair} {y} {x0 + span[0]} {x0 + span[2]}\n")
    rows = "".join(lines).encode("ascii")
    stats = dict(width=width, height=height, frames=frames, first_pair=1, last_pair=frames - 1,
                 pairs=frames - 1, empty_pairs=empty, rows=len(lines), trace_sha256=digest(rows))
    return rows, stats


def check(clip, data):
    if digest(data) != clip["trace_sha256"]:
        raise ValueError(f"Trace digest mismatch for {clip['name']}")
    present = set()
    last = (0, -1)
    count = 0
    for line in data.splitlines():
        pair, y, left, right = map(int, line.split())
        if not (last < (pair, y) and 1 <= pair < clip["frames"] and
                0 <= y < clip["height"] and 0 <= left < right <= clip["width"]):
            raise ValueError(f"Invalid row {line!r}")
        present.add(pair)
        last = pair, y
        count += 1
    missing = [i for i in range(1, clip["frames"]) if i not in present]
    if (clip["first_pair"] != 1 or clip["last_pair"] != clip["frames"] - 1 or
            clip["pairs"] != clip["last_pair"] or missing != clip["empty_pairs"] or
            count != clip["rows"]):
        raise ValueError(f"Coverage mismatch for {clip['name']}")


def main():
    args = argparse.ArgumentParser()
    args.add_argument("--rebuild", type=Path, metavar="DIR", help="Download and re-extract every source")
    opts = args.parse_args()
    selection = (HERE / "selection.json").read_bytes()
    meta = json.loads((HERE / "sources.json").read_bytes())
    if digest(selection) != meta["selection_sha256"]:
        raise ValueError("Source selection changed")
    with zipfile.ZipFile(HERE / "frames.zip") as archive:
        if archive.namelist() != [c["name"] + ".txt" for c in meta["clips"]]:
            raise ValueError("Archive members differ from the manifest")
        for source, clip in zip(json.loads(selection), meta["clips"], strict=True):
            if any(clip[key] != value for key, value in source.items()):
                raise ValueError("Source mismatch")
            name = clip["name"] + ".txt"
            rows = archive.read(name)
            check(clip, rows)
            if opts.rebuild:
                rebuilt, stats = extract(download(clip))
                if rebuilt != rows or source | stats != clip:
                    raise ValueError(f"Re-extraction mismatch for {name}")
                opts.rebuild.mkdir(parents=True, exist_ok=True)
                (opts.rebuild / name).write_bytes(rebuilt)
            print(name, clip["pairs"], "pairs,", clip["rows"], "rows")


if __name__ == "__main__":
    main()
