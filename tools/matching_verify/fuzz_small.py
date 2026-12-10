# Differential fuzzer: mv.exe (4 variants) vs networkx on small blossom-heavy
# graphs. Writes the SMALLEST failing graph found to fuzz_min.txt.
# Usage: python fuzz_small.py [n_trials] [seed]
import subprocess, sys, os, random
import networkx as nx

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
MV = os.path.join(ROOT, "mv.exe")
sys.path.insert(0, HERE)
from brute import validate


def gen_blossom_heavy(rng):
    """Random graphs biased toward odd cycles / nested blossom structures."""
    kind = rng.randrange(5)
    if kind == 0:
        # triangle chains with random chords
        n = rng.randint(6, 30)
        edges = set()
        t = max(1, n // 3)
        for i in range(t):
            b = 3 * i
            if b + 2 < n:
                edges.update([(b, b+1), (b+1, b+2), (b+2, b)])
        for _ in range(rng.randint(1, n)):
            u, v = rng.randrange(n), rng.randrange(n)
            if u != v:
                edges.add((min(u, v), max(u, v)))
        return n, sorted(edges)
    if kind == 1:
        # dense random (blossom-rich)
        n = rng.randint(8, 40)
        p = rng.uniform(0.15, 0.6)
        edges = [(u, v) for u in range(n) for v in range(u+1, n) if rng.random() < p]
        return n, edges
    if kind == 2:
        # odd cycles linked by paths (paper's motivational structure)
        n = rng.randint(10, 50)
        edges = set()
        cyc = max(1, n // 5)
        for i in range(cyc):
            b = 5 * i
            if b + 4 < n:
                edges.update([(b, b+1), (b+1, b+2), (b+2, b+3), (b+3, b+4), (b+4, b)])
            if i > 0:
                edges.add((b - 1, b))
        for _ in range(rng.randint(0, n // 2)):
            u, v = rng.randrange(n), rng.randrange(n)
            if u != v:
                edges.add((min(u, v), max(u, v)))
        return n, sorted(edges)
    if kind == 3:
        # nested: triangles inside triangles (deep petals)
        n = rng.randint(9, 36)
        edges = set()
        for i in range(0, n - 2, 3):
            edges.update([(i, i+1), (i+1, i+2), (i+2, i)])
        for i in range(0, n - 5, 6):
            edges.update([(i, i+3), (i+1, i+4), (i+2, i+5)])
        for _ in range(rng.randint(0, 4)):
            u, v = rng.randrange(n), rng.randrange(n)
            if u != v:
                edges.add((min(u, v), max(u, v)))
        return n, sorted(edges)
    # sparse random
    n = rng.randint(6, 45)
    m = rng.randint(0, min(n * 3, n * (n - 1) // 2))
    edges = set()
    while len(edges) < m:
        u, v = rng.randrange(n), rng.randrange(n)
        if u != v:
            edges.add((min(u, v), max(u, v)))
    return n, sorted(edges)


def run_mv(v, gtext, timeout=20):
    try:
        return subprocess.run([MV, str(v)], input=gtext, capture_output=True, text=True, timeout=timeout)
    except subprocess.TimeoutExpired:
        return None


def main():
    trials = int(sys.argv[1]) if len(sys.argv) > 1 else 3000
    seed = int(sys.argv[2]) if len(sys.argv) > 2 else 42
    rng = random.Random(seed)
    best = None          # (n, m, gtext, desc)
    checked = 0
    fails = 0
    for t in range(trials):
        n, edges = gen_blossom_heavy(rng)
        gtext = f"{n} {len(edges)}\n" + "".join(f"{u+1} {v+1}\n" for u, v in edges)
        g = nx.Graph(); g.add_nodes_from(range(n)); g.add_edges_from(edges)
        exp = len(nx.max_weight_matching(g, maxcardinality=True))
        for v in (0, 1, 2, 3):
            r = run_mv(v, gtext)
            checked += 1
            if r is None:
                fails += 1
                desc = f"v{v} TIMEOUT n={n} m={len(edges)} trial={t}"
            elif r.returncode != 0:
                fails += 1
                desc = f"v{v} CRASH n={n} m={len(edges)} trial={t}"
            else:
                out = r.stdout.split()
                size = int(out[0])
                mate = [int(x) for x in out[1:]]
                ok, msg, ms = validate(n, edges, mate)
                if ok and size == exp and ms == size:
                    continue
                fails += 1
                desc = f"v{v} size={size} exp={exp} valid={ok}({msg}) n={n} m={len(edges)} trial={t}"
            print("[FAIL]", desc)
            if best is None or n < best[0] or (n == best[0] and len(edges) < best[1]):
                best = (n, len(edges), gtext, desc)
                with open(os.path.join(HERE, "fuzz_min.txt"), "w") as f:
                    f.write(gtext)
                print("   -> new smallest, saved to fuzz_min.txt")
            break  # next graph
        if t % 500 == 499:
            print(f"... {t+1}/{trials} graphs, fails={fails}")
    print(f"DONE: {checked} runs, {fails} failures")
    if best:
        print("smallest failure:", best[3])
    sys.exit(1 if fails else 0)


if __name__ == "__main__":
    main()
