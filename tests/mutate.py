"""Compile a fresh copy of each changed header, then run its ordinary tests."""

import os
import resource
import signal
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
changes = [
    ("sequence", "matched = prefix.back();", "matched = 0;"),
    ("sequence", "std::ranges::lower_bound", "std::ranges::upper_bound"),
    ("sequence", "diagonal = above;", "diagonal = row[j];"),
    ("profile", "!(slope < low)", "low < slope"),
    ("profile", "edges[i] + 1 < edges[j]", "edges[i] + 1 <= edges[j]"),
    ("profile", "std::min(high, right)", "std::max(high, right)"),
    ("raster", "error >= std::max(dx, dy)", "error > std::max(dx, dy)"),
    ("raster", "numerator % denominator > 0", "numerator % denominator != 0"),
    ("raster", " || std::int64_t{bottom} - top > limit", ""),
    ("curves", "leave - enter <= ", "leave - enter < -"),
    ("route", "id != root && id % headings != heading", "id % headings != heading"),
    ("route", "fee.wall && near_wall(q)", "fee.wall && near_wall(p)"),
]


def run(module, before="", after=""):
    with TemporaryDirectory() as folder:
        path = Path("sketch") / f"{module}.hpp"
        source = (root / "include" / path).read_text()
        if before:
            if source.count(before) != 1:
                raise ValueError(f"Check the replacement in {path}: {before}")
            altered = Path(folder) / path
            altered.parent.mkdir()
            altered.write_text(source.replace(before, after))

        test = f"tests/{module}.cpp"
        exe = Path(folder) / "test"
        command = [os.getenv("CXX", "g++"), "-std=c++26", "-O2", "-DNDEBUG",
                   "-I", folder, "-Iinclude", "-Iinclude/sketch", test, "-o", exe]
        subprocess.run(command, cwd=root, check=True, timeout=60)
        result = subprocess.run([exe], capture_output=True, text=True, timeout=10)
        if not before:
            result.check_returncode()
        elif result.returncode != -signal.SIGABRT or not result.stderr.startswith(test):
            raise RuntimeError(f"Expected a failed check in {test} after replacing {before}")
        else:
            print(f"{module}: {before} -> {after or '(removed)'}  {result.stderr.strip()}")


if __name__ == "__main__":
    resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    for name in sorted({change[0] for change in changes}):
        run(name)
    for change in changes:
        run(*change)
    print(f"Caught {len(changes)}/{len(changes)} mutations")
