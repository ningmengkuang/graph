import os, random, subprocess, sys, itertools

ROOT = r"F:\school\course\problemsolving\3\matching\implementation"
EXE = os.path.join(ROOT, "mv.exe")
sys.setrecursionlimit(100000)

def brute_force(n, edges):
    """maximum matching cardinality via bitmask DP (n <= ~22)"""
    adjmask = [0]*n
    elist = []
    for (u,v) in edges:
        if u == v: continue
        adjmask[u] |= 1 << v
        adjmask[v] |= 1 << u
        elist.append((u,v))
    from functools import lru_cache
    memo = {}
    def f(mask):
        if mask == 0: return 0
        r = memo.get(mask)
        if r is not None: return r
        # lowest set bit
        v = (mask & -mask).bit_length() - 1
        best = f(mask & ~(1 << v))          # v unmatched
        m = adjmask[v] & mask
        while m:
            b = m & -m
            u = b.bit_length() - 1
            m ^= b
            cand = 1 + f(mask & ~(1 << v) & ~(1 << u))
            if cand > best: best = cand
        memo[mask] = best
        return best
    return f((1 << n) - 1)

def check_valid(n, edges, card, mate):
    eset = set()
    for (u,v) in edges:
        if u==v: continue
        eset.add((min(u,v),max(u,v)))
    if len(mate) != n: return "mate length wrong"
    cnt = 0
    for i in range(n):
        m = mate[i]
        if m == 0: continue
        j = m-1
        if j < 0 or j >= n: return "mate out of range"
        if i == j: return "self mate"
        if mate[j] != i+1: return "asymmetric mate"
        if (min(i,j),max(i,j)) not in eset: return "mate not an edge"
        cnt += 1
    if cnt % 2 != 0: return "odd matched count"
    if cnt//2 != card: return "card mismatch with mate"
    return None

def run(n, edges, variant, timeout=60):
    lines = ["%d %d" % (n, len(edges))]
    for (u,v) in edges:
        lines.append("%d %d" % (u+1, v+1))
    inp = ("\n".join(lines) + "\n").encode()
    p = subprocess.run([EXE, str(variant)], input=inp, stdout=subprocess.PIPE,
                       stderr=subprocess.PIPE, timeout=timeout)
    out = p.stdout.decode().split("\n")
    card = int(out[0].strip())
    mate = [int(x) for x in out[1].split()]
    err = p.stderr.decode().strip()
    return card, mate, err

def gen_random(n, p, rng, allow_dup=False):
    edges = []
    for i in range(n):
        for j in range(i+1, n):
            if rng.random() < p:
                edges.append((i,j))
    if not allow_dup: return edges
    return edges

def gen_connected_random(n, extra, rng):
    edges = set()
    perm = list(range(n)); rng.shuffle(perm)
    for i in range(1, n):
        j = rng.randrange(i)
        a,b = perm[i], perm[j]
        edges.add((min(a,b),max(a,b)))
    for _ in range(extra):
        a = rng.randrange(n); b = rng.randrange(n)
        if a!=b: edges.add((min(a,b),max(a,b)))
    return sorted(edges)

def gen_blossom(rng):
    # several triangles sharing vertices plus extra edges
    n = rng.randint(5, 14)
    edges = set()
    for _ in range(rng.randint(1,3)):
        a = rng.randrange(n); b = rng.randrange(n); c = rng.randrange(n)
        if len({a,b,c}) == 3:
            for (x,y) in [(a,b),(b,c),(a,c)]: edges.add((min(x,y),max(x,y)))
    while len(edges) < rng.randint(3, n):
        a = rng.randrange(n); b = rng.randrange(n)
        if a!=b: edges.add((min(a,b),max(a,b)))
    return sorted(edges)

def gen_complete(n):
    return [(i,j) for i in range(n) for j in range(i+1,n)]

def gen_path(n):
    return [(i,i+1) for i in range(n-1)]

def gen_star(n):
    return [(0,i) for i in range(1,n)]

def gen_cycle(n):
    e = [(i,i+1) for i in range(n-1)]
    if n >= 3: e.append((n-1,0))
    return e

def gen_multi_triangle(k):
    """k triangles connected by single edges (one-connected triangles)"""
    n = 3*k
    e = []
    for i in range(k):
        e += [(3*i,3*i+1),(3*i+1,3*i+2),(3*i+2,3*i)]
    for i in range(k-1):
        a = 3*i + (i % 3)
        b = 3*i + 3 + (i % 3)
        if b < n: e.append((a,b))
    return e

def gen_triple_triangle(k):
    n = 3*k
    e = []
    for i in range(k):
        e += [(3*i,3*i+1),(3*i+1,3*i+2),(3*i+2,3*i)]
    for i in range(k-1):
        e += [(3*i,3*i+3),(3*i+1,3*i+4),(3*i+2,3*i+5)]
    return e
