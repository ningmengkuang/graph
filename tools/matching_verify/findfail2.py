import os, sys, random, subprocess
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mvlib import ROOT, EXE, check_valid
REF = os.path.join(ROOT, "deepseek_scratch", "ref_edmonds.exe")

def run(exe, n, edges, args, env=None):
    lines = ["%d %d" % (n, len(edges))]
    for (u, v) in edges:
        lines.append("%d %d" % (u+1, v+1))
    inp = ("\n".join(lines) + "\n").encode()
    e = dict(os.environ)
    if env: e.update(env)
    p = subprocess.run([exe] + args, input=inp, stdout=subprocess.PIPE,
                       stderr=subprocess.PIPE, timeout=120, env=e)
    return p.stdout.decode(), p.stderr.decode()

def diag(err):
    for line in err.split("\n"):
        if line.startswith("[diag]"):
            d = {}
            for part in line.replace("[diag]", "").split():
                k, v = part.split("=")
                d[k] = int(v)
            return d
    return {}

def main():
    seed = int(sys.argv[1]) if len(sys.argv) > 1 else 1
    iters = int(sys.argv[2]) if len(sys.argv) > 2 else 400
    rng = random.Random(seed)
    best = None
    for it in range(iters):
        n = rng.randint(60, 220)
        style = rng.randrange(3)
        if style == 0:
            p = rng.choice([0.1,0.15,0.2,0.3])
            e = [(i,j) for i in range(n) for j in range(i+1,n) if rng.random()<p]
        elif style == 1:
            e = set()
            perm = list(range(n)); rng.shuffle(perm)
            for i in range(1,n):
                j = rng.randrange(i); a,b = perm[i],perm[j]; e.add((min(a,b),max(a,b)))
            for _ in range(rng.randint(n,3*n)):
                a = rng.randrange(n); b = rng.randrange(n)
                if a!=b: e.add((min(a,b),max(a,b)))
            e = sorted(e)
        else:
            k = rng.randint(20, 70)
            e = []
            for i in range(k):
                e += [(3*i,3*i+1),(3*i+1,3*i+2),(3*i+2,3*i)]
            for i in range(k-1):
                if rng.random() < 0.5:
                    e.append((3*i, 3*i+3))
                else:
                    e += [(3*i,3*i+3),(3*i+1,3*i+4),(3*i+2,3*i+5)]
            n = 3*k
            perm = list(range(n)); rng.shuffle(perm)
            e = sorted(set((min(perm[a],perm[b]),max(perm[a],perm[b])) for a,b in e))
        for v in [0,1,2,3]:
            out, err = run(EXE, n, e, [str(v)], {"MV_DEBUG":"1"})
            d = diag(err)
            if d.get("verifyfail",0) or d.get("exhaust",0) or d.get("latebridge",0):
                print("TRIGGER it=%d n=%d m=%d v=%d %s" % (it, n, len(e), v, d))
                print("  edges:", e)
                if best is None or n < best[0]:
                    best = (n, e, v, d)
                break
        if best and best[0] <= 20:
            break
    if best:
        print("SMALLEST n=%d v=%d %s" % (best[0], best[2], best[3]))
        print(best[1])
        with open(os.path.join(ROOT,"deepseek_scratch","fail_case.txt"),"w") as f:
            f.write("%d %d\n" % (best[0], len(best[1])))
            for a,b in best[1]:
                f.write("%d %d\n" % (a+1,b+1))
    else:
        print("no trigger found in", iters, "iters")

main()
