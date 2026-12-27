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
            c["skip"] += records and w == cap
            c["div"] += not records or w != cap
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

for guard in (False, True):
    work = Counter()
    dp = [0]
    first, last = 0, 0
    gl = wl = rows[0][1]
    gr = wr = rows[0][2]
    for j, (y, l, r) in enumerate(rows):
        best = dp[j] + r - l
        cut = j
        stable = guard and (l >= wl or gl == wl) and (r <= wr or gr == wr)
        work["stable" if stable else "full"] += 1
        stop = last if stable else first
        margin = 256 if stable or not guard else 512
        wl, wr = l, r
        i = j
        while i > stop:
            i -= 1
            work["visits"] += 1
            l = min(l, rows[i][1])
            r = max(r, rows[i][2])
            price = dp[i] + (r - l) * (j - i + 1)
            if price >= best + margin:
                break
            if price < best:
                wl, wr = l, r
                best, cut = price, i
        last = cut
        if stable:
            gl, gr = min(gl, l), max(gr, r)
        elif guard:
            first, gl, gr = i, l, r
        dp.append(best + 256)
    print("guard" if guard else "reverse", dict(work), "cost", dp[-1])
