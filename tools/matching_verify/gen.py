# Graph generators for MV reproduction tests (Kimi K3 harness)
# Families follow the SEA 2017 paper: random (Erdos-Renyi), grid,
# one-connected triangles, three-connected triangles; plus small/special graphs.
import sys, random


def emit(n, edges):
    # dedupe, drop self-loops
    seen = set()
    out = []
    for u, v in edges:
        if u == v:
            continue
        a, b = (u, v) if u < v else (v, u)
        if (a, b) in seen:
            continue
        seen.add((a, b))
        out.append((a, b))
    print(n, len(out))
    for u, v in out:
        print(u, v)


def gen_er(n, d, seed):
    # Batagelj-Brandes O(n+m) gnp sampling (equivalent to NetworkX
    # fast_gnp_random_graph); the naive pair enumeration is O(n^2) and
    # infeasible for the paper's larger sizes.
    rng = random.Random(seed)
    p = d / n
    if p <= 0:
        return n, []
    if p >= 1:
        return n, [(u, v) for u in range(1, n + 1) for v in range(u + 1, n + 1)]
    lgp = __import__("math").log(1.0 - p)
    edges = []
    v = 1
    w = -1
    while v < n:
        lr = __import__("math").log(1.0 - rng.random())
        w += 1 + int(lr / lgp)
        while w >= v and v < n:
            w -= v
            v += 1
        if v < n:
            edges.append((v + 1, w + 1))
    return n, edges


def gen_grid(n, d, seed):
    # n x n lattice, each of the 4 neighbor edges added with prob p = 1-(1-d/4)^(1/2)
    rng = random.Random(seed)
    p = 1 - (1 - d / 4) ** 0.5
    edges = []
    def vid(i, j):
        return i * n + j + 1
    for i in range(n):
        for j in range(n):
            if rng.random() < p and i + 1 < n:
                edges.append((vid(i, j), vid(i + 1, j)))
            if rng.random() < p and j + 1 < n:
                edges.append((vid(i, j), vid(i, j + 1)))
            if rng.random() < p and i - 1 >= 0:
                edges.append((vid(i, j), vid(i - 1, j)))
            if rng.random() < p and j - 1 >= 0:
                edges.append((vid(i, j), vid(i, j - 1)))
    return n * n, edges


def gen_tri1(k, seed):
    # 2^k triangles, consecutive triangles joined by ONE edge (paper sec 3.2.3)
    t = 2 ** k
    edges = []
    for i in range(t):
        b = 3 * i
        edges += [(b, b + 1), (b + 1, b + 2), (b + 2, b)]
    for i in range(t - 1):
        b = 3 * i
        r = i % 3
        edges.append((b + r, b + 3 + r))
    n = 3 * t
    # random relabeling (paper randomizes numbering)
    rng = random.Random(seed)
    perm = list(range(n))
    rng.shuffle(perm)
    edges = [(perm[u], perm[v]) for u, v in edges]
    return n, [(u + 1, v + 1) for u, v in edges]


def gen_tri3(k, seed):
    # 2^k triangles joined by THREE edges (paper sec 3.2.4)
    t = 2 ** k
    edges = []
    for i in range(t):
        b = 3 * i
        edges += [(b, b + 1), (b + 1, b + 2), (b + 2, b)]
    for i in range(t - 1):
        b = 3 * i
        edges += [(b, b + 3), (b + 1, b + 4), (b + 2, b + 5)]
    n = 3 * t
    rng = random.Random(seed)
    perm = list(range(n))
    rng.shuffle(perm)
    edges = [(perm[u], perm[v]) for u, v in edges]
    return n, [(u + 1, v + 1) for u, v in edges]


def gen_small(n, m, seed):
    rng = random.Random(seed)
    edges = set()
    attempts = 0
    while len(edges) < m and attempts < 100 * m + 100:
        u = rng.randint(1, n)
        v = rng.randint(1, n)
        attempts += 1
        if u == v:
            continue
        a, b = min(u, v), max(u, v)
        edges.add((a, b))
    return n, sorted(edges)


def gen_special(name):
    if name == "empty":
        return 6, []
    if name == "single":
        return 2, [(1, 2)]
    if name == "tri":
        return 3, [(1, 2), (2, 3), (3, 1)]
    if name == "c5":
        return 5, [(1, 2), (2, 3), (3, 4), (4, 5), (5, 1)]
    if name == "k4":
        return 4, [(1, 2), (1, 3), (1, 4), (2, 3), (2, 4), (3, 4)]
    if name == "k5":
        return 5, [(i, j) for i in range(1, 6) for j in range(i + 1, 6)]
    if name == "path7":
        return 7, [(i, i + 1) for i in range(1, 7)]
    if name == "star":
        return 8, [(1, i) for i in range(2, 9)]
    if name == "blossom1":
        # two triangles sharing vertex 3, plus a tail: classic blossom case
        return 7, [(1, 2), (2, 3), (3, 1), (3, 4), (4, 5), (5, 3), (3, 6), (6, 7)]
    if name == "blossom2":
        # nested blossom structure
        return 9, [(1, 2), (2, 3), (3, 4), (4, 5), (5, 1), (2, 6), (6, 7),
                   (7, 8), (8, 9), (9, 6), (5, 9)]
    if name == "peterson":
        # Petersen graph: perfect matching exists, many 5-cycles
        outer = [(1, 2), (2, 3), (3, 4), (4, 5), (5, 1)]
        inner = [(6, 8), (8, 10), (10, 7), (7, 9), (9, 6)]
        spokes = [(1, 6), (2, 7), (3, 8), (4, 9), (5, 10)]
        return 10, outer + inner + spokes
    if name == "disconnected":
        return 10, [(1, 2), (2, 3), (4, 5), (6, 7), (7, 8), (8, 9), (9, 6)]
    raise ValueError("unknown special " + name)


def main():
    fam = sys.argv[1]
    if fam == "er":
        n, edges = gen_er(int(sys.argv[2]), float(sys.argv[3]), int(sys.argv[4]))
    elif fam == "grid":
        n, edges = gen_grid(int(sys.argv[2]), float(sys.argv[3]), int(sys.argv[4]))
    elif fam == "tri1":
        n, edges = gen_tri1(int(sys.argv[2]), int(sys.argv[3]))
    elif fam == "tri3":
        n, edges = gen_tri3(int(sys.argv[2]), int(sys.argv[3]))
    elif fam == "small":
        n, edges = gen_small(int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4]))
    elif fam == "special":
        n, edges = gen_special(sys.argv[2])
    else:
        raise ValueError("unknown family " + fam)
    emit(n, edges)


if __name__ == "__main__":
    main()
