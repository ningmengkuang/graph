// Test harness for GraphAlgorithms<edge_type>::minimum_spanning_tree / mst_fib_heap (Prim).
//
//   build/run (from proj/):  g++ -std=c++20 -O2 tools/mst_verify/mst_test.cpp -o mst_test
//                            ./mst_test
//   exit code 0 == every correctness check passed.
//
// Notes:
//  * Single translation unit. graph.cpp is included (not linked) because Graph<> only
//    explicitly instantiates unweighted_edge_type and weighted_edge_type<long long>;
//    including it lets the int/double variants below instantiate implicitly.
//    GRAPH_ALGORITHMS_TEST is defined only while including graph.cpp so that its
//    OFFLINE_TEST main is suppressed; it is #undef'd again so the empty main at the
//    bottom of graph_algorithms.cpp is not compiled either.
//  * 两个 Prim 都只覆盖起点的连通块(非连通图返回的不是"最小生成森林"),
//    所以 Kruskal 基准要跟着只在起点所在连通块里累加。
//  * mst_fib_heap 用 decrease_key(堆里每个顶点至多一个节点);minimum_spanning_tree
//    用懒删除的 priority_queue。两者契约相同,必须给出同一个答案。
#define GRAPH_ALGORITHMS_TEST
#include "../../graph.cpp"
#undef GRAPH_ALGORITHMS_TEST

#include "../../graph_algorithms.cpp"

#include <algorithm>
#include <cstdio>
#include <numeric>
#include <random>
#include <tuple>
#include <vector>

using ll = long long;

static int g_fail = 0;
static int g_check = 0;

template <typename w_t>
struct TestGraph : GraphAlgorithms<weighted_edge_type<w_t>>
{
    using Base = GraphAlgorithms<weighted_edge_type<w_t>>;
    using Base::Base;

    void add_wedge(int u, int v, w_t w)
    {
        this->_adj[u].push_back(weighted_edge_type<w_t>{v, w});
        this->_adj[v].push_back(weighted_edge_type<w_t>{u, w});
    }
    int n() const { return (int)this->_adj.size() - 1; }
};

struct REdge
{
    int u, v;
    ll w;
};

static int dsu_find(std::vector<int> &p, int x) { return p[x] == x ? x : p[x] = dsu_find(p, p[x]); }

/* Kruskal 基准(自环被 DSU 自动忽略) */
static ll kruskal(int n, std::vector<REdge> E)
{
    std::sort(E.begin(), E.end(), [](const REdge &a, const REdge &b) { return a.w < b.w; });
    std::vector<int> p(n + 1);
    std::iota(p.begin(), p.end(), 0);
    ll res = 0;
    for (const REdge &e : E)
    {
        int a = dsu_find(p, e.u), b = dsu_find(p, e.v);
        if (a != b)
        {
            p[a] = b;
            res += e.w;
        }
    }
    return res;
}

static void expect_key(ll got, ll want, const char *what, int idx)
{
    ++g_check;
    if (got != want && ++g_fail <= 12)
        std::printf("FAIL [%s #%d] got %lld expected %lld\n", what, idx, got, want);
}

// ---------------------------------------------------------------------------
// 1. hand-made cases
// ---------------------------------------------------------------------------
static void test_handmade()
{
    std::printf("== hand-made cases ==\n");
    {
        // 路径 1-2(5) 2-3(1):起点若没有记下 addr,会在处理 2 的出边时被二次入堆
        TestGraph<ll> g(3, {});
        g.add_wedge(1, 2, 5);
        g.add_wedge(2, 3, 1);
        expect_key(g.minimum_spanning_tree(), 6, "path/pq", 0);
        expect_key(g.mst_fib_heap(), 6, "path/fib", 0);
    }
    {
        // 4 环,全 1:二次入堆/对已出堆节点 decrease_key 都会让答案变成 4
        TestGraph<ll> g(4, {});
        g.add_wedge(1, 2, 1);
        g.add_wedge(2, 3, 1);
        g.add_wedge(3, 4, 1);
        g.add_wedge(1, 4, 1);
        expect_key(g.minimum_spanning_tree(), 3, "cycle/pq", 0);
        expect_key(g.mst_fib_heap(), 3, "cycle/fib", 0);
    }
    {
        // 单点 / 两点
        TestGraph<ll> g1(1, {});
        expect_key(g1.minimum_spanning_tree(), 0, "n1/pq", 0);
        expect_key(g1.mst_fib_heap(), 0, "n1/fib", 0);

        TestGraph<ll> g2(2, {});
        g2.add_wedge(1, 2, 7);
        expect_key(g2.minimum_spanning_tree(), 7, "n2/pq", 0);
        expect_key(g2.mst_fib_heap(), 7, "n2/fib", 0);
    }
    {
        // 平行边 + 自环 + 0 权:取平行边里最小的那条,自环必须被忽略
        TestGraph<ll> g(3, {});
        g.add_wedge(1, 2, 9);
        g.add_wedge(1, 2, 1);
        g.add_wedge(1, 1, 0);
        g.add_wedge(2, 2, 0);
        g.add_wedge(2, 3, 0);
        expect_key(g.minimum_spanning_tree(), 1, "multi/pq", 0);
        expect_key(g.mst_fib_heap(), 1, "multi/fib", 0);
    }
    {
        // 非连通:{1,2,3} 与 {4,5},只统计 1 所在的那一团
        TestGraph<ll> g(5, {});
        g.add_wedge(1, 2, 7);
        g.add_wedge(2, 3, 1);
        g.add_wedge(4, 5, 2);
        expect_key(g.minimum_spanning_tree(), 8, "disconnected/pq", 0);
        expect_key(g.mst_fib_heap(), 8, "disconnected/fib", 0);
    }
    {
        // 顶点集不从 1 开始:mst_fib_heap 从 *_v.begin() 出发,不会退化
        GraphAlgorithms<weighted_edge_type<ll>> g(0, {});
        for (int v : {2, 3, 4})
            g.add_vertex(v);
        g.add_edge(2, 3, (ll)5);
        g.add_edge(3, 4, (ll)6);
        expect_key(g.mst_fib_heap(), 11, "no-vertex-1/fib", 0);
    }
}

