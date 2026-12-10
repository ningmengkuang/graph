import re, sys
path = sys.argv[1] if len(sys.argv) > 1 else "deepseek_scratch/e4.txt"
pat = re.compile(r"entrance=(\d+) target=(\d+).*seglen=(\d+).*E\(e\)=(\d+) E\(t\)=(\d+) exp=(-?\d+)")
cur_e = None
tot = 0
exp = None
bad = []
for line in open(path, encoding="utf-8", errors="replace"):
    if line.startswith("[open] ") and "inner-left" not in line:
        continue
    if not line.startswith("[seg]"):
        # flush
        continue
    m = pat.search(line)
    if not m:
        continue
    e, t, sl, Ee, Et, ex = map(int, m.groups())
    if cur_e is not None and e != cur_e:
        if tot != exp:
            bad.append((cur_e, t, tot, exp))
        tot = 0
    cur_e = e
    exp = ex
    tot += sl - 1
if cur_e is not None and tot != exp:
    bad.append((cur_e, None, tot, exp))
print("violations:", len(bad))
for b in bad[:40]:
    print("  entrance=%s got=%s expected=%s" % (b[0], b[2], b[3]))
