/*
文件说明：
默认类中的变量都以下划线开头
未完成: 拷贝构造函数（暂时不需要）；
测试相关:测试代码（main函数）在单模块测试时保留,UNFIED_TEST时不参与编译.
*/

//------------------------------------------------------------------------------
// Code block: Includes
//------------------------------------------------------------------------------
#include "./graph.h"

//------------------------------------------------------------------------------
// Code block: Configuration Macros
//------------------------------------------------------------------------------
/* 总开关宏：定义 OFFLINE_TEST 表示本地离线调试模式（保留自测 main 与调试输出）；
   提交整个工程时不定义它，相关调试痕迹即全部失效化。 */
#define OFFLINE_TEST
/* 关闭断言 */
#define NDEBUG
// #define assert(...) true

//------------------------------------------------------------------------------
// Code block: Graph — Implementation
//------------------------------------------------------------------------------

template <typename edge_type>
void Graph<edge_type>::_find_scc(int u, std::vector<int> &low, std::vector<int> &dfn, int &dfs_time,
                                 std::stack<int> &st, std::vector<bool> &in_st, std::vector<std::vector<int>> &scc_vec) const
{
    st.push(u);
    in_st[u] = true;
    low[u] = dfn[u] = ++dfs_time;
    for (const edge_type &edge : _adj[u])
    {
        int v = edge.index;
        if (!dfn[v])
        {
            _find_scc(v, low, dfn, dfs_time, st, in_st, scc_vec);
            low[u] = std::min(low[v], low[u]);
        }
        else if (in_st[v])
        {
            low[u] = std::min(dfn[v], low[u]);
        }
    }
    if (dfn[u] == low[u])
    {
        std::vector<int> cur_scc;
        while (st.top() != u)
        {
            int v = st.top();
            st.pop();
            in_st[v] = false;
            cur_scc.push_back(v);
        }
        st.pop();
        cur_scc.push_back(u);
        in_st[u] = false;

        scc_vec.push_back(cur_scc);
    }
}

template <typename edge_type>
std::vector<std::vector<int>> Graph<edge_type>::find_scc() const
{
    // DFS及其拓展tarjan算法(find_cut_vertex,find_cut_edge)所用时间戳dfs_time,(访问vis[](使用dfn代替));
    int dfs_time;
    // 时间戳标记dfn[]
    std::vector<int> dfn(_adj.size(), 0);
    // 当前节点以及后代节点的反向边能连到的最浅的节点的时间戳
    std::vector<int> low(_adj.size(), 0);
    // 结点栈
    std::stack<int> st;
    // 结点是否在栈中
    std::vector<bool> in_st(_adj.size());
    // 以scc结点向量为分量的向量
    std::vector<std::vector<int>> scc_vec;

    dfs_time = 0;
    for (int v : _v)
    {
        if (!dfn[v])
            _find_scc(v, low, dfn, dfs_time, st, in_st, scc_vec);
    }

    return scc_vec;
}

template <typename edge_type>
void Graph<edge_type>::_find_cut_edge(int u, int f, std::vector<int> &low, std::vector<int> &dfn,
                                      int &dfs_time, std::vector<std::pair<int, int>> &cut_edge) const
{
    dfn[u] = low[u] = ++dfs_time;
    for (const edge_type &edge : _adj[u])
    {
        int v = edge.index;
        if (!dfn[v]) // 树边
        {
            _find_cut_edge(v, u, low, dfn, dfs_time, cut_edge);
            low[u] = std::min(low[u], low[v]);
            if (low[v] > dfn[u] && this->edge_multiplicity(u, v) == 1)
            {
                cut_edge.push_back({u, v});
            }
        }
        else if (v != f) // 后向边
        {
            low[u] = std::min(low[u], dfn[v]);
        }
    }
}

template <typename edge_type>
std::vector<std::pair<int, int>> Graph<edge_type>::find_cut_edge() const
{
    // DFS及其拓展tarjan算法(find_cut_vertex,find_cut_edge)所用时间戳dfs_time,(访问vis[](使用dfn代替));
    int dfs_time;
    // 时间戳标记dfn[]
    std::vector<int> dfn(_adj.size(), 0);
    // 当前节点以及后代节点的反向边能连到的最浅的节点的时间戳
    std::vector<int> low(_adj.size(), 0);
    // 是否属于割点集合 is_cut_vertex
    std::vector<std::pair<int, int>> cut_edge;

    dfs_time = 0;
    for (int v : _v)
    {
        if (!dfn[v])
        {
            _find_cut_edge(v, 0, low, dfn, dfs_time, cut_edge);
        }
    }

    return cut_edge;
}

