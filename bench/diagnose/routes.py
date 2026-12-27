import sys
import json
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile

here = Path(__file__).resolve().parent
study = sys.argv[1] if len(sys.argv) > 1 else "first"
if study not in {"first", "repeat", "confirm"}:
    raise ValueError(study)
frames = here.parent / "results/turn" / ("replica" if study == "confirm" else "frames")
clips = json.loads((frames / "sources.json").read_text())["clips"]
print("input,fee,pairs,empty,rows,tiny,run_attempts,run_plans,turn_attempts,turn_plans,cost")
with TemporaryDirectory() as work, ZipFile(frames / "frames.zip") as z:
    exe = Path(work) / "routes"
    subprocess.run(["g++", "-std=c++26", "-O2", "-Iinclude", here / "routes.cpp",
                    "-o", exe], check=True)
    trace = Path(work) / "rows.txt"
    for clip in clips:
        trace.write_bytes(z.read(clip["name"] + ".txt"))
        for fee in (3, 12, 256):
            result = subprocess.check_output(
                [exe, str(clip["pairs"]), str(fee), trace, study], text=True
            ).strip()
            if list(map(int, result.split(",")[:3])) != [
                clip["pairs"], len(clip["empty_pairs"]), clip["rows"]
            ]:
                raise ValueError("coverage mismatch")
            print(clip["name"], fee, result, sep=",")
