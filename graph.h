//------------------------------------------------------------------------------
// Code block: Header Guard
//------------------------------------------------------------------------------
#ifndef GRAPH_H // #pragma once
#define GRAPH_H

//------------------------------------------------------------------------------
// Code block: Includes
//------------------------------------------------------------------------------
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <ctime>
#include <iostream>
#include <list>
#include <map>
#include <set>
#include <stack>
#include <queue>
#include <vector>
#include <climits>

//------------------------------------------------------------------------------
// Code block: Constants & Typedef
//------------------------------------------------------------------------------
/* 顶点编号的合法上界:顶点编号 v 满足 0 < v <= MAX_VERTEX_ID */
#define MAX_VERTEX_ID ((int)(2e5) + 3)

/* 下标与计数统一使用的整数类型别名 */
typedef int size_type;

/*
全局约定:
1. 类内成员变量一律以下划线开头；
2. vertex_induced_subgraph / edge_induced_subgraph 不保留原始边的编号；
3. 顶点编号 v 的取值范围是 [1,N)，邻接表 _adj 的第 0 号下标空置。
*/

//------------------------------------------------------------------------------
// Code block: Class Definitions
//------------------------------------------------------------------------------

/*
    邻接表 _adj[u] 存放的是"边对象"而不是邻居编号:
    与 u 相邻的顶点编号一律通过 edge.index 取出。
    无权边只需要 index；带权边额外带 weight。
*/
struct unweighted_edge_type
{
    int index;
};

template <typename weight_type>
struct weighted_edge_type
{
    int index;
    weight_type weight;
};

//------------------------------------------------------------------------------
// Code block: Edge Traits
//------------------------------------------------------------------------------
/*
    边类型 traits:从边类型里推导出权值类型。

    - weighted_edge_type<w_type> 的权值类型就是 w_type,is_weighted 为 true;
    - unweighted_edge_type 没有权值,约定按"每条边权为 1"处理(等价于 BFS 层数)。
    新增带权类型(如 weighted_edge_type<double>)直接复用下面的偏特化,不用改这里;
    只有换掉边类型的表示方式时才需要为它补特化。
    primary template 故意不给定义:遇到不认识的边类型时会在编译期报"不完整类型",
    而不是悄悄退化成某个默认行为。
*/
template <typename edge_type>
struct edge_traits;

template <typename w_type>
struct edge_traits<weighted_edge_type<w_type>>
{
    using weight_type = w_type;
    static constexpr bool is_weighted = true;
};

template <>
struct edge_traits<unweighted_edge_type>
{
    using weight_type = int;
    static constexpr bool is_weighted = false;
};

/*
    取一条边的权值。两个重载按参数类型自动选择(普通重载,没有 if constexpr):
    - 带权边返回它自己的 weight;
    - 无权边恒返回 1(等价于 BFS 的层数)。
    @param e 待取权值的边
    @returns 边的权值;unweighted_edge_type 恒为 1
*/
template <typename w_type>
w_type edge_weight(const weighted_edge_type<w_type> &e)
{
    return e.weight;
}

inline int edge_weight(const unweighted_edge_type &)
{
    return 1;
}

template <typename edge_type>
class Graph
{
protected:
    //--------------------------------------------------------------------------
    // Code block: Data Members
    //--------------------------------------------------------------------------
    /* 顶点集:当前图中所有顶点的编号 */
    std::set<int> _v;
    /* 边集:无向边用一对反平行有向边存储，键为 (u,v)，值为从 1 开始的边编号 */
    std::multimap<std::pair<int, int>, int> _e;
    /* 邻接表:_adj[u] 列出与 u 相连的所有边（边对象的 index 为邻居编号），重边对应重复元素 */
    std::vector<std::vector<edge_type>> _adj;

/* 判断顶点编号 x 是否落在邻接表 _adj 的合法下标范围内 */
#define IS_IN_RANGE(x) ((0 < (x) && (x) < _adj.size()))

