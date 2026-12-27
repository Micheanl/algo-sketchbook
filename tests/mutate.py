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
    ("image", "sum + count / 2", "sum"),
    ("image", "score > best.score", "score >= best.score"),
    ("image", "all - border_fee", "all + border_fee"),
    ("distance", " + (numerator % denominator > 0)", ""),
    ("distance", "offset < nearest", "offset <= nearest"),
    ("hull", "v.back(), p) <= 0", "v.back(), p) < 0"),
    ("hull", "std::pair{key(a), key(b)} < std::pair", "std::pair{key(a), key(b)} > std::pair"),
    ("hull", "return turn(v[lo], v[hi], p) >= 0;", "return turn(v[lo], v[hi], p) > 0;"),
    ("rays", "if (enter > leave)", "if (enter >= leave)"),
    ("rays", "u + v > area", "u + v >= area"),
    ("rays", "best && enter > best->hit.t", "best && enter >= best->hit.t"),
    ("ridge", "i - queue[head].step > radius", "i - queue[head].step >= radius"),
    ("ridge", "queue[tail - 1].value <= value", "queue[tail - 1].value < value"),
    ("ridge", "score > row[x]", "score >= row[x]"),
    ("upload", "width > s.limit || ", ""),
    ("upload", "(prefix - s.prefix - 1)", "(prefix - s.prefix)"),
    ("upload", "width * gap >=", "width * gap >"),
    ("frontier", "earlier.limit >= s.limit", "earlier.limit > s.limit"),
    ("frontier", "(best - s.prefix - 1)", "(best - s.prefix)"),
    ("frontier", "if (y != rows[j - 1].y + 1)", "if (false)"),
    ("frontier", "s.limit < width", "s.limit <= width"),
    ("runs", "if (!fee) return separate_rows(rows);", ""),
    ("runs", "rows[end].y == rows[end - 1].y + 1 &&", ""),
    ("runs", "s.limit <= last_limit", "s.limit < last_limit"),
    ("runs", "if (gap >= 3)", "if (gap >= 2)"),
    ("runs", "cost == best && s.index > cut", "cost == best && s.index < cut"),
    ("runs", "above + width * length", "above + width"),
    ("regular", "cost(mid) < cost(mid + 1)", "cost(mid) <= cost(mid + 1)"),
    ("regular", "std::min(i, extra)", "std::min(i / 2, extra)"),
    ("regular", "deficit + static_cast", "static_cast"),
    ("regular", "if (deficit > span", "if (deficit >= span"),
    ("certificate", "if (saving > 0)", "if (saving > 1)"),
    ("certificate", "three + 3 < added", "three + 6 < added"),
    ("certificate", "four < added + d3", "four < added"),
    ("certificate", "delta < w + 3", "delta <= w + 3"),
    ("certificate", "return separate_rows(rows, fee);", "return separate_rows(rows);"),
    ("relative", "if (growth > s.room)", "if (growth >= s.room)"),
    ("relative", "credit >= 2", "credit >= 3"),
    ("relative", "extra = 3 - best", "extra = 2 - best"),
    ("relative", "saved >= best", "saved > best"),
    ("runs", "width == last_width && above + 1 == prefix", "width == last_width"),
    ("runs", "if (cost <= best)", "if (cost < best)"),
    ("adaptive", "dp[i] + area + fee < best", "dp[i] + area + fee <= best"),
    ("adaptive", "if (dp[i] + area >= best)", "if (dp[i] + area + fee >= best)"),
    ("monotone", "first = cut;", "first = j;"),
    ("monotone", "dp[i] + area + fee < best", "dp[i] + area + fee <= best"),
    ("monotone", "right(rows[j]) < right(rows[j - 1])", "right(rows[j]) <= right(rows[j - 1])"),
    ("adaptive", "fee <= 3 && early_repeat", "fee < 3 && early_repeat"),
    ("backward", "if (price < best)", "if (price <= best)"),
    ("backward", "price >= best + fee", "price >= best"),
    ("backward", "rows[end].y == rows[end - 1].y + 1", "true"),
    ("swing", "if (candidate < best)", "if (candidate <= best)"),
    ("swing", "Cost{fee} * 2", "Cost{fee}"),
    ("swing", "stable ? last : first", "last"),
    ("swing", "budget < 0", "budget <= 0"),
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
