"""Check that each C++ example can be compiled on its own."""

import os
import re
import subprocess
from pathlib import Path

root = Path(__file__).resolve().parents[1]
compiler = os.getenv("CXX", "g++")
count = 0
for path in [root / "README.md", *sorted((root / "docs").glob("*.md"))]:
    for example in re.findall(r"^```cpp\n(.*?)^```", path.read_text(), re.M | re.S):
        print(f"{compiler}  {path.name}", flush=True)
        subprocess.run([compiler, "-std=c++26", "-Wall", "-Wextra", "-Werror", "-Iinclude",
                        "-fsyntax-only", "-x", "c++", "-"], cwd=root, input=example, text=True, check=True)
        count += 1
if count == 0:
    raise RuntimeError("No C++ examples found")