    /*
        Tarjan 割点算法的递归搜索过程:从 u 出发做 DFS，标记以 u 为根的搜索子树中的割点。
        为了代码易于编写，暂时使用递归来写，不用栈模拟。
        @param u 当前搜索到的顶点
        @param f DFS 树上 u 的父节点（根节点固定传 0）
        @param low 各顶点经自身子树内的反向边能回溯到的最小 dfn
        @param dfn 各顶点的 DFS 时间戳，兼作访问标记（0 表示尚未访问）
        @param dfs_time DFS 时间戳计数器
        @param is_cut_vertex 输出数组，is_cut_vertex[v] 标记 v 是否为割点
        @returns 无（割点结果通过 is_cut_vertex 传出）
        注意:实现体当前尚未完成栈模拟递归,小心stack overflow
    */
    void _find_cut_vertex(int u, int f, std::vector<int> &low, std::vector<int> &dfn,
                          int &dfs_time, std::vector<bool> &is_cut_vertex) const;

    /*
        求无向图割边（桥）集合的递归搜索过程。
        @param u 当前搜索到的顶点
        @param f DFS 树上 u 的父节点（根节点固定传 0）
        @param low 各顶点经自身子树内的反向边能回溯到的最小 dfn
        @param dfn 各顶点的 DFS 时间戳，兼作访问标记（0 表示尚未访问）
        @param dfs_time DFS 时间戳计数器
        @param cut_edge 输出数组
        @returns 无（割边结果在 cut_edge 中给出）
        注意:实现体当前尚未完成栈模拟递归,小心stack overflow
    */
    void _find_cut_edge(int u, int f, std::vector<int> &low, std::vector<int> &dfn,
                        int &dfs_time, std::vector<std::pair<int, int>> &cut_edge) const;
    /*
        求有向图强连通分量的递归搜索过程.
        @param u 当前访问结点
        @param low 各顶点经自身子树内的反向边能回溯到的最小 dfn
        @param dfn 各顶点的 DFS 时间戳，兼作访问标记（0 表示尚未访问）
        @param dfs_time DFS 时间戳计数器
        @param st 结点访问栈
        @param in_st 结点是否在栈中
        @param scc_vec 输出数组
        @returns 无
    */
    void _find_scc(int u, std::vector<int> &low, std::vector<int> &dfn, int &dfs_time,
                   std::stack<int> &st, std::vector<bool> &in_st, std::vector<std::vector<int>> &scc_vec) const;

public:
    //--------------------------------------------------------------------------
    // Code block: Type Aliases
    //--------------------------------------------------------------------------
    /* 权值类型由 edge_type 推出(见上面的 edge_traits);Graph 自己的 add_edge 也要用这个名字 */
    using weight_type = typename edge_traits<edge_type>::weight_type;

    //--------------------------------------------------------------------------
    // Code block: Construction & Modification
    //--------------------------------------------------------------------------
    /*
        构造一张空图（无顶点、无边、邻接表为空）。
        @returns 无
    */
    Graph();
    /*
        析构函数:清空顶点集、边集与邻接表并释放其占用的空间。
        @returns 无
    */
    ~Graph();

    /*
        判断顶点 x 是否存在于当前图中。
        @param x 待查询的顶点编号
        @returns 存在返回 true，否则返回 false
    */
    bool is_vertex_in_v(int x) const { return _v.find(x) != _v.end(); }
    /*
        尝试向图中加入编号为 x 的顶点；若该顶点已经存在，则图不发生变化。
        @param x 待加入的顶点编号，需满足 0 < x <= MAX_VERTEX_ID
        @returns 调用后的顶点总数
    */
    int add_vertex(int x);
    /*
        尝试加入一条连接 u、v 的无向边（不带权，两种图都能用）:仅当 u、v 均存在且不是自环时才生效，
        否则忽略此次调用。成功的边按加入顺序获得从 1 开始的编号，
        并在边集 _e 与邻接表 _adj 中各记录一次（一对反平行有向边）。
        注意:加权图请用下面的三参数版本,这里会把 weight 留成 0。
        @param u 第一个端点的编号
        @param v 第二个端点的编号
        @returns 无
    */
    void add_edge(int u, int v);
    /*
        尝试加入一条连接 u、v、权为 w 的无向边（仅加权图）:其余规则同上。
        无权图调用它会在编译期报错 "no matching function"。
        @param u 第一个端点的编号
        @param v 第二个端点的编号
        @param w 边的权值
        @returns 无
    */
    void add_edge(int u, int v, weight_type w) requires edge_traits<edge_type>::is_weighted;    //requires 子句让这个重载只存在于加权图上

