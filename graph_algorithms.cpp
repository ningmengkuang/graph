/*
文件说明：
GraphAlgorithms 的实现体（从 graph.cpp 中拆出）。
类内成员变量一律以下划线开头。

测试相关：
本文件不占用 OFFLINE_TEST 开关 —— 该开关由 graph.cpp 定义并自带唯一 main，
因此 graph.cpp + graph_algorithms.cpp 一起编译时不会出现两个 main。
单独测本模块时用：
    g++ -std=c++20 -DGRAPH_ALGORITHMS_TEST graph.cpp graph_algorithms.cpp
此时 graph.cpp 的 main 被抑制，由本文件末尾的 main 提供唯一入口。
*/

//------------------------------------------------------------------------------
// Code block: Includes
//------------------------------------------------------------------------------
#include "./graph_algorithms.h"
#include "./FibHeap.h"

#include <functional>
#include <list>
#include <queue>
#include <set>
#include <type_traits>
#include <utility>
#include <vector>

//------------------------------------------------------------------------------
// Code block: Configuration Macros
//------------------------------------------------------------------------------
/* 单模块自测开关：需要单独链接本文件时由 -DGRAPH_ALGORITHMS_TEST 打开 */
// #define GRAPH_ALGORITHMS_TEST

//------------------------------------------------------------------------------
// Code block: GraphAlgorithms — Implementation
//------------------------------------------------------------------------------

// To be finished
template <typename edge_type>
std::vector<std::vector<std::pair<int, int>>> GraphAlgorithms<edge_type>::blocks() const
{
    std::vector<std::vector<std::pair<int, int>>> ans;

    return ans;
}

template <typename edge_type>
GraphAlgorithms<edge_type>::GraphAlgorithms(
    int n,
    const std::vector<std::pair<int, int>> &edges)
{
    for (int i = 1; i <= n; ++i)
    {
        this->add_vertex(i);
    }
    for (auto e : edges)
    {
        this->add_edge(e.first, e.second);
    }
}

template <typename edge_type>
std::list<int> GraphAlgorithms<edge_type>::_eular_trail(int u, std::multiset<std::pair<int, int>> &edge_vis,
                                                        std::vector<int> &cur) const
{
    std::list<int> ans;
    while (cur[u] < this->_adj[u].size())
    {
        int v = this->_adj[u][cur[u]++].index;
        if (edge_vis.count({u, v}) + edge_vis.count({v, u}) >= this->edge_multiplicity(u, v))
            continue;
        edge_vis.insert({u, v});
        if (!ans.size())
            ans = _eular_trail(v, edge_vis, cur);
        else
        {
            std::list<int> new_trail = _eular_trail(v, edge_vis, cur);
            new_trail.splice(new_trail.end(), ans);
            std::swap(ans, new_trail);
        }
    }
    ans.push_front(u);
    return ans;
}

template <typename edge_type>
bool GraphAlgorithms<edge_type>::is_bipartite() const
{
    std::vector<vis_type> vis(this->_adj.size(), UNVIS);
    bool flag = true;
    for (const int u : this->_v)
    {
        if (flag && vis[u] == UNVIS)
        {
            flag = flag && _is_bipartite(u, vis);
        }
    }
    vis.clear();
    return flag;
}

template <typename edge_type>
std::vector<int> GraphAlgorithms<edge_type>::euler_trail() const
{
    if (this->_e.size() == 0)
    {
        // 若m=0返回任意一个合法顶点组成的序列.图有 n 个顶点,编号为 1~n.图可能不连通,允许重边和自环.
        return std::vector<int>(1, 1);
    }
    std::vector<int> deg(this->_adj.size(), 0);
    std::vector<int> odd_vertex;
    for (const int v : this->_v)
    {
        deg[v] = this->_adj[v].size();
        if ((deg[v] & 1) == 1)
        {
            odd_vertex.push_back(v);
        }
    }
    if (odd_vertex.size() != 0 && odd_vertex.size() != 2)
    {
        // 若不存在欧拉迹,C++ 返回空向量
        return std::vector<int>();
    }
    std::vector<int> cur(this->_adj.size(), 0);
    std::list<int> ans_trail_list;
    std::multiset<std::pair<int, int>> edge_vis;
    if (odd_vertex.size() == 2)
        ans_trail_list = _eular_trail(odd_vertex.front(), edge_vis, cur);
    else
    {
        int v = 0;
        for (int u : this->_v)
            if (deg[u])
            {
                v = u;
                break;
            }
        ans_trail_list = _eular_trail(v, edge_vis, cur);
    }
    for (const int u : this->_v)
    {
        while (cur[u] < this->_adj[u].size() &&
               edge_vis.count({u, this->_adj[u][cur[u]].index}) +
                       edge_vis.count({this->_adj[u][cur[u]].index, u}) >=
                   this->edge_multiplicity(u, this->_adj[u][cur[u]].index))
            cur[u]++;
        if (cur[u] < this->_adj[u].size())
        {
            // 图不连通
            // 若不存在欧拉迹,C++ 返回空向量
            return std::vector<int>();
        }
    }
    return std::vector<int>(ans_trail_list.begin(), ans_trail_list.end());
}

