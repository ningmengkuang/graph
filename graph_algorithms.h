//------------------------------------------------------------------------------
// Code block: File Description
//------------------------------------------------------------------------------
/*
文件说明：
GraphAlgorithms:在 Graph 的基础上提供具体图算法
（割点、二分图判定、欧拉迹、点双连通分量分解、平面性测试等）。

依赖方向只有一个：graph_algorithms.h -> graph.h。
graph.h 不得反向包含本文件，否则会形成循环依赖。
用到 GraphAlgorithms 的翻译单元必须自己 include 本文件（不要依赖传递包含）。
*/

//------------------------------------------------------------------------------
// Code block: Header Guard
//------------------------------------------------------------------------------
#ifndef GRAPH_ALGORITHMS_H // #pragma once
#define GRAPH_ALGORITHMS_H

//------------------------------------------------------------------------------
// Code block: Includes
//------------------------------------------------------------------------------
#include <algorithm>
#include <climits>
#include <list>
#include <set>
#include <utility>
#include <vector>

#include "./graph.h"

//------------------------------------------------------------------------------
// Code block: Struct & Enum
//------------------------------------------------------------------------------
/*
    二分图判定中顶点的染色状态。
    UNVIS:尚未访问；SAME / DIF:两种不同的颜色，相邻顶点必须取不同颜色。
*/
typedef enum
{
    UNVIS = 0,
    SAME = 1,
    DIF = 2
} vis_type;

//------------------------------------------------------------------------------
// Code block: Class Definition
//------------------------------------------------------------------------------
/*
    GraphAlgorithms:在 Graph 的基础上提供具体图算法
    （割点、二分图判定、欧拉迹、点双连通分量分解等）。
*/
template <typename edge_type>
class GraphAlgorithms : public Graph<edge_type>
{
    /*
        Hierholzer 算法走欧拉迹的递归过程:从 u 出发沿着尚未使用的边深入，
        回溯时把顶点插入序列前端，从而得到经过这些边的一条顶点序列。
        @param u 当前所在的顶点
        @param edge_vis 已使用边的计数集合，用于判断某条边是否还能走
        @param cur 各顶点在邻接表中的扫描游标，指向下一条待检查的出边
        @returns 从 u 出发走出的顶点序列（list，首元素为 u）
    */
    std::list<int> _eular_trail(int u, std::multiset<std::pair<int, int>> &edge_vis,
                                std::vector<int> &cur) const;
    /*
        二分图判定的递归染色过程:给尚未染色的邻居染上与 u 相反的颜色，
        若遇到与 u 同色的邻居则说明存在奇环，判定失败。
        @param u 当前搜索到的顶点
        @param vis 各顶点的染色状态（UNVIS / SAME / DIF）
        @returns 以 u 为根的搜索子树是否满足二分性
    */
    bool _is_bipartite(int u, std::vector<vis_type> &vis) const;
    /*
        求点双连通分量（块）。
        @returns 无
        注意:当前尚未实现（无定义、无调用），保留以备后续补全。
    */
    void get_block();
    /*
        求出四个元素中最小的两个,并赋给x1,x2
        默认x1 <= x2,x3 <= x4(x4可能不存在)
    */
    void min2_in4(int &x1, int &x2, int x3, int x4) const
    {
        x1 = std::min(x1, x3);
        x2 = x1 <= x3 ? std::min(x2, x3) : std::min(x1, x4);
    }
    /*
        tarjan算法用于ht算法的拓展,求出low与low2
    */
    void _dfs_ht(int u, int f, int &dfs_time, std::vector<int> &dfn, std::vector<int> &low, std::vector<int> &low2, std::vector<std::vector<std::pair<int, int>>> &buckets) const
    {
        dfn[u] = low[u] = low2[u] = ++dfs_time;
        for (const edge_type &edge : this->_adj[u])
        {
            int v = edge.index;
            if (v == f)
                continue;
            if (!dfn[v])
            {
                _dfs_ht(v, u, dfs_time, dfn, low, low2, buckets);
                min2_in4(low[u], low2[u], low[v], low2[v]);
                if (low2[v] >= u)
                    buckets[low[v] << 1].push_back({u, v});
                else
                    buckets[low[v] << 1 | 1].push_back({u, v});
            }
            else
            {
                min2_in4(low[u], low2[u], dfn[v], INT_MAX);
                buckets[v << 1].push_back({u, v});
            }
        }
    }

public:
    //--------------------------------------------------------------------------
    // Code block: Type Aliases
    //--------------------------------------------------------------------------
    /* 权值类型来自基类 Graph(由 edge_type 推出);依赖基类的类型名不能直接查询,故用 using 引进本作用域 */
    using weight_type = typename Graph<edge_type>::weight_type;

