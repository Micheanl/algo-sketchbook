from collections import Counter
from zipfile import ZipFile

with ZipFile("bench/results/dispatch/inputs.zip") as archive:
    rows = [list(map(int, r.split()))[1:] for r in archive.read("synthetic/shuttle.txt").splitlines()]

for records in (False, True):
    c, dp, live = Counter(), [0], []
    for j, (y, l, r) in enumerate(rows):
        keep = []
        best = dp[-1] + r - l
        width = limit = 0
        for i, a, b, cap in live:
            c["visits"] += 1
            a, b = min(a, l), max(b, r)
            w, h = b - a, y - rows[i][0]
            above = dp[i] + w * h
            if w > cap or above >= dp[-1]:
                continue
            c["eligible"] += 1
            c["skip"] += w == cap
            c["div"] += w != cap
            direct = (dp[-1] - dp[i] - 1) // h
            if direct != w + (dp[-1] - above - 1) // h:
                raise ValueError("different quotients")
            cap = min(cap, direct)
            if records and w == width:
                c["equal"] += 1
                if cap <= limit:
                    c["pruned"] += 1
                    continue
            keep.append((i, a, b, cap))
            width, limit = w, cap
            best = min(best, above + w)
        keep.append((j, l, r, 1 << 60))
        live = keep
        c["peak"] = max(c["peak"], len(live))
        dp.append(best + 256)
    print("two-sided" if records else "one-sided", dict(c), "cost", dp[-1])