template <typename edge_type>
void Graph<edge_type>::_find_cut_vertex(int u, int f, std::vector<int> &low, std::vector<int> &dfn,
                                        int &dfs_time, std::vector<bool> &is_cut_vertex) const
{
    low[u] = dfn[u] = ++dfs_time;
    is_cut_vertex[u] = false;
    int child_cnt = 0;
    for (const edge_type &edge : _adj[u])
    {
        int v = edge.index;
        if (v == f) // 不回头访问父节点
            continue;
        if (!dfn[v]) // 树边
        {
            _find_cut_vertex(v, u, low, dfn, dfs_time, is_cut_vertex);
            child_cnt++;
            if (f != 0 && low[v] >= dfn[u] /*小心啊啊啊*/)
                is_cut_vertex[u] = true;
            low[u] = std::min(low[u], low[v]);
        }
        else
        { // 后向边
            low[u] = std::min(low[u], dfn[v]);
        }
    }
    if (f == 0 && child_cnt > 1) // 是根节点且有多个子节点
        is_cut_vertex[u] = true;
}

template <typename edge_type>
std::vector<int> Graph<edge_type>::find_cut_vertex() const
{
    // DFS及其拓展tarjan算法(find_cut_vertex,find_cut_edge)所用时间戳dfs_time,(访问vis[](使用dfn代替));
    int dfs_time;
    // 时间戳标记dfn[]
    std::vector<int> dfn(_adj.size(), 0);
    // 当前节点以及后代节点的反向边能连到的最浅的节点的时间戳
    std::vector<int> low(_adj.size());
    // 是否属于割点集合 is_cut_vertex
    std::vector<bool> is_cut_vertex(_adj.size(), false);
    dfs_time = 0;
    for (int v : _v)
        if (!dfn[v])
            _find_cut_vertex(v, 0, low, dfn, dfs_time, is_cut_vertex);
    dfn.clear();
    low.clear();
    std::vector<int> cut_vertex;
    for (int v : _v)
    {
        if (is_cut_vertex[v])
        {
            cut_vertex.push_back(v);
        }
    }
    is_cut_vertex.clear();
    return cut_vertex;
}

template <typename edge_type>
void Graph<edge_type>::print() const
{
    std::cerr << "Graph:" << std::endl;
    std::cerr << "vertex set:" << std::endl;
    for (int v : _v)
        std::cerr << v << " ";
    std::cerr << std::endl;

    std::cerr << "edge set" << std::endl;
    for (auto e : _e)
        std::cerr << '(' << e.first.first << ',' << e.first.second << ')'
                  << " id:" << e.second << std::endl;
    std::cerr << std::endl;

    std::cerr << "adjacency list" << std::endl;
    for (int u : _v)
    {
        std::cerr << "vertex:" << u << std::endl;
        for (const edge_type &edge : _adj[u])
            std::cerr << edge.index << " ";
        std::cerr << std::endl;
    }
    std::cerr << std::endl;
}

template <typename edge_type>
Graph<edge_type>::Graph()
{
    _adj = std::vector<std::vector<edge_type>>();
    _v = std::set<int>();
    _e = std::multimap<std::pair<int, int>, int>();
}

template <typename edge_type>
Graph<edge_type>::~Graph()
{
    _adj.clear();
    _v.clear();
    _e.clear();
}

template <typename edge_type>
Graph<edge_type> Graph<edge_type>::edge_induced_subgraph(const std::vector<int> &edge_ids) const
{
    Graph ans;
    std::set<int> edge_id_set;
    for (int id : edge_ids)
        edge_id_set.insert(id);
    for (auto e : _e)
    {
        int edge_id = e.second;
        if (edge_id_set.count(edge_id))
        {
            int u = e.first.first;
            int v = e.first.second;

            if (v > u /*去掉反平行边*/)
                continue;
            if (!ans.is_vertex_in_v(u))
                ans.add_vertex(u);
            if (!ans.is_vertex_in_v(v))
                ans.add_vertex(v);

            ans.add_edge(u, v);
        }
    }
    return ans;
}

template <typename edge_type>
Graph<edge_type> Graph<edge_type>::vertex_induced_subgraph(const std::vector<int> &vertices) const
{
    Graph ans;
    for (int v : vertices)
        ans.add_vertex(v);
    for (int u : _v)
    {
        if (!ans._v.count(u))
            continue;

        for (const edge_type &edge : _adj[u])
        {
            int v = edge.index;
            if (!ans._v.count(v) || v > u /*去掉反平行边*/)
                continue;

            ans.add_edge(u, v);
        }
    }
    return ans;
}

template <typename edge_type>
int Graph<edge_type>::add_vertex(int x)
{
    assert(0 < (x) && (x) <= MAX_VERTEX_ID);
    if (!_v.count(x))
    {
        _v.insert(x);
        if (x >= (int)_adj.size() /*小心*/)
        {
            _adj.resize(x + 1, std::vector<edge_type>(0));
        }
    }
    return /*小心*/ (int)_v.size();
}

template <typename edge_type>
void Graph<edge_type>::add_edge(int u, int v)
{
    assert(IS_IN_RANGE(u) && IS_IN_RANGE(v));
    if (_v.count(u) && _v.count(v))
    {
        _adj[u].push_back(edge_type{v});
        _adj[v].push_back(edge_type{u});
        int edge_id = edge_count() + 1;
        _e.insert({{u, v}, edge_id});
        _e.insert({{v, u}, edge_id});
    }
}

