import os, sys, random, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mvlib import *

def main():
    seed = int(sys.argv[1]) if len(sys.argv) > 1 else 12345
    count = int(sys.argv[2]) if len(sys.argv) > 2 else 300
    rng = random.Random(seed)
    tests = []
    # ---- structured edge cases ----
    tests.append((0, []))                       # empty graph
    tests.append((1, []))
    tests.append((2, []))
    tests.append((2, [(0,1)]))                  # single edge
    tests.append((3, [(0,1),(1,2),(0,2)]))      # triangle
    tests.append((4, gen_complete(4)))
    tests.append((5, gen_complete(5)))
    tests.append((6, gen_complete(6)))
    tests.append((7, gen_complete(7)))
    for n in range(1, 12):
        tests.append((n, gen_path(n)))
        tests.append((n, gen_star(n)))
        if n >= 3: tests.append((n, gen_cycle(n)))
    tests.append((6, [(0,1),(1,2),(2,0),(3,4),(4,5),(5,3)]))            # two triangles
    tests.append((7, [(0,1),(1,2),(2,0),(2,3),(3,4),(4,5),(5,3)]))      # sharing a vertex
    tests.append((9, gen_multi_triangle(3)))
    tests.append((12, gen_multi_triangle(4)))
    tests.append((9, gen_triple_triangle(3)))
    tests.append((12, gen_triple_triangle(4)))
    tests.append((15, gen_triple_triangle(5)))
    tests.append((18, gen_triple_triangle(6)))
    tests.append((21, gen_triple_triangle(7)))
    # nested petals / triangle chains
    for k in range(1, 8):
        tests.append((3*k, gen_multi_triangle(k)))
    # near perfect matchings: even n complete-ish minus one edge
    for n in [6, 8, 10, 12]:
        e = gen_complete(n)
        e = [x for x in e if x != (0,1)]
        tests.append((n, e))
    # graphs with isolated vertices
    tests.append((10, [(0,1),(2,3),(4,5)]))
    # random dense/sparse
    for _ in range(count):
        n = rng.randint(2, 22)
        style = rng.randrange(4)
        if style == 0:
            p = rng.choice([0.05,0.1,0.2,0.3,0.5,0.8])
            e = gen_random(n, p, rng)
        elif style == 1:
            e = gen_connected_random(n, rng.randint(0, n), rng)
        elif style == 2:
            e = gen_blossom(rng)
            n = max([max(a,b) for a,b in e], default=-1) + 1
        else:
            m = rng.randint(0, min(40, n*(n-1)//2))
            allp = [(i,j) for i in range(n) for j in range(i+1,n)]
            rng.shuffle(allp)
            e = allp[:m]
        tests.append((n, e))

    print("total tests:", len(tests))
    fails = 0
    checked = 0
    variants = [0,1,2,3]
    for ti, (n, edges) in enumerate(tests):
        if n <= 22:
            bf = brute_force(n, edges)
        else:
            bf = None
        for v in variants:
            card, mate, err = run(n, edges, v)
            checked += 1
            bad = check_valid(n, edges, card, mate)
            if bad:
                print("INVALID v=%d test=%d n=%d: %s" % (v, ti, n, bad))
                print("  edges:", edges)
                fails += 1
                continue
            if bf is not None and card != bf:
                print("WRONG CARD v=%d test=%d n=%d got=%d expected=%d" % (v, ti, n, card, bf))
                print("  edges:", edges)
                fails += 1
    print("checked:", checked, "fails:", fails)
    return fails

if __name__ == "__main__":
    sys.exit(1 if main() > 0 else 0)