template <typename edge_type>
bool GraphAlgorithms<edge_type>::_is_bipartite(int u, std::vector<vis_type> &vis) const
{
    bool flag = true;
    for (const edge_type &edge : this->_adj[u])
    {
        int v = edge.index;
        if (vis[v] == UNVIS)
        {
            vis[v] = vis[u] == SAME ? DIF : SAME;
            flag = flag && _is_bipartite(v, vis);
        }
        else if (vis[v] == vis[u])
        {
            return false;
        }
    }
    return flag;
}

// To be finished
template <typename edge_type>
bool GraphAlgorithms<edge_type>::planarity_test_ht() const
{
    int n = this->_v.size(), dfs_time = 0;
    std::vector<int> dfn(n, 0), low(n, 0), low2(n, 0);
    std::vector<std::vector<std::pair<int, int>>> buckets(n * 2 + 1);
    for (int u = 1; u < n; ++u)
        if (!dfn[u])
            _dfs_ht(u, 0, dfs_time, dfn, low, low2, buckets);
    // dfn.clear();
    // low.clear();
    // low2.clear();
    std::vector<std::vector<int>> new_graph(n);
    for (int phi = 0; phi < buckets.size(); ++phi)
    {
        for (auto e : buckets[phi])
        {
            new_graph[e.first].push_back(e.second);
            new_graph[e.second].push_back(e.first);
        }
    }
}

template <typename edge_type>
GraphAlgorithms<edge_type>::weight_type GraphAlgorithms<edge_type>::minimum_spanning_tree()
    requires edge_traits<edge_type>::is_weighted
{
    if (this->_adj.size() < 2)
        return 0;
    weight_type res = 0;
    int s = 1;
    std::priority_queue<std::pair<weight_type, int>, std::vector<std::pair<weight_type, int>>, std::greater<std::pair<weight_type, int>>> pq;
    std::vector<bool> vis(this->_adj.size(), false);
    pq.push({0, s});
    while (!pq.empty())
    {
        int u = pq.top().second;
        weight_type u_w = pq.top().first;
        pq.pop();
        if (vis[u])
            continue;
        res += u_w;
        vis[u] = true;
        for (const edge_type &e : this->_adj[u])
        {
            int v = e.index;
            weight_type w = e.weight;
            if (!vis[v])
            {
                pq.push({w, v});
            }
        }
    }
    return res;
}

template <typename edge_type>
GraphAlgorithms<edge_type>::weight_type GraphAlgorithms<edge_type>::mst_fib_heap()
    requires edge_traits<edge_type>::is_weighted
{
    if (this->_v.empty() || this->_adj.size() < 2)
        return 0;
    weight_type res = 0;
    const int s = *this->_v.begin();
    using fib_heap_type = FibHeap<std::pair<weight_type, int>>;
    using addr_type = typename fib_heap_type::AddrType;
    fib_heap_type q(this->_adj.size());
    /*
        addr[v] != 0 表示 v 在堆中。
        否则后续 decrease_key 会作用在已经出堆的死节点上(它的 left/right 已经不在任何环链表里),进而把 min_node 指坏。
    */
    std::vector<addr_type> addr(this->_adj.size(), 0);
    std::vector<bool> vis(this->_adj.size(),false);
    addr[s] = q.insert({0, s});
    while (!q.empty())
    {
        std::pair<weight_type, int> tmp = q.extract_min();
        int u = tmp.second;
        weight_type u_w = tmp.first;
        res += u_w;
        vis[u] = true;
        addr[u] = 0;
        for (const edge_type &e : this->_adj[u])
        {
            int v = e.index;
            if(vis[v])
                continue;
            weight_type w = e.weight;
            if (!addr[v])
            {
                addr[v] = q.insert({w, v});
            }
            else
            {
                // decrease_key稍作修改
                q.decrease_key(addr[v], {w, v});
            }
        }
    }
    return res;
}

