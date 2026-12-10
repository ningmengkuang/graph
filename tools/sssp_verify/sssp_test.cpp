// Test harness for GraphAlgorithms<edge_type>::sssp (Dijkstra).
//
//   build/run (from proj/):  g++ -std=c++20 -O2 tools/sssp_verify/sssp_test.cpp -o sssp_test
//                            ./sssp_test
//   exit code 0 == every correctness check passed.
//
// Notes:
//  * Single translation unit. graph.cpp is included (not linked) because Graph<>
//    only explicitly instantiates unweighted_edge_type and weighted_edge_type<long long>;
//    including it lets the int/double variants below instantiate implicitly.
//    GRAPH_ALGORITHMS_TEST is defined only while including graph.cpp so that its
//    OFFLINE_TEST main is suppressed; it is #undef'd again so the empty main at the
//    bottom of graph_algorithms.cpp is not compiled either.
//  * sssp is a plain member function now: weight_type is derived from edge_type via
//    edge_traits (graph.h), so there is no <weight_type> template argument to pass.
//  * Weighted graphs are built through TestGraph<w_t>, which writes into _adj
//    directly, because Graph::add_edge(u,v) takes no weight yet.
//  * Complexity section needs n <= MAX_VERTEX_ID (2e5+3, asserted in add_vertex).
#define GRAPH_ALGORITHMS_TEST
#include "../../graph.cpp"
#undef GRAPH_ALGORITHMS_TEST

#include "../../graph_algorithms.cpp"

#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <limits>
#include <queue>
#include <random>
#include <string>
#include <vector>

using ll = long long;
using Clock = std::chrono::steady_clock;

static int g_fail = 0;
static int g_check = 0;

template<typename w_t>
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
    const std::vector<weighted_edge_type<w_t>> &adj_list(int u) const { return this->_adj[u]; }
};

struct REdge { int u, v; ll w; };

static std::vector<ll> ref_dijkstra(int n, const std::vector<REdge> &E, int s)
{
    std::vector<std::vector<std::pair<int, ll>>> g(n + 1);
    for (const auto &e : E)
    {
        g[e.u].push_back({e.v, e.w});
        g[e.v].push_back({e.u, e.w});
    }
    const ll INF = std::numeric_limits<ll>::max() / 4;
    std::vector<ll> d(n + 1, INF);
    std::priority_queue<std::pair<ll, int>, std::vector<std::pair<ll, int>>,
                        std::greater<std::pair<ll, int>>>
        pq;
    d[s] = 0;
    pq.push({0, s});
    while (!pq.empty())
    {
        auto [du, u] = pq.top();
        pq.pop();
        if (du != d[u])
            continue;
        for (auto [v, w] : g[u])
            if (du + w < d[v])
            {
                d[v] = du + w;
                pq.push({d[v], v});
            }
    }
    for (int i = 1; i <= n; ++i)
        if (d[i] == INF)
            d[i] = -1;
    return d;
}

static std::vector<std::vector<ll>> floyd(int n, const std::vector<REdge> &E)
{
    const ll INF = std::numeric_limits<ll>::max() / 4;
    std::vector<std::vector<ll>> d(n + 1, std::vector<ll>(n + 1, INF));
    for (int i = 1; i <= n; ++i)
        d[i][i] = 0;
    for (const auto &e : E)
    {
        if (e.w < d[e.u][e.v])
        {
            d[e.u][e.v] = e.w;
            d[e.v][e.u] = e.w;
        }
    }
    for (int k = 1; k <= n; ++k)
        for (int i = 1; i <= n; ++i)
        {
            if (d[i][k] == INF)
                continue;
            for (int j = 1; j <= n; ++j)
                if (d[k][j] != INF && d[i][k] + d[k][j] < d[i][j])
                    d[i][j] = d[i][k] + d[k][j];
        }
    for (int i = 1; i <= n; ++i)
        for (int j = 1; j <= n; ++j)
            if (d[i][j] == INF)
                d[i][j] = -1;
    return d;
}

static void expect_eq(const std::vector<ll> &got, const std::vector<ll> &want,
                      const char *what, int idx)
{
    ++g_check;
    int n = (int)want.size() - 1;
    for (int i = 1; i <= n; ++i)
        if (got[i] != want[i])
        {
            if (++g_fail <= 12)
                std::printf("FAIL [%s #%d] dis[%d] = %lld, expected %lld\n", what, idx, i,
                            (long long)got[i], (long long)want[i]);
            return;
        }
}