// ---------------------------------------------------------------------------
// 2. random graphs: pq-Prim / fib-Prim / Kruskal 三方一致
// ---------------------------------------------------------------------------
static void test_random()
{
    std::printf("== random vs Kruskal (n<=60, connected + disconnected) ==\n");
    std::mt19937_64 gen(20241209);

    for (int it = 0; it < 400; ++it)
    {
        int n = 1 + (int)(gen() % 60);
        TestGraph<ll> g(n, {});
        std::vector<REdge> E;
        for (int v = 2; v <= n; ++v) // 先铺一棵随机生成树保证连通
        {
            int u = 1 + (int)(gen() % (v - 1));
            ll w = (ll)(gen() % 20); // 含 0 权
            g.add_wedge(u, v, w);
            E.push_back({u, v, w});
        }
        int extra = (int)(gen() % (n + 1)); // 额外边 / 平行边 / 自环
        for (int k = 0; k < extra; ++k)
        {
            int u = 1 + (int)(gen() % n), v = 1 + (int)(gen() % n);
            ll w = (ll)(gen() % 20);
            g.add_wedge(u, v, w);
            if (u != v)
                E.push_back({u, v, w});
        }
        ll want = kruskal(n, E);
        expect_key(g.minimum_spanning_tree(), want, "rand/pq", it);
        expect_key(g.mst_fib_heap(), want, "rand/fib", it);
    }

    for (int it = 0; it < 100; ++it)
    {
        int n = 2 + (int)(gen() % 30);
        int cut = 1 + (int)(gen() % (n - 1)); // 1..cut 与 cut+1..n 两个连通块
        TestGraph<ll> g(n, {});
        for (int v = 2; v <= cut; ++v)
            g.add_wedge(1 + (int)(gen() % (v - 1)), v, 1 + (ll)(gen() % 10));
        for (int v = cut + 2; v <= n; ++v)
            g.add_wedge(v - 1, v, 1 + (ll)(gen() % 10));
        expect_key(g.mst_fib_heap(), g.minimum_spanning_tree(), "disconnected-rand/fib", it);
    }
}

// ---------------------------------------------------------------------------
// 3. weight_type variants
// ---------------------------------------------------------------------------
static void test_weight_types()
{
    std::printf("== weight_type variants ==\n");
    {
        TestGraph<int> g(4, {});
        g.add_wedge(1, 2, 3);
        g.add_wedge(2, 3, 4);
        g.add_wedge(1, 4, 20);
        g.add_wedge(3, 4, 5);
        expect_key(g.mst_fib_heap(), 12, "int-weight/fib", 0);
        expect_key(g.minimum_spanning_tree(), 12, "int-weight/pq", 0);
    }
    {
        TestGraph<double> g(3, {});
        g.add_wedge(1, 2, 0.5);
        g.add_wedge(2, 3, 0.25);
        g.add_wedge(1, 3, 1.0);
        expect_key(g.mst_fib_heap() == 0.75 ? 0 : 1, 0, "double-weight/fib", 0);
        expect_key(g.minimum_spanning_tree() == 0.75 ? 0 : 1, 0, "double-weight/pq", 0);
    }
}

int main()
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    test_handmade();
    test_random();
    test_weight_types();
    std::printf("\nchecks=%d failures=%d\n", g_check, g_fail);
    return g_fail ? 1 : 0;
}
