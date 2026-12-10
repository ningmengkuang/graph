# Delta-debugging shrinker: reduce P6113_4 to a minimal graph on which
# mv.exe disagrees with networkx maximum matching.
import subprocess, sys, os
import networkx as nx

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
MV = os.path.join(ROOT, "mv.exe")


def nx_size(n, edges):
    g = nx.Graph()
    g.add_nodes_from(range(n))
    g.add_edges_from(edges)
    return len(nx.max_weight_matching(g, maxcardinality=True))


def mv_size(n, edges, variant=0):
    gtext = f"{n} {len(edges)}\n" + "".join(f"{u+1} {v+1}\n" for u, v in edges)
    r = subprocess.run([MV, str(variant)], input=gtext, capture_output=True, text=True, timeout=30)
    if r.returncode != 0:
        return None
    return int(r.stdout.split()[0])


def fails(n, edges):
    s1 = mv_size(n, edges, 0)
    if s1 is None:
        return False
    return s1 != nx_size(n, edges)


def main():
    t = open(os.path.join(ROOT, "P6113_4.in")).read().split()
    n, m = int(t[0]), int(t[1])
    edges = [(int(t[2 + 2 * i]) - 1, int(t[3 + 2 * i]) - 1) for i in range(m)]
    assert fails(n, edges), "original should fail"

    # Step 1: restrict to vertices near the disagreement.
    gtext = open(os.path.join(ROOT, "P6113_4.in")).read()
    r = subprocess.run([MV, "0"], input=gtext, capture_output=True, text=True, timeout=30)
    mate = [int(x) for x in r.stdout.split()[1:]]
    g = nx.Graph(); g.add_nodes_from(range(n)); g.add_edges_from(edges)
    mm = nx.max_weight_matching(g, maxcardinality=True)
    m_mv = set()
    for v in range(n):
        if mate[v] and v < mate[v] - 1:
            m_mv.add((v, mate[v] - 1))
    diff = m_mv.symmetric_difference(mm)
    dg = nx.Graph(); dg.add_edges_from(diff)
    comp_vertices = set()
    for c in nx.connected_components(dg):
        comp_vertices |= c
    free_mv = [v for v in range(n) if mate[v] == 0]
    print("free in mv:", free_mv, "diff components:", [len(c) for c in nx.connected_components(dg)])
    # induced subgraph on diff components + their neighbors + free vertices' neighborhoods
    keep = set(comp_vertices) | set(free_mv)
    for v in list(keep):
        keep |= set(g.neighbors(v))
    sub_edges = [e for e in edges if e[0] in keep and e[1] in keep]
    # relabel
    vs = sorted(keep)
    idx = {v: i for i, v in enumerate(vs)}
    sub_edges = [(idx[u], idx[v]) for u, v in sub_edges]
    print(f"induced candidate: n={len(vs)} m={len(sub_edges)} fails={fails(len(vs), sub_edges)}")

    if fails(len(vs), sub_edges):
        n2, edges2 = len(vs), sub_edges
    else:
        n2, edges2 = n, edges

    # Step 2: greedy edge elimination
    improved = True
    while improved:
        improved = False
        i = 0
        while i < len(edges2):
            cand = edges2[:i] + edges2[i + 1:]
            if fails(n2, cand):
                edges2 = cand
                improved = True
            else:
                i += 1
        print(f"edge-shrink pass done: n={n2} m={len(edges2)}")

    # Step 3: greedy vertex elimination
    improved = True
    while improved:
        improved = False
        for v in range(n2):
            remap = [x for x in range(n2) if x != v]
            idx = {x: i for i, x in enumerate(remap)}
            cand = [(idx[u], idx[w]) for u, w in edges2 if u != v and w != v]
            if fails(n2 - 1, cand):
                n2, edges2 = n2 - 1, cand
                improved = True
                break
    print(f"FINAL minimal: n={n2} m={len(edges2)}")
    out = os.path.join(HERE, "minimal_fail.txt")
    with open(out, "w") as f:
        f.write(f"{n2} {len(edges2)}\n")
        for u, v in edges2:
            f.write(f"{u+1} {v+1}\n")
    print("wrote " + out)
    print("mv says", mv_size(n2, edges2, 0), "nx says", nx_size(n2, edges2))


if __name__ == "__main__":
    main()