static void expect_single(ll a, ll b, const char *what, int idx)
{
    ++g_check;
    if (a != b && ++g_fail <= 12)
        std::printf("FAIL [%s #%d] got %lld expected %lld\n", what, idx, (long long)a,
                    (long long)b);
}

// ---------------------------------------------------------------------------
// 1. hand-made cases
// ---------------------------------------------------------------------------
static void test_handmade()
{
    std::printf("== hand-made cases ==\n");
    {
        // path 1-2-3-4, weights 1,2,3 ; from 1
        TestGraph<ll> g(4, {});
        g.add_wedge(1, 2, 1);
        g.add_wedge(2, 3, 2);
        g.add_wedge(3, 4, 3);
        auto d = g.sssp(1);
        expect_single((ll)d.size(), 5, "path/size", 0);
        expect_eq(d, {-1, 0, 1, 3, 6}, "path", 0);

        // from the far end
        d = g.sssp(4);
        expect_eq(d, {-1, 6, 5, 3, 0}, "path-rev", 0);
    }
    {
        // n = 1, no edges
        TestGraph<ll> g(1, {});
        auto d = g.sssp(1);
        expect_single((ll)d.size(), 2, "n1/size", 0);
        expect_eq(d, {-1, 0}, "n1", 0);
    }
    {
        // n = 5, two components: {1,2,3} and {4,5}
        TestGraph<ll> g(5, {});
        g.add_wedge(1, 2, 7);
        g.add_wedge(2, 3, 1);
        g.add_wedge(4, 5, 2);
        auto d = g.sssp(1);
        expect_eq(d, {-1, 0, 7, 8, -1, -1}, "disconnected", 0);
    }
    {
        // parallel edges: 1-2 (w=9) added before 1-2 (w=1) -> must take 1
        TestGraph<ll> g(3, {});
        g.add_wedge(1, 2, 9);
        g.add_wedge(1, 2, 1);
        g.add_wedge(2, 3, 5);
        auto d = g.sssp(1);
        expect_eq(d, {-1, 0, 1, 6}, "multi-edge", 0);
    }
    {
        // self loop + zero weight edge
        TestGraph<ll> g(3, {});
        g.add_wedge(1, 1, 4);
        g.add_wedge(1, 2, 0);
        g.add_wedge(2, 3, 0);
        auto d = g.sssp(1);
        expect_eq(d, {-1, 0, 0, 0}, "self-loop/zero-weight", 0);
    }
    {
        // cycle: 1-2 (1), 2-3 (1), 3-1 (5) -> dis[3] should be 2, not 5
        TestGraph<ll> g(3, {});
        g.add_wedge(1, 2, 1);
        g.add_wedge(2, 3, 1);
        g.add_wedge(3, 1, 5);
        auto d = g.sssp(1);
        expect_eq(d, {-1, 0, 1, 2}, "cycle", 0);
    }
    {
        // classic trap: longest-first exploration must still be correct
        TestGraph<ll> g(5, {});
        g.add_wedge(1, 2, 100);
        g.add_wedge(1, 3, 1);
        g.add_wedge(3, 2, 1);
        g.add_wedge(2, 4, 1);
        g.add_wedge(3, 4, 100);
        auto d = g.sssp(1);
        expect_eq(d, {-1, 0, 2, 1, 3}, "detour", 0);
    }
    {
        // big weights: no int overflow with long long (1e9 * 5e5 path)
        TestGraph<ll> g(3, {});
        g.add_wedge(1, 2, 1000000000LL);
        g.add_wedge(2, 3, 1000000000LL);
        auto d = g.sssp(1);
        expect_eq(d, {-1, 0, 1000000000LL, 2000000000LL}, "big-weight", 0);
    }
    {
        // max V path accumulated weight > 2^31 (int would overflow)
        const int n = 100000;
        TestGraph<ll> g(n, {});
        for (int i = 1; i < n; ++i)
            g.add_wedge(i, i + 1, 1000000000LL);
        auto d = g.sssp(1);
        expect_single(d[n], 1000000000LL * (n - 1), "no-overflow", 0);
    }
}

