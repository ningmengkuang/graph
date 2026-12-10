import re, sys
path = sys.argv[1] if len(sys.argv) > 1 else "deepseek_scratch/e4.txt"
pat = re.compile(r"entrance=(\d+) target=(\d+).*seglen=(\d+).*E\(e\)=(\d+) E\(t\)=(\d+) exp=(-?\d+)")
bad = []
for line in open(path, encoding="utf-8", errors="replace"):
    if not line.startswith("[seg]"):
        continue
    m = pat.search(line)
    if not m:
        continue
    e, t, sl, Ee, Et, exp = map(int, m.groups())
    if sl - 1 != exp:
        bad.append((e, t, sl - 1, exp))
print("violations:", len(bad))
for b in bad[:40]:
    print("  entrance=%d target=%d got=%d expected=%d" % b)
