import hashlib
import io
import json
from pathlib import Path
import sys
from urllib.request import Request, urlopen

import PIL
from PIL import Image, ImageChops


SOURCES = [
    ("launcher", "microsoft/PowerToys", "bc4e1883ba70751c937d0da3dc10166436ded72b",
     "doc/images/launcher/plugins/sys.gif",
     "6189ae012a78b9c4f115f986692b5748b38694feedcd3c031dd4c7dbd00bf3a4"),
    ("sidebar", "flameshot-org/flameshot", "36a6cd27128ac23fdc58b96e7172e460b9682b82",
     "docs/images/sidebar.gif",
     "a407e89754231d69c986b9918a737466a2657e6485438fd151b6d7923bbc4ea1"),
    ("terminal", "asciinema/agg", "b27111e78b17e7c6eb4f7af89fecef25e3fa6841",
     "demo.gif",
     "4b9ab496bb7829175f4940f255b7a78640810f0bdcdda527c941255d9c75cc67"),
    ("suggestions", "microsoft/terminal", "105bb39c99541ebe0e3a52ba4e8815b6d2bac2b9",
     "doc/specs/%231595%20-%20Suggestions%20UI/command-history-suggestions.gif",
     "aaed07b6ddf8250ae98c3949a8ae083977e88ebabd88e4ed1792971b01406733"),
]


def changed_rows(previous, current):
    diff = ImageChops.difference(previous, current)
    bounds = diff.getbbox(alpha_only=False)
    if bounds:
        left, top, right, bottom = bounds
        for y in range(top, bottom):
            row = diff.crop((left, y, right, y + 1)).getbbox(alpha_only=False)
            if row:
                yield y, left + row[0], left + row[2]


def extract(name, repo, revision, path, digest, folder):
    url = f"https://api.github.com/repos/{repo}/contents/{path}?ref={revision}"
    request = Request(url, headers={"Accept": "application/vnd.github.raw+json"})
    with urlopen(request, timeout=60) as response:
        data = response.read()
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f"Source checksum mismatch for {name}")

    lines = []
    counts = []
    with Image.open(io.BytesIO(data), formats=["GIF"]) as image:
        width, height = image.size
        frames = image.n_frames
        previous = image.convert("RGBA")
        for frame in range(1, min(frames, 65)):
            image.seek(frame)
            current = image.convert("RGBA")
            rows = list(changed_rows(previous, current))
            counts.append(len(rows))
            for y, left, right in rows:
                lines.append(f"{frame} {y} {left} {right}\n")
            previous = current

    trace = "".join(lines).encode("ascii")
    (folder / f"{name}.txt").write_bytes(trace)
    return {
        "name": name, "url": url,
        "source": f"https://github.com/{repo}/blob/{revision}/{path}",
        "sha256": digest, "width": width, "height": height, "frames": frames,
        "pairs": len(counts), "unchanged": counts.count(0),
        "unchanged_frames": [i for i, n in enumerate(counts, 1) if n == 0],
        "rows": sum(counts), "max_rows": max(counts, default=0),
        "trace_sha256": hashlib.sha256(trace).hexdigest(),
    }


if __name__ == "__main__":
    out = Path(sys.argv[1] if len(sys.argv) > 1 else "traces")
    out.mkdir(parents=True, exist_ok=True)
    clips = []
    for source in SOURCES:
        clip = extract(*source, out)
        clips.append(clip)
        print(clip, flush=True)
    info = {"pillow": PIL.__version__, "clips": clips}
    (out / "metadata.json").write_text(json.dumps(info, indent=2) + "\n", encoding="utf8")