// ---------------------------------------------------------------------------
// 2. differential test against Floyd-Warshall (small dense graphs)
// ---------------------------------------------------------------------------
static void test_floyd_random()
{
    std::printf("== random vs Floyd-Warshall (n<=30, dense) ==\n");
    std::mt19937_64 gen(12345);
    for (int it = 0; it < 400; ++it)
    {
        int n = 1 + (int)(gen() % 30);
        int m = (int)(gen() % (n * n + 1));
        std::vector<REdge> E;
        TestGraph<ll> g(n, {});
        for (int j = 0; j < m; ++j)
        {
            int u = 1 + (int)(gen() % n), v = 1 + (int)(gen() % n);
            ll w = (ll)(gen() % 21); // 0..20, includes 0-weight edges
            E.push_back({u, v, w});
            g.add_wedge(u, v, w);
        }
        auto fw = floyd(n, E);
        for (int s = 1; s <= n; ++s)
            expect_eq(g.sssp(s), fw[s], "floyd", it);

        // sparse mirror of the same test
        std::vector<REdge> E2;
        TestGraph<ll> g2(n, {});
        int m2 = (int)(gen() % (2 * n + 2));
        for (int j = 0; j < m2; ++j)
        {
            int u = 1 + (int)(gen() % n), v = 1 + (int)(gen() % n);
            ll w = (ll)(gen() % 1000);
            E2.push_back({u, v, w});
            g2.add_wedge(u, v, w);
        }
        auto fw2 = floyd(n, E2);
        for (int s = 1; s <= n; ++s)
            expect_eq(g2.sssp(s), fw2[s], "floyd-sparse", it);
    }
}

// ---------------------------------------------------------------------------
// 3. differential test against a reference heap Dijkstra (medium graphs)
// ---------------------------------------------------------------------------
static void test_ref_random()
{
    std::printf("== random vs reference Dijkstra (n<=3000, 4 density regimes) ==\n");
    std::mt19937_64 gen(999);
    const int densities[4] = {1, 3, 10, 60}; // m = density * n
    int it = 0;
    for (int n : {1, 2, 5, 50, 500, 3000})
        for (int d : densities)
        {
            ++it;
            int m = d * n;
            if ((ll)m > (ll)n * (n - 1) / 2 + 5)
                m = (int)((ll)n * (n - 1) / 2 + 5);
            std::vector<REdge> E;
            TestGraph<ll> g(n, {});
            for (int j = 0; j < m; ++j)
            {
                int u = 1 + (int)(gen() % n), v = 1 + (int)(gen() % n);
                ll w = 1 + (ll)(gen() % 1000000);
                E.push_back({u, v, w});
                g.add_wedge(u, v, w);
            }
            for (int t = 0; t < 3; ++t)
            {
                int s = 1 + (int)(gen() % n);
                expect_eq(g.sssp(s), ref_dijkstra(n, E, s), "refdij", it);
            }
        }
}

// ---------------------------------------------------------------------------
// 4. weight_type variants (int / double) and the -1 sentinel
// ---------------------------------------------------------------------------
static void test_weight_types()
{
    std::printf("== weight_type variants ==\n");
    {
        TestGraph<int> g(4, {});
        g.add_wedge(1, 2, 3);
        g.add_wedge(2, 3, 4);
        g.add_wedge(1, 4, 20);
        auto d = g.sssp(1);
        expect_eq(std::vector<ll>(d.begin(), d.end()), {-1, 0, 3, 7, 20}, "int-weight", 0);
    }
    {
        TestGraph<double> g(3, {});
        g.add_wedge(1, 2, 0.5);
        g.add_wedge(2, 3, 0.25);
        auto d = g.sssp(1);
        expect_single(d[3] == 0.75 ? 0 : 1, 0, "double-weight", 0);
        expect_single(d[0], -1.0, "double-weight/index0", 0);
    }
    // unsigned weight_type is now rejected at compile time: sssp 的 static_assert 要求
    // weight_type 有符号(用 -1 表示不可达),所以这里不再有 unsigned 用例。
}

