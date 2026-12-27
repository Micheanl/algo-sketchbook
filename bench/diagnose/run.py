import hashlib
import io
import os
import random
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

revision = "39108aa0fa673a918c0c8472a17a2f7766530fd6"
here = Path(__file__).resolve().parent


def original(path):
    return subprocess.check_output(["git", "show", f"{revision}:{path}"])


def patch(folder, name, pairs):
    path = folder / name
    data = path.read_text()
    for before, after in pairs:
        if data.count(before) != 1:
            raise ValueError(before)
        data = data.replace(before, after)
    path.write_text(data)


def prepare(folder):
    names = subprocess.check_output(
        ["git", "ls-tree", "-r", "--name-only", revision, "include", "bench", "tests"], text=True
    )
    for name in names.splitlines():
        if name.endswith(".hpp") or name in ("bench/dispatch.cpp", "bench/time.cpp"):
            path = folder / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(original(name))
    with zipfile.ZipFile(io.BytesIO(original("bench/results/dispatch/inputs.zip"))) as archive:
        data = archive.read("synthetic/shuttle.txt")
    if (
        hashlib.sha256(data).hexdigest()
        != "2cc3a7e2ecc77d8d0b819b14a309c8798719ddd9d9241111c32d07db407930d3"
    ):
        raise ValueError("unexpected input")
    (folder / "shuttle.txt").write_bytes(data)
    patch(
        folder,
        "include/sketch/runs.hpp",
        [
            ("bool narrow = false;", "bool narrow = false; int probe = 0;"),
            (
                "static_assert(options.records);",
                "static_assert(options.records || options.probe < 0);",
            ),
            (
                "if (s.limit != width) {",
                """if constexpr (options.probe == 2 || options.probe == 4 || options.probe == -2) {
                    s.limit = std::min(s.limit, (prefix - s.prefix - 1) / gap);
                } else if constexpr (options.probe == 5) {
                    if (s.limit != width)
                        s.limit = std::min(s.limit, (prefix - s.prefix - 1) / gap);
                } else if (options.probe == 1 || s.limit != width) {""",
            ),
            (
                "width == last_width && s.limit <= last_limit",
                """width == last_width && s.limit <=
                    ((options.probe == 3 || options.probe == 4) ? live[kept-1].limit : last_limit)""",
            ),
        ],
    )
    patch(
        folder,
        "bench/dispatch.cpp",
        [
            (
                "void profile(",
                """template <int probe> [[gnu::noinline]] UploadPlan kernel(Input rows, std::uint32_t fee) {
    CHECK(!detail::check_rows(rows));
    constexpr Options options{.group=false, .records=probe>=0, .flat_tie=true, .narrow=true, .probe=probe};
    return detail::scan_runs<false, options>(rows, fee, [](auto, auto, auto, auto) {});
}

void profile(""",
            ),
            (
                "if (counts) return profile(name, inputs, fee);",
                """CHECK(!counts && inputs.size()==1 && fee==256);
    for (auto& rows:inputs) {
        CHECK(!detail::check_rows(rows));
        detail::run_plan<Options{.records=false}>(rows,fee,[](auto,auto,auto,auto live){
            CHECK(live.size()<=96);
        });
    }""",
            ),
            (
                """trial("old_r", scan<Options{}>),
                   trial("before", detail::adaptive_plan<>), trial("release", plan_frontier)""",
                """trial("frozen", plan_frontier),
            trial("narrow",kernel<0>), trial("rem",kernel<1>), trial("direct",kernel<2>),
            trial("tail",kernel<3>), trial("both",kernel<4>), trial("direct_skip",kernel<5>),
            trial("no_records",kernel<-1>), trial("no_records_direct",kernel<-2>)""",
            ),
        ],
    )
    patch(
        folder,
        "bench/time.cpp",
        [
            ("void observe", '#include "pmu.hpp"\nvoid observe'),
            ("const auto seed", "Counters events; const auto seed"),
            (
                "const auto elapsed = batch(trial, counts[i]);",
                "events.start(); const auto elapsed = batch(trial, counts[i]); auto c = events.stop();",
            ),
            (
                "elapsed.count() <<",
                "elapsed.count(); for (std::size_t k=3;k<c.size();++k) std::cout<<','<<c[k]; std::cout <<",
            ),
            ("calls,total_ns", "calls,total_ns,cycles,instructions,branches,misses"),
        ],
    )


def study(folder):
    def run(*args, source=None):
        return subprocess.check_output(args, cwd=folder, input=source, text=True)

    prepare(folder)
    run(
        "g++",
        "-std=c++26",
        "-O3",
        "-DNDEBUG",
        "-DMOVING",
        "-Iinclude",
        "-I" + str(here),
        "-c",
        "bench/dispatch.cpp",
        "bench/time.cpp",
    )
    run("objcopy", "--set-section-alignment", ".text=1", "dispatch.o", "solver.o")
    offsets = []
    for shift in (0, 16, 32, 48):
        asm = ".text\n.balign 64\n" + "nop\n" * shift + '.section .note.GNU-stack,"",@progbits\n'
        run("as", "-o", "pad.o", source=asm)
        target = f"counter{shift}"
        run("g++", "pad.o", "solver.o", "time.o", "-o", target)
        address = [
            int(line.split()[0], 16) - shift
            for line in run("nm", "-nC", target).splitlines()
            if " t " in line
            and "scan_runs<false" in line
            and "::kernel<" in line
            and "cold" not in line
        ]
        if not address or (offsets and offsets != address):
            raise ValueError("kernel addresses did not shift as expected")
        offsets = address

    order = [(shift, seed) for shift in (0, 16, 32, 48) for seed in (317, 1367, 4919)]
    random.Random(911).shuffle(order)
    for index, (shift, seed) in enumerate(order):
        output = run("env", f"SKETCH_SEED={seed}", f"./counter{shift}", "--fee=256", "shuttle.txt")
        lines = output.splitlines()
        if len(lines) != 111:
            raise ValueError(output)
        if index == 0:
            print("shift,seed," + lines[0])
        for line in lines[1:]:
            print(f"{shift},{seed},{line}")


if __name__ == "__main__":
    if len(os.sched_getaffinity(0)) != 1:
        sys.exit("Pin to a single CPU with taskset")
    with tempfile.TemporaryDirectory() as folder:
        study(Path(folder))
