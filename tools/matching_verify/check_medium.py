# Medium-scale correctness: mv.exe variants vs networkx Edmonds reference.
# Covers random ER graphs, grid graphs, and blossom-heavy triangle chains.
import subprocess, sys, os, random

import networkx as nx

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
PY = sys.executable
MV = os.path.join(ROOT, "mv.exe")
GEN = os.path.join(HERE, "gen.py")

sys.path.insert(0, HERE)
from brute import validate


def run(cmd, inp, timeout=120):
    return subprocess.run(cmd, input=inp, capture_output=True, text=True, timeout=timeout)


def gen_graph_text(args):
    r = run([PY, GEN] + args, None, timeout=300)
    if r.returncode != 0:
        raise RuntimeError("gen failed: " + r.stderr)
    return r.stdout


def parse_graph(text):
    t = text.split()
    n = int(t[0]); m = int(t[1])
    edges = [(int(t[2 + 2 * i]) - 1, int(t[3 + 2 * i]) - 1) for i in range(m)]
    return n, edges


def nx_reference(n, edges):
    g = nx.Graph()
    g.add_nodes_from(range(n))
    g.add_edges_from(edges)
    return len(nx.max_weight_matching(g, maxcardinality=True))


def main():
    cases = []
    rng = random.Random(777)
    for n, d in [(50, 2), (50, 6), (100, 3), (100, 10), (200, 3), (200, 20),
                 (500, 3), (500, 8), (1000, 4), (2000, 3), (2000, 6)]:
        for s in range(2):
            cases.append((f"er-n{n}-d{d}-s{s}", ["er", str(n), str(d), str(rng.randint(0, 10**9))]))
    for n, d in [(8, 3.0), (16, 3.12), (25, 2.5), (40, 3.5)]:
        for s in range(2):
            cases.append((f"grid-{n}x{n}-d{d}-s{s}", ["grid", str(n), str(d), str(rng.randint(0, 10**9))]))
    for k in range(4, 9):  # 16..256 triangles, blossom-heavy, n up to 768
        cases.append((f"tri1-k{k}", ["tri1", str(k), str(rng.randint(0, 10**9))]))
        cases.append((f"tri3-k{k}", ["tri3", str(k), str(rng.randint(0, 10**9))]))

    total = failed = 0
    log = open(os.path.join(HERE, "check_medium.log"), "w", encoding="utf-8")
    print(f"running {len(cases)} medium cases x 4 variants vs networkx ...")
    for tag, gargs in cases:
        gtext = gen_graph_text(gargs)
        n, edges = parse_graph(gtext)
        expected = nx_reference(n, edges)
        for v in (0, 1, 2, 3):
            total += 1
            r = run([MV, str(v)], gtext)
            line = f"{tag} variant={v} n={n} m={len(edges)} expected={expected} "
            if r.returncode != 0:
                failed += 1
                print(f"[FAIL] {tag} v{v}: crash {r.stderr[:150]}")
                log.write(line + f"CRASH {r.stderr[:150]}\n")
                continue
            t = r.stdout.split()
            size = int(t[0])
            mate = [int(x) for x in t[1:]]
            ok, msg, msize = validate(n, edges, mate)
            good = ok and size == expected and msize == size
            log.write(line + f"size={size} valid={ok} {r.stderr.strip()} {'PASS' if good else 'FAIL'}\n")
            if not good:
                failed += 1
                print(f"[FAIL] {tag} v{v}: size={size} expected={expected} valid={ok}({msg})")
    log.write(f"SUMMARY {total - failed}/{total}\n")
    log.close()
    print(f"SUMMARY: {total - failed}/{total} runs passed (see kimi_tests/check_medium.log)")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