    //--------------------------------------------------------------------------
    // Code block: Construction
    //--------------------------------------------------------------------------
    /*
        用 n 个顶点（编号依次为 1,2,...,n）和给定边表构造一张图，并加入所有边。
        @param n 顶点个数
        @param edges 边表，每一项是一对端点编号
        @returns 无
    */
    GraphAlgorithms(
        int n,
        const std::vector<std::pair<int, int>> &edges);

    //--------------------------------------------------------------------------
    // Code block: Algorithms
    //--------------------------------------------------------------------------
    /*
        求无向图的所有割点。
        @returns 割点的编号列表（转发到 Graph::find_cut_vertex）
    */
    std::vector<int> articulation_points() const { return this->find_cut_vertex(); }
    /*
        判断无向图是否为二分图。
        @returns 是二分图返回 true，否则返回 false
    */
    bool is_bipartite() const;
    /*
        求一条欧拉迹（经过每条边恰好一次的一条通路）。
        @returns 依次经过的顶点编号序列；不存在欧拉迹时返回空向量；
                 当 m = 0 时返回仅含一个合法顶点的序列
    */
    std::vector<int> euler_trail() const;
    /*
        求全部点双连通分量（块）。
        @returns 每个块用其边集（(u,v) 的列表）表示
        注意:当前返回空向量，尚未实现。
    */
    std::vector<std::vector<std::pair<int, int>>> blocks() const;
    /*
        判断一个图是否是平面图
        John hopcroft , Robert Tarjan Algo
        @returns 这个图是否为平面图
    */
    bool planarity_test_ht() const;
    //---------------------------------------------------
    //Algorithms ONLY for weighted graph
    //---------------------------------------------------
    /*
        SSSP:non-negative weight Dijkstra(懒删除小根堆)。
        权值类型由 edge_type 推出(见上面的 weight_type 别名):带权图用加权边自己的
        w_type,无权图按每条边权为 1 处理(即 BFS 层数)。
        复杂度 O(m log m);简单图有 m <= n^2,故为 O(m log n)。
        约定:不可达顶点在返回值中记为 -1,因此 weight_type 必须是有符号类型。
        @param s 起点编号,需满足 0 < s < _adj.size()
        @returns 长度为 n+1 的距离向量:dis[v] 为 s 到 v 的最短距离,不可达为 -1;
                 0 号下标空置(恒为 -1)
        注意:不要把它改回成员模板。类模板的显式实例化不覆盖成员模板,那样就得
              为每个 weight_type 单独写一行实例化。
    */
    std::vector<weight_type> sssp(int s);
    /*
        同上,用小根斐波那契堆。
        复杂度 O(m + n log n):decrease_key 摊还 O(1),extract_min 摊还 O(log n)。
        常数比 sssp 大 (节点随机访存多) , 实测只在 m / n 大约超过 10 的稠密图上
        才追平或略胜 sssp; 稀疏图请用 sssp。
        @param s 起点编号,需满足 0 < s < _adj.size()
        @returns 与 sssp 完全相同的距离向量
    */
    std::vector<weight_type> sssp_fib_heap(int s);

    /*
        Prim:algorithm
        注意:只覆盖起点所在的那个连通块,非连通图返回的不是"最小生成森林"。
        @return the total weight of the MST
    */
    weight_type minimum_spanning_tree() requires edge_traits<edge_type>::is_weighted;
    /*
        同上,但用小根斐波那契堆 + decrease_key(每个顶点在堆里至多一个节点),
        复杂度 O(m + n log n)。起点取顶点集里最小编号的那个。
        语义与 minimum_spanning_tree 完全一致:只覆盖起点所在连通块,
        非连通图返回的不是最小生成森林。
        常数比 priority_queue 版本大,稀疏图上更慢,优势只体现在稠密图。
        @return 起点所在连通块的最小生成树总权值
    */
    weight_type mst_fib_heap() requires edge_traits<edge_type>::is_weighted;
};

#endif // GRAPH_ALGORITHMS_H
