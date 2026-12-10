import os, sys, random, subprocess, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mvlib import ROOT, EXE, check_valid, gen_connected_random, gen_multi_triangle, gen_triple_triangle

REF = os.path.join(ROOT, "deepseek_scratch", "ref_edmonds.exe")

def run_exe(exe, n, edges, args, timeout=180):
    lines = ["%d %d" % (n, len(edges))]
    for (u, v) in edges:
        lines.append("%d %d" % (u+1, v+1))
    inp = ("\n".join(lines) + "\n").encode()
    a = [exe] + args
    p = subprocess.run(a, input=inp, stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=timeout)
    return p.stdout.decode(), p.stderr.decode()

def main():
    seed = int(sys.argv[1]) if len(sys.argv) > 1 else 7
    count = int(sys.argv[2]) if len(sys.argv) > 2 else 20
    rng = random.Random(seed)
    tests = []
    for _ in range(count):
        style = rng.randrange(5)
        if style == 0:
            n = rng.randint(50, 400); p = rng.choice([0.005,0.01,0.02,0.05,0.1])
            e = [(i,j) for i in range(n) for j in range(i+1,n) if rng.random() < p]
        elif style == 1:
            n = rng.randint(50, 500); e = gen_connected_random(n, rng.randint(0, 2*n), rng)
        elif style == 2:
            k = rng.randint(3, 60); e = gen_multi_triangle(k)
            n = 3*k
            perm = list(range(n)); rng.shuffle(perm)
            e = sorted((min(perm[a],perm[b]),max(perm[a],perm[b])) for a,b in e)
            e = list(set(e))
        elif style == 3:
            k = rng.randint(3, 40); e = gen_triple_triangle(k)
            n = 3*k
            perm = list(range(n)); rng.shuffle(perm)
            e = sorted((min(perm[a],perm[b]),max(perm[a],perm[b])) for a,b in e)
            e = list(set(e))
        else:
            n = rng.randint(50, 300)
            # grid-ish graph
            import math
            w = int(math.isqrt(n)) + 1
            e = []
            for r in range(w):
                for c in range(w):
                    v = r*w + c
                    if v >= n: continue
                    if c+1 < w and v+1 < n and rng.random() < 0.8: e.append((v, v+1))
                    if r+1 < w and v+w < n and rng.random() < 0.8: e.append((v, v+w))
            n = n
        tests.append((n, e))

    fails = 0
    for ti, (n, e) in enumerate(tests):
        # independent reference
        try:
            out, _ = run_exe(REF, n, e, [])
            refcard = int(out.split("\n")[0].strip())
        except Exception as ex:
            print("ref failed on test", ti, ex); refcard = None
        cards = []
        for v in [0,1,2,3]:
            out, err = run_exe(EXE, n, e, [str(v)])
            card = int(out.split("\n")[0].strip())
            mate = [int(x) for x in out.split("\n")[1].split()]
            bad = check_valid(n, e, card, mate)
            cards.append(card)
            if bad:
                print("INVALID test=%d v=%d n=%d m=%d: %s" % (ti, v, n, len(e), bad))
                fails += 1
            if refcard is not None and card != refcard:
                print("MISMATCH test=%d v=%d n=%d m=%d got=%d ref=%d" % (ti, v, n, len(e), card, refcard))
                fails += 1
        if len(set(cards)) > 1:
            print("VARIANTS DISAGREE test=%d n=%d m=%d cards=%s" % (ti, n, len(e), cards))
            fails += 1
    print("medium tests:", len(tests), "fails:", fails)
    return fails

if __name__ == "__main__":
    sys.exit(1 if main() > 0 else 0)