// ---------------------------------------------------------------------------
// 5. differential test: sssp_fib_heap (Fibonacci heap + decrease_key) vs sssp
//    两条实现共用同一个契约(dis[v] == -1 表示不可达),直接互为基准。
// ---------------------------------------------------------------------------
static void test_fib_heap_random()
{
    std::printf("== sssp_fib_heap vs sssp (Fibonacci heap + decrease_key) ==\n");
    std::mt19937_64 gen(2024);
    const int densities[4] = {1, 2, 5, 30}; // m = density * n
    int it = 0;
    for (int n : {1, 2, 3, 17, 200, 1500})
        for (int d : densities)
        {
            ++it;
            int m = d * n;
            if ((ll)m > (ll)n * (n - 1) / 2 + 3)
                m = (int)((ll)n * (n - 1) / 2 + 3);
            TestGraph<ll> g(n, {});
            for (int j = 0; j < m; ++j)
            {
                int u = 1 + (int)(gen() % n), v = 1 + (int)(gen() % n);
                ll w = (ll)(gen() % 4); // 含 0 权边
                g.add_wedge(u, v, w);
            }
            for (int t = 0; t < 3; ++t)
            {
                int s = 1 + (int)(gen() % n);
                expect_eq(g.sssp_fib_heap(s), g.sssp(s), "fib", it);
            }
        }

    // 无权图:edge_weight 恒为 1,应与 sssp 的 BFS 层数一致
    for (int it2 = 0; it2 < 30; ++it2)
    {
        int n = 1 + (int)(gen() % 30);
        GraphAlgorithms<unweighted_edge_type> g(n, {});
        for (int k = 0; k < 2 * n; ++k)
        {
            int u = 1 + (int)(gen() % n), v = 1 + (int)(gen() % n);
            if (u != v)
                g.add_edge(u, v);
        }
        for (int s = 1; s <= n; ++s)
        {
            ++g_check;
            if (g.sssp_fib_heap(s) != g.sssp(s) && ++g_fail <= 12)
                std::printf("FAIL [fib-unweighted #%d] from %d\n", it2, s);
        }
    }
}

// ---------------------------------------------------------------------------
// 6. documented limitation: negative weights
// ---------------------------------------------------------------------------
static void test_negative()
{
    std::printf("== negative weights (Dijkstra is not applicable) ==\n");
    TestGraph<ll> g(4, {});
    g.add_wedge(1, 2, 1);
    g.add_wedge(2, 3, 1);
    g.add_wedge(1, 3, 5);
    g.add_wedge(3, 4, -10);
    g.add_wedge(2, 4, 1); // shortest 1-2-4 = 2 ; 1-2-3-4 = -8
    auto d = g.sssp(1);
    std::printf("   [info] with a negative edge: dis = ");
    for (size_t i = 1; i < d.size(); ++i)
        std::printf("%lld%c", (long long)d[i], i + 1 == d.size() ? '\n' : ' ');
    std::printf("   [info] true answers are 0 1 -8 ... (algorithm is expected to be wrong here)\n");
}

// ---------------------------------------------------------------------------
// 7. complexity measurement
// ---------------------------------------------------------------------------
static double time_sssp_ms(TestGraph<ll> &g, int s, int repeat)
{
    double best = 1e18;
    for (int r = 0; r < repeat; ++r)
    {
        auto t0 = Clock::now();
        volatile ll sink = 0;
        auto d = g.sssp(s);
        sink = d[g.n()];
        (void)sink;
        auto t1 = Clock::now();
        best = std::min(best, std::chrono::duration<double, std::milli>(t1 - t0).count());
    }
    return best;
}

static void build_random(TestGraph<ll> &g, int n, int m, std::mt19937_64 &gen)
{
    for (int j = 0; j < m; ++j)
    {
        int u = 1 + (int)(gen() % n), v = 1 + (int)(gen() % n);
        if (u == v)
            v = v == n ? 1 : v + 1;
        g.add_wedge(u, v, 1 + (ll)(gen() % 1000));
    }
}