    //--------------------------------------------------------------------------
    // Code block: Queries
    //--------------------------------------------------------------------------
    /*
        查询当前图的顶点数。
        @returns 顶点总数
    */
    int vertex_count() const { return _v.size(); };
    /*
        查询当前图的边数；重边需要分别计数。
        @returns 边总数（每条无向边在 _e 中占两项，故取其大小的一半）
    */
    int edge_count() const { return _e.size() / 2; };
    /*
        查询顶点 x 的度。
        @param x 顶点编号（调用时保证该顶点存在）
        @returns x 的度数（重边多次计数）
    */
    int degree(int x) const
    {
        assert(IS_IN_RANGE(x));
        return (int)_adj[x].size();
    }
    /*
        查询端点为 u、v 的边的重数。
        @param u 第一个端点的编号
        @param v 第二个端点的编号
        @returns 端点恰为 u、v 的边数（无向边的端点顺序不影响结果）
    */
    int edge_multiplicity(int u, int v) const
    {
        assert(IS_IN_RANGE(u));
        assert(IS_IN_RANGE(v));
        return (int)_e.count({u, v});
    }

    //--------------------------------------------------------------------------
    // Code block: Induced Subgraphs
    //--------------------------------------------------------------------------
    /*
        求由给定顶点集导出的点导出子图。
        @param vertices 导出子图包含的顶点编号列表
        @returns 一个新的 Graph 对象:顶点集为 vertices，边集为原图中两端都在 vertices 内的边
                 （不保留原始边的编号）
    */
    Graph vertex_induced_subgraph(const std::vector<int> &vertices) const;
    /*
        求由给定边集导出的边导出子图。
        @param edge_ids 导出子图包含的边编号列表
        @returns 一个新的 Graph 对象:边集为指定的这些边，顶点集为其端点的并集
                 （不保留原始边的编号）
    */
    Graph edge_induced_subgraph(const std::vector<int> &edge_ids) const;

    //--------------------------------------------------------------------------
    // Code block: Debug Output
    //--------------------------------------------------------------------------
    /*
        调试用输出:把顶点集、边集与邻接表打印到标准错误流。
        @returns 无
    */
    void print() const;

    //--------------------------------------------------------------------------
    // Code block: Connectivity
    //--------------------------------------------------------------------------
    /*
        求无向图的全部割点（Tarjan 算法）。
        @returns 割点的编号列表；无割点时返回空向量
    */
    std::vector<int> find_cut_vertex() const;
    /*
        求无向图的全部割边（桥）。
        @returns 每条割边用其中一个有向边 (u,v) 表示，组成列表；无割边时返回空向量
    */
    std::vector<std::pair<int, int>> find_cut_edge() const;
    /*
        Find strongly connected components in directed graph
        @return vector of nodes vector of a scc
    */
    std::vector<std::vector<int>> find_scc() const;
};

/*
    说明：具体图算法已拆到 graph_algorithms.h / graph_algorithms.cpp。
    graph.h 只负责图的表示与修改；不反向包含算法头文件（避免循环依赖）。
    需要使用 GraphAlgorithms 的翻译单元请自行 #include "./graph_algorithms.h"。
*/

#endif // GRAPH_H