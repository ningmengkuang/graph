# Kimi K3 independent correctness harness for mv.exe (variants 0..3).
# Gold standard: brute force (n<=26). Cross-reference: networkx Edmonds blossom.
# (ref_Edmonds_plain.cpp was evaluated and rejected: it hangs on a 5-cycle.)
# Usage: python check_small.py
# Exit code 0 iff every case passes.
import subprocess, sys, os, random

import networkx as nx

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
PY = sys.executable
MV = os.path.join(ROOT, "mv.exe")
GEN = os.path.join(HERE, "gen.py")
BRUTE = os.path.join(HERE, "brute.py")

sys.path.insert(0, HERE)
from brute import validate, max_matching_size


def nx_reference(n, edges):
    g = nx.Graph()
    g.add_nodes_from(range(n))
    g.add_edges_from(edges)
    return len(nx.max_weight_matching(g, maxcardinality=True))


def run(cmd, inp, timeout=60):
    r = subprocess.run(cmd, input=inp, capture_output=True, text=True, timeout=timeout)
    return r.returncode, r.stdout, r.stderr


def gen_graph_text(args):
    rc, out, err = run([PY, GEN] + args, None)
    if rc != 0:
        raise RuntimeError("gen failed: " + err)
    return out


def parse_graph(text):
    t = text.split()
    n = int(t[0]); m = int(t[1])
    edges = []
    for i in range(m):
        edges.append((int(t[2 + 2 * i]) - 1, int(t[3 + 2 * i]) - 1))
    return n, edges


def parse_mv_output(out):
    t = out.split()
    size = int(t[0])
    mate = [int(x) for x in t[1:]]
    return size, mate


def check_one(tag, gtext, variants=(0, 1, 2, 3), use_brute=True, use_nx=True, stats_out=None):
    n, edges = parse_graph(gtext)
    fails = []
    expected = None
    if use_brute and n <= 26:
        expected = max_matching_size(n, edges)
    nx_size = None
    if use_nx:
        nx_size = nx_reference(n, edges)
        if expected is not None and nx_size != expected:
            fails.append(f"HARNESS BUG: brute={expected} but networkx={nx_size}")
    if expected is None:
        expected = nx_size
    results = {}
    for v in variants:
        rc, out, err = run([MV, str(v)], gtext)
        if rc != 0:
            fails.append(f"variant {v}: crash rc={rc} stderr={err[:200]}")
            continue
        try:
            size, mate = parse_mv_output(out)
        except Exception as e:
            fails.append(f"variant {v}: unparseable output: {e}; out={out[:120]}")
            continue
        ok, msg, msize = validate(n, edges, mate)
        if not ok:
            fails.append(f"variant {v}: INVALID matching ({msg})")
        if msize != size:
            fails.append(f"variant {v}: header size {size} != mate size {msize}")
        if expected is not None and size != expected:
            fails.append(f"variant {v}: size {size} != expected {expected}")
        results[v] = (size, err.strip())
        if stats_out is not None:
            stats_out.write(f"{tag} variant={v} n={n} m={len(edges)} size={size} {err.strip()}\n")
    # cross-variant agreement
    sizes = {v: r[0] for v, r in results.items()}
    if len(set(sizes.values())) > 1:
        fails.append(f"variant disagreement: {sizes}")
    status = "PASS" if not fails else "FAIL"
    return status, fails, expected


def main():
    log = open(os.path.join(HERE, "check_small.log"), "w", encoding="utf-8")
    total = 0
    failed = 0
    cases = []
    # 1) special structured graphs
    for name in ["empty", "single", "tri", "c5", "k4", "k5", "path7", "star",
                 "blossom1", "blossom2", "peterson", "disconnected"]:
        cases.append((f"special-{name}", ["special", name]))
    # 2) small random graphs, exhaustive-ish sweep
    rng = random.Random(12345)
    for n in range(2, 23):
        for frac in [0.1, 0.25, 0.5, 0.75, 1.0]:
            m = int(frac * n * (n - 1) / 2)
            for s in range(4):
                seed = rng.randint(0, 10 ** 9)
                cases.append((f"small-n{n}-f{frac}-s{s}", ["small", str(n), str(m), str(seed)]))
    # 3) denser structured small graphs from paper families
    for k in range(1, 4):
        for s in range(3):
            cases.append((f"tri1-k{k}-s{s}", ["tri1", str(k), str(100 + s)]))
            cases.append((f"tri3-k{k}-s{s}", ["tri3", str(k), str(200 + s)]))
    for args_n, d in [(12, 2.0), (16, 3.0), (20, 4.0), (24, 5.0)]:
        for s in range(3):
            cases.append((f"er-n{args_n}-d{d}-s{s}", ["er", str(args_n), str(d), str(300 + s)]))
            cases.append((f"grid-n{int(args_n**0.5)}-d3-s{s}", ["grid", str(max(2, int(args_n ** 0.5))), "3.0", str(400 + s)]))
    print(f"running {len(cases)} cases x 4 variants ...")
    for tag, gargs in cases:
        gtext = gen_graph_text(gargs)
        status, fails, expected = check_one(tag, gtext, stats_out=log)
        total += 1
        if fails:
            failed += 1
            print(f"[FAIL] {tag}: " + "; ".join(fails))
            log.write(f"FAIL {tag}: " + "; ".join(fails) + "\n")
    log.write(f"SUMMARY: {total - failed}/{total} cases passed\n")
    log.close()
    print(f"SUMMARY: {total - failed}/{total} cases passed (see kimi_tests/check_small.log)")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
