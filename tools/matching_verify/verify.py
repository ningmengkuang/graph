# deepseekV4.1 independent verification of mv.exe (different methodology from
# the Kimi K3 harness):
#   * matching validity is checked directly (symmetry, edges exist, no double use)
#   * maximality is checked independently of any reference implementation by
#     exhaustively searching for an AUGMENTING PATH w.r.t. the produced matching
#     (brute-force alternating DFS).  A matching is maximum iff no augmenting
#     path exists (Berge), so this verifies optimality from first principles.
# Usage: python verify.py [graphs] [seed]
import subprocess, sys, os, random

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
MV = os.path.join(ROOT, "mv.exe")


def has_augmenting_path(n, adj, mate):
    """Exhaustive search for an alternating path between two free vertices.
    adj: adjacency lists; mate[v] = partner or -1."""
    free = [v for v in range(n) if mate[v] < 0]
    sys.setrecursionlimit(100000)

    def dfs(v, used):
        # v is reached by an UNMATCHED edge; try its matched edge next
        w = mate[v]
        if w < 0:
            return True                       # reached a free vertex -> augmenting path
        if w in used:
            return False
        used.add(w)
        res = False
        for u in adj[w]:
            if u in used:
                continue
            if mate[u] == w:
                continue                      # matched edge back
            used.add(u)
            if dfs(u, used):
                res = True
            used.discard(u)
            if res:
                break
        used.discard(w)
        return res

    for f in free:
        used = {f}
        for u in adj[f]:
            if u in used or mate[u] == f:
                continue
            used2 = set(used)
            used2.add(u)
            if dfs(u, used2):
                return True
    return False


def check(n, edges, mate_list):
    """mate_list: 1-indexed partners, 0 = free.  Returns error string or None."""
    e = set()
    for u, v in edges:
        e.add((u, v)); e.add((v, u))
    mate = [m - 1 for m in mate_list]
    seen = set()
    matched_edges = 0
    for v in range(n):
        p = mate[v]
        if p < 0:
            continue
        if p >= n or p == v:
            return f"bad partner for {v}: {p}"
        if mate[p] != v:
            return f"asymmetric mate at {v}/{p}"
        if (v, p) not in e:
            return f"matched pair {v}-{p} is not an edge"
        if v not in seen:
            seen.add(v); seen.add(p); matched_edges += 1
    adj = [[] for _ in range(n)]
    for u, v in edges:
        adj[u].append(v); adj[v].append(u)
    if has_augmenting_path(n, adj, mate):
        return "augmenting path exists -> matching is NOT maximum (Berge)"
    return None


def run_mv(variant, gtext):
    r = subprocess.run([MV, str(variant)], input=gtext, capture_output=True, text=True, timeout=60)
    if r.returncode != 0:
        return None, f"crash rc={r.returncode}"
    t = r.stdout.split()
    return (int(t[0]), [int(x) for x in t[1:]]), None


def gen(rng, trial):
    kind = trial % 4
    if kind == 0:
        n = rng.randint(4, 18)
        edges = set()
        for i in range(0, n - 2, 3):                       # triangle chains
            edges.update([(i, i+1), (i+1, i+2), (i+2, i)])
        for _ in range(rng.randint(0, n)):
            a, b = rng.randrange(n), rng.randrange(n)
            if a != b: edges.add((min(a, b), max(a, b)))
        return n, sorted(edges)
    if kind == 1:
        n = rng.randint(4, 16)
        p = rng.uniform(0.2, 0.7)
        return n, [(a, b) for a in range(n) for b in range(a+1, n) if rng.random() < p]
    if kind == 2:
        n = rng.randint(5, 20)
        m = rng.randint(0, 2 * n)
        edges = set()
        while len(edges) < m:
            a, b = rng.randrange(n), rng.randrange(n)
            if a != b: edges.add((min(a, b), max(a, b)))
        return n, sorted(edges)
    n = rng.randint(3, 12)
    return n, [(a, a+1) for a in range(n-1)] + ([(n-1, 0)] if n > 2 and rng.random() < 0.5 else [])


def main():
    trials = int(sys.argv[1]) if len(sys.argv) > 1 else 600
    seed = int(sys.argv[2]) if len(sys.argv) > 2 else 2026
    rng = random.Random(seed)
    total = fails = 0
    for t in range(trials):
        n, edges = gen(rng, t)
        gtext = f"{n} {len(edges)}\n" + "".join(f"{u+1} {v+1}\n" for u, v in edges)
        for variant in (0, 1, 2, 3):
            total += 1
            res, err = run_mv(variant, gtext)
            if err:
                fails += 1
                print(f"[FAIL] trial={t} v{variant} {err}")
                continue
            card, mate_list = res
            problem = check(n, edges, mate_list)
            if problem:
                fails += 1
                print(f"[FAIL] trial={t} v{variant} n={n} m={len(edges)} card={card}: {problem}")
                with open(os.path.join(HERE, "deepseek_fail.txt"), "w") as f:
                    f.write(gtext)
    print(f"deepseekV4.1 independent verification: {total - fails}/{total} runs passed "
          f"({trials} graphs x 4 variants, seed {seed})")
    sys.exit(1 if fails else 0)


if __name__ == "__main__":
    main()