static void test_complexity()
{
    std::printf("== complexity: fixed average degree (m = 4n) ==\n");
    std::printf("   (n is capped by graph.h MAX_VERTEX_ID = %d)\n", MAX_VERTEX_ID);
    std::mt19937_64 gen(7);
    double prev_t = 0;
    int prev_n = 0;
    std::printf("%10s %10s %10s %12s %14s %14s\n", "n", "m", "sssp[ms]", "ms/(nlogn)",
                "refDij[ms]", "ratio");
    for (int k = 12; k <= 17; ++k)
    {
        int n = 1 << k, m = 4 * n;
        TestGraph<ll> g(n, {});
        for (int j = 0; j < m; ++j)
        {
            int u = 1 + (int)(gen() % n), v = 1 + (int)(gen() % n);
            if (u == v)
                v = v == n ? 1 : v + 1;
            ll w = 1 + (ll)(gen() % 1000);
            g.add_wedge(u, v, w);
        }
        double t = time_sssp_ms(g, 1, 3);
        double logn = std::log2((double)n);
        double t_ref = 0;
        {
            // reference on the same logical graph
            std::vector<std::vector<std::pair<int, ll>>> adj(n + 1);
            for (int u = 1; u <= n; ++u)
                for (const auto &e : g.adj_list(u))
                    adj[u].push_back({e.index, e.weight});
            auto t0 = Clock::now();
            const ll INF = std::numeric_limits<ll>::max() / 4;
            std::vector<ll> d(n + 1, INF);
            std::priority_queue<std::pair<ll, int>, std::vector<std::pair<ll, int>>,
                                std::greater<std::pair<ll, int>>>
                pq;
            d[1] = 0;
            pq.push({0, 1});
            while (!pq.empty())
            {
                auto [du, u] = pq.top();
                pq.pop();
                if (du != d[u])
                    continue;
                for (auto [v, w] : adj[u])
                    if (du + w < d[v])
                    {
                        d[v] = du + w;
                        pq.push({d[v], v});
                    }
            }
            auto t1 = Clock::now();
            t_ref = std::chrono::duration<double, std::milli>(t1 - t0).count();
        }
        std::printf("%10d %10d %10.2f %12.4f %14.2f %14.2f\n", n, m, t, t / (n * logn), t_ref,
                    t / t_ref);
        if (prev_n)
            std::printf("   growth %d->%d: time x%.2f, n*log2(n) x%.2f, m*log2(m) x%.2f\n",
                        prev_n, n, t / prev_t, (n * logn) / (prev_n * std::log2((double)prev_n)),
                        (m * std::log2((double)m)) /
                            (4.0 * prev_n * std::log2(4.0 * prev_n)));
        prev_t = t;
        prev_n = n;
    }
}

static void test_complexity_in_m()
{
    std::printf("== complexity: fixed n = 65536, growing m ==\n");
    std::printf("   %10s %10s %12s %10s\n", "m", "m/n", "sssp[ms]", "ms/m[ns]");
    std::mt19937_64 gen(11);
    const int n = 65536;
    for (int d : {1, 2, 4, 8, 16, 32})
    {
        TestGraph<ll> g(n, {});
        build_random(g, n, d * n, gen);
        double t = time_sssp_ms(g, 1, 3);
        std::printf("%10d %10d %12.2f %10.1f\n", d * n, d, t, t * 1e6 / (d * n));
    }
}

// runtime of the *public* build path (multimap based add_edge) for comparison
static void test_build_cost()
{
    std::printf("== build cost via public ctor (Graph::add_edge, multimap) ==\n");
    std::mt19937_64 gen(3);
    for (int k = 12; k <= 16; ++k)
    {
        int n = 1 << k, m = 4 * n;
        std::vector<std::pair<int, int>> E;
        E.reserve(m);
        for (int j = 0; j < m; ++j)
        {
            int u = 1 + (int)(gen() % n), v = 1 + (int)(gen() % n);
            if (u == v)
                v = v == n ? 1 : v + 1;
            E.push_back({u, v});
        }
        auto t0 = Clock::now();
        GraphAlgorithms<weighted_edge_type<ll>> g(n, E);
        auto t1 = Clock::now();
        double build = std::chrono::duration<double, std::milli>(t1 - t0).count();
        auto t2 = Clock::now();
        auto d = g.sssp(1);
        auto t3 = Clock::now();
        double dijk = std::chrono::duration<double, std::milli>(t3 - t2).count();
        std::printf("   n=%7d m=%7d  build %8.2f ms   sssp %6.2f ms  (build/sssp = %.1fx)\n", n,
                    m, build, dijk, build / dijk);
    }
}

int main()
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    test_handmade();
    test_floyd_random();
    test_ref_random();
    test_weight_types();
    test_fib_heap_random();
    test_negative();
    std::printf("\nchecks=%d failures=%d\n\n", g_check, g_fail);
    if (g_fail)
        std::printf("*** SOME CORRECTNESS CHECKS FAILED ***\n\n");

    test_complexity();
    test_complexity_in_m();
    test_build_cost();
    return g_fail ? 1 : 0;
}
