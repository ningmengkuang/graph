# Runs all 4 variants of mv.exe on P6113_4.in (Luogu P6113 general-graph
# matching template test: n=1000, m=2768, expected matching size 500),
# validates the matching and checks against the known answer.
import subprocess, sys, os

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
MV = os.path.join(ROOT, "mv.exe")
sys.path.insert(0, HERE)
from brute import validate


def parse_graph(text):
    t = text.split()
    n = int(t[0]); m = int(t[1])
    edges = [(int(t[2 + 2 * i]) - 1, int(t[3 + 2 * i]) - 1) for i in range(m)]
    return n, edges


def main():
    gtext = open(os.path.join(ROOT, "P6113_4.in")).read()
    n, edges = parse_graph(gtext)
    expected = int(open(os.path.join(ROOT, "P6113_4.out")).read().split()[0])
    print(f"P6113_4: n={n} m={len(edges)} expected_size={expected}")
    ok_all = True
    for v in (0, 1, 2, 3):
        r = subprocess.run([MV, str(v)], input=gtext, capture_output=True, text=True, timeout=120)
        if r.returncode != 0:
            print(f"  variant {v}: CRASH rc={r.returncode} {r.stderr[:200]}")
            ok_all = False
            continue
        t = r.stdout.split()
        size = int(t[0])
        mate = [int(x) for x in t[1:]]
        ok, msg, msize = validate(n, edges, mate)
        status = "PASS" if (ok and size == expected and msize == size) else "FAIL"
        if status == "FAIL":
            ok_all = False
        print(f"  variant {v}: size={size} valid={ok}({msg}) {r.stderr.strip()} -> {status}")
    sys.exit(0 if ok_all else 1)


if __name__ == "__main__":
    main()