template <typename edge_type>
std::vector<typename GraphAlgorithms<edge_type>::weight_type>
GraphAlgorithms<edge_type>::sssp(int s)
{
    static_assert(std::is_signed<weight_type>::value,
                  "sssp 用 -1 表示不可达,weight_type 必须是有符号类型(无权图为 int)");
    assert(0 < s && s < (int)this->_adj.size());
    if (s <= 0 || s >= (int)this->_adj.size())
        return std::vector<weight_type>();

    std::vector<weight_type> dis(this->_adj.size(), -1);
    std::vector<bool> vis(this->_adj.size(), false);
    /* 小根堆:(距离, 顶点编号);std::greater 使 top() 取距离最小的一项 */
    std::priority_queue<std::pair<weight_type, int>, std::vector<std::pair<weight_type, int>>,
                        std::greater<std::pair<weight_type, int>>>
        q;
    dis[s] = 0;
    q.push({0, s});
    while (!q.empty())
    {
        const weight_type dis_u = q.top().first;
        const int u = q.top().second;
        q.pop();
        if (vis[u]) /* 懒删除:同一顶点可能入堆多次,第一次出堆的才是最短距离 */
            continue;
        vis[u] = true;
        for (const edge_type &e : this->_adj[u])
        {
            const int v = e.index;
            const weight_type w = edge_weight(e);
            if (dis[v] == -1 || dis[v] > dis_u + w)
            {
                dis[v] = dis_u + w;
                q.push({dis[v], v});
            }
        }
    }
    return dis;
}
//use fibonacci heap (better when the number of edges is large)
template <typename edge_type>
std::vector<typename GraphAlgorithms<edge_type>::weight_type>
GraphAlgorithms<edge_type>::sssp_fib_heap(int s)
{
    static_assert(std::is_signed<weight_type>::value,
                  "sssp 用 -1 表示不可达,weight_type 必须是有符号类型(无权图为 int)");
    assert(0 < s && s < (int)this->_adj.size());
    if (s <= 0 || s >= (int)this->_adj.size())
        return std::vector<weight_type>();

    std::vector<weight_type> dis(this->_adj.size(), -1);
    /* 小根斐波那契堆,tie-break 用顶点编号(pair 的字典序) */
    using fib_heap_type = FibHeap<std::pair<weight_type, int>>;
    using addr_type = typename fib_heap_type::AddrType;
    fib_heap_type q(this->_adj.size());
    /* 各顶点在堆里的节点地址;是否已入堆由 dis[v] == -1 判定,addr 只在 decrease_key 时用 */
    std::vector<addr_type> addr(this->_adj.size(), 0);
    dis[s] = 0;
    addr[s] = q.insert({0, s});
    while (!q.empty())
    {
        std::pair<weight_type, int> tmp = q.extract_min();
        const weight_type dis_u = tmp.first;
        const int u = tmp.second;
        for (const edge_type &e : this->_adj[u])
        {
            const int v = e.index;
            const weight_type new_dis = dis_u + edge_weight(e);
            if (dis[v] == -1)
            {
                dis[v] = new_dis;
                addr[v] = q.insert({new_dis, v});
            }
            else if (dis[v] > new_dis)
            {
                dis[v] = new_dis;
                q.decrease_key(addr[v], {new_dis, v});
            }
        }
    }
    return dis;
}

//------------------------------------------------------------------------------
// Code block: Explicit Instantiation
//------------------------------------------------------------------------------
/*
    与 graph.cpp 中的显式实例化配套:类模板的非模板成员在这里一次性全部生成,
    别的翻译单元直接调用即可。
    sssp 的权值类型由 edge_type 推出(见 graph.h 的 edge_traits),它是普通成员函数,
    所以下面两行已经把它包含进来了 —— 不再需要按 weight_type 单独写实例化行。
    新增带权类型 W 时,graph.cpp 与本文件各加一行即可:
        template class Graph<weighted_edge_type<W>>;
        template class GraphAlgorithms<weighted_edge_type<W>>;
    若希望新类型"零改动"就能用,把本文件的模板定义挪进 .tpp 并由头文件包含(同时给
    常用类型加 extern template,避免每个翻译单元重复实例化)。
*/
template class GraphAlgorithms<unweighted_edge_type>;
template class GraphAlgorithms<weighted_edge_type<long long>>;

//------------------------------------------------------------------------------
// Code block: Main Function
//------------------------------------------------------------------------------
/*
    单模块自测入口：仅当定义了 GRAPH_ALGORITHMS_TEST 时参与编译。
    @returns 进程退出码
*/
#ifdef GRAPH_ALGORITHMS_TEST
int main()
{
}
#endif
