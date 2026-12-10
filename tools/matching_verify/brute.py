# Brute-force maximum matching (gold standard for small n) + matching validator.
# Usage:
#   python brute.py size   < graph   -> prints maximum matching cardinality
#   python brute.py check  < combined (see check_small.py) not used directly
import sys

sys.setrecursionlimit(100000)


def read_graph():
    data = sys.stdin.read().split()
    n = int(data[0]); m = int(data[1])
    edges = []
    idx = 2
    for _ in range(m):
        u = int(data[idx]); v = int(data[idx + 1]); idx += 2
        edges.append((u - 1, v - 1))  # 0-indexed
    return n, edges


def max_matching_size(n, edges):
    # recursive: pick first unmatched vertex, try leaving it or matching it
    adj = [[] for _ in range(n)]
    for u, v in edges:
        adj[u].append(v)
        adj[v].append(u)
    used = [False] * n
    best = 0

    def dfs(cnt):
        nonlocal best
        # upper bound prune
        free = 0
        for i in range(n):
            if not used[i]:
                free += 1
        if cnt + free // 2 <= best:
            return
        # find first free vertex
        u = -1
        for i in range(n):
            if not used[i]:
                u = i
                break
        if u == -1:
            best = max(best, cnt)
            return
        # option 1: leave u unmatched
        used[u] = True
        dfs(cnt)
        # option 2: match u with a free neighbor
        for v in adj[u]:
            if not used[v]:
                used[v] = True
                dfs(cnt + 1)
                used[v] = False
        used[u] = False

    dfs(0)
    return best


def validate(n, edges, mate):
    """mate: list of n ints (1-indexed partners, 0 = free). Returns (ok, msg, size)."""
    eset = set()
    for u, v in edges:
        eset.add((u, v))       # 0-indexed storage
        eset.add((v, u))
    cnt = 0
    for v in range(n):
        p = mate[v]
        if p == 0:
            continue
        if not (1 <= p <= n):
            return False, f"mate[{v+1}]={p} out of range", 0
        if mate[p - 1] != v + 1:
            return False, f"asymmetry: mate[{v+1}]={p} but mate[{p}]={mate[p-1]}", 0
        if (v, p - 1) not in eset:
            return False, f"matched non-edge {v+1}-{p}", 0
        cnt += 1
    if cnt % 2 != 0:
        return False, "odd matched count", 0
    return True, "ok", cnt // 2


if __name__ == "__main__":
    n, edges = read_graph()
    print(max_matching_size(n, edges))