template<typename edge_type>
void Graph<edge_type>::add_edge(int u, int v, weight_type w) requires edge_traits<edge_type>::is_weighted
{
    assert(IS_IN_RANGE(u) && IS_IN_RANGE(v));
    if (_v.count(u) && _v.count(v))
    {
        _adj[u].push_back(edge_type{v, w});
        _adj[v].push_back(edge_type{u, w});
        int edge_id = edge_count() + 1;
        _e.insert({{u, v}, edge_id});
        _e.insert({{v, u}, edge_id});
    }
}

//------------------------------------------------------------------------------
// Code block: Explicit Instantiation
//------------------------------------------------------------------------------
/*
    模板的定义在本文件内,没有实例化点就不会生成任何代码,别的翻译单元只看到声明时
    链接器必然报 undefined reference。这里显式实例化本地自测要用的 edge_type;
    需要新的类型时照抄一行即可(无权图用 unweighted_edge_type,带权图用 weighted_edge_type<W>)。
*/
template class Graph<unweighted_edge_type>;
template class Graph<weighted_edge_type<long long>>;

//------------------------------------------------------------------------------
// Code block: GraphAlgorithms — Implementation
//------------------------------------------------------------------------------
/* 已迁移到 graph_algorithms.cpp（实现体与 graph.h 的类定义分离）。 */

// 暂时不封装
// 网络流
class flow_graph
{
    struct edge_type
    {
        int weight; // capacity
        int index;
        int next;
    };
    std::vector<edge_type> edges;
    std::vector<int> dep;       // 分层图结点到源点的距离+1(这样就不要vis)
    std::vector<int> head, cur; // 当前弧优化

    void init()
    {
        // 方便链表NULL判断
        edges.push_back(edge_type{0, 0, 0});
        edges.push_back(edge_type{0, 0, 0});
    }

    void add_edge(int u, int v, int w)
    {
        edges.push_back(edge_type{w, v, head[u]});
        head[u] = edges.size() - 1;
        edges.push_back(edge_type{0, u, head[v]});
        head[v] = edges.size() - 1;
    }
    
    void push_flow(int edge_id, int f)
    {
        edges[edge_id].weight -= f;
        edges[edge_id ^ 1].weight += f;
    }
    /*
        在残量网络上建立分层图
        @param s,t 源点与汇点
        @return bool 残量网络是否存在从源点到汇点的路径
        @return (隐含在dep向量中)
    */
    bool bfs(int s, int t)
    {
        std::queue<int> q;
        q.push(s);
        fill(dep.begin(), dep.end(), 0);
        dep[s] = 1;
        cur[s] = head[s];
        while (!q.empty())
        {
            int u = q.front();
            q.pop();
            for (int p = head[u]; p; p = edges[p].next)
            {
                int v = edges[p].index;
                if (!dep[v] && edges[p].weight)
                {
                    dep[v] = dep[u] + 1;
                    q.push(v);
                }
            }
        }
        return dep[t] != 0;
    }
    /*
        在分层图上找增广路
        @param u 当前访问的结点
        @param rema_flow 向 u 推进的流
        @param t 汇点
        @return u 最终能推进的流
    */
    int dfs(int u, int rema_flow, int t)
    {
        if (u == t)
            return rema_flow;

        int tot_flow = 0;
        for (int &p = cur[u]; p && rema_flow; p = edges[p].next)
        {
            int v = edges[p].index;
            if (edges[p].weight && dep[v] == dep[u] + 1)
            {
                int uv_flow = std::min(edges[p].weight, rema_flow);
                uv_flow = dfs(v, uv_flow, t);
                rema_flow -= uv_flow;
                tot_flow += uv_flow;
                push_flow(p, uv_flow);
            }
        }
        return tot_flow;
    }
    int dinic(int s, int t, int n)
    {
        dep = std::vector<int>(n + 1, 0);
        int ans = 0;
        while (bfs(s, t))
        {
            cur = head;
            ans += dfs(s, INT_MAX, t);
        }
        return ans;
    }
};

//------------------------------------------------------------------------------
// Code block: Main Function
//------------------------------------------------------------------------------
/*
    单模块自测入口：仅当定义了 OFFLINE_TEST 时参与编译，UNIFIED_TEST 时不参与编译。
    与 graph_algorithms.cpp 的独立自测 main 互斥：当定义了 GRAPH_ALGORITHMS_TEST 时，
    由算法模块提供唯一 main，本文件的 main 让位，避免链接期重复定义。
    @returns 进程退出码
*/
#ifdef OFFLINE_TEST
#ifndef GRAPH_ALGORITHMS_TEST
using namespace std;
int main()
{
}
#endif // GRAPH_ALGORITHMS_TEST
#endif // OFFLINE_TEST
