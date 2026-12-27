"""Recreate the two evaluation sets from pinned public UI demonstrations."""

import hashlib
import io
import json
import sys
from pathlib import Path
from urllib.request import urlopen

from PIL import Image

from extract_frames import changed_rows


def build(clip, folder):
    with urlopen(clip["url"], timeout=60) as response:
        data = response.read()
    if hashlib.sha256(data).hexdigest() != clip["sha256"]:
        raise ValueError(f"Source mismatch for {clip['name']}")
    lines = []
    with Image.open(io.BytesIO(data), formats=["GIF"]) as image:
        first = clip["first_pair"]
        image.seek(first - 1)
        old = image.convert("RGBA")
        for index in range(first, clip["last_pair"] + 1):
            image.seek(index)
            new = image.convert("RGBA")
            for y, left, right in changed_rows(old, new):
                lines.append(f"{index} {y} {left} {right}\n")
            old = new
    rows = "".join(lines).encode("ascii")
    if hashlib.sha256(rows).hexdigest() != clip["trace_sha256"]:
        raise ValueError(f"Trace mismatch for {clip['name']}")
    (folder / f"{clip['name']}.txt").write_bytes(rows)


if __name__ == "__main__":
    folder = Path(sys.argv[1] if len(sys.argv) > 1 else "build/unseen")
    folder.mkdir(exist_ok=True, parents=True)
    manifest = Path(__file__).parent / "results/replay/sources.json"
    for clip in json.loads(manifest.read_text())["clips"]:
        build(clip, folder)
        print(clip["name"], clip["rows"])
