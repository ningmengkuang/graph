import random, subprocess, sys, os

MV = r'F:\school\course\problemsolving\3\matching\implementation\mv.exe'

def brute(n, edges):
    # max matching by DP over bitmask
    adj = [0]*n
    for u,v in edges:
        adj[u] |= 1<<v
        adj[v] |= 1<<u
    from functools import lru_cache
    @lru_cache(maxsize=None)
    def f(mask):
        # pick lowest set bit
        if mask == 0: return 0
        i = (mask & -mask).bit_length()-1
        best = f(mask & ~(1<<i))          # leave i unmatched
        m = adj[i] & mask & ~(1<<i)
        while m:
            j = (m & -m).bit_length()-1
            m &= m-1
            v = 1 + f(mask & ~(1<<i) & ~(1<<j))
            if v > best: best = v
        return best
    return f((1<<n)-1)

def run(variant, n, edges, timeout=20):
    inp = "%d %d\n" % (n, len(edges)) + "".join("%d %d\n" % (u+1, v+1) for u,v in edges)
    p = subprocess.run([MV, str(variant)], input=inp.encode(), capture_output=True, timeout=timeout)
    if p.returncode != 0:
        return None, p.stderr.decode()[:200]
    out = p.stdout.decode().split()
    card = int(out[0])
    mate = [int(x) for x in out[1:1+n]]
    # validate the matching
    for i in range(n):
        j = mate[i]
        if j == 0:
            continue
        if mate[j-1] != i+1 or not any((u == i and v == j-1) or (v == i and u == j-1) for u,v in edges):
            return -1, "invalid mate"
    return card, ""

random.seed(int(sys.argv[1]) if len(sys.argv) > 1 else 12345)
variants = [int(x) for x in (sys.argv[2].split(',') if len(sys.argv) > 2 else ['0','1','2','3'])]
bad = 0; tested = 0
for it in range(400):
    n = random.randint(4, 13)
    p = random.choice([0.15, 0.3, 0.5, 0.8])
    edges = [(u,v) for u in range(n) for v in range(u+1,n) if random.random() < p]
    opt = brute(n, edges)
    for var in variants:
        card, err = run(var, n, edges)
        tested += 1
        if card != opt:
            bad += 1
            print("MISMATCH var=%d n=%d opt=%d got=%s err=%s" % (var, n, opt, card, err))
            print(" ".join("%d-%d" % e for e in edges))
            if bad > 5: sys.exit(1)
print("tested=%d bad=%d" % (tested, bad))
