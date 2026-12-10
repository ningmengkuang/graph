import os, sys, random, subprocess
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
ROOT = r"F:\school\course\problemsolving\3\matching\implementation"
EXE = os.path.join(ROOT, "mv.exe")
REF = os.path.join(ROOT, "deepseek_scratch", "ref_edmonds.exe")

def run(exe, n, edges, args):
    lines = ["%d %d" % (n, len(edges))]
    for (u, v) in edges:
        lines.append("%d %d" % (u+1, v+1))
    inp = ("\n".join(lines) + "\n").encode()
    p = subprocess.run([exe] + args, input=inp, stdout=subprocess.PIPE,
                       stderr=subprocess.PIPE, timeout=120)
    return p.stdout.decode(), p.stderr.decode()

def card_mv(n, edges, v=0):
    out, err = run(EXE, n, edges, [str(v)])
    try:
        return int(out.split("\n")[0].strip())
    except Exception:
        return None

def card_ref(n, edges):
    out, _ = run(REF, n, edges, [])
    return int(out.split("\n")[0].strip())

def buggy(n, edges):
    try:
        a = card_mv(n, edges, 0)
        b = card_mv(n, edges, 1)
        r = card_ref(n, edges)
    except Exception:
        return False
    if a is None or b is None:
        return False
    return (a != r) or (b != r)

def relabel(n, edges):
    """drop isolated vertices and relabel"""
    used = sorted(set([x for e in edges for x in e]))
    if not used:
        return 0, []
    idx = {v: i for i, v in enumerate(used)}
    return len(used), sorted((idx[a], idx[b]) for a, b in edges)

def main():
    with open(os.path.join(ROOT, "P6113_4.in")) as f:
        n, m = map(int, f.readline().split())
        edges = []
        for _ in range(m):
            a, b = map(int, f.readline().split())
            edges.append((a-1, b-1))
    edges = sorted(set((min(a,b), max(a,b)) for a, b in edges if a != b))
    print("start n=%d m=%d buggy=%s" % (n, len(edges), buggy(n, edges)))
    assert buggy(n, edges)

    rng = random.Random(12345)
    # remove edges
    improved = True
    while improved:
        improved = False
        order = list(range(len(edges)))
        rng.shuffle(order)
        i = 0
        while i < len(order):
            e = order[i]
            if e >= len(edges):
                i += 1
                continue
            cand = edges[:e] + edges[e+1:]
            nn, cc = relabel(n, cand)
            if cc and buggy(nn, cc):
                edges = cand
                order = [x if x < e else x-1 for x in order]
                improved = True
            else:
                i += 1
    n2, edges = relabel(n, edges)
    print("after edge removal n=%d m=%d" % (n2, len(edges)))
    # remove vertices
    improved = True
    while improved:
        improved = False
        order = list(range(n2))
        rng.shuffle(order)
        for v in order:
            cand = [(a,b) for (a,b) in edges if a != v and b != v]
            nn, cc = relabel(n2, cand)
            if cc and buggy(nn, cc):
                n2, edges = nn, cc
                improved = True
                break
    print("after vertex removal n=%d m=%d buggy=%s" % (n2, len(edges), buggy(n2, edges)))
    print("mv0=%d mv1=%d mv2=%d mv3=%d ref=%d" % (
        card_mv(n2, edges, 0), card_mv(n2, edges, 1),
        card_mv(n2, edges, 2), card_mv(n2, edges, 3), card_ref(n2, edges)))
    with open(os.path.join(ROOT, "deepseek_scratch", "small_fail.txt"), "w") as f:
        f.write("%d %d\n" % (n2, len(edges)))
        for a, b in edges:
            f.write("%d %d\n" % (a+1, b+1))
    print(edges)

main()
