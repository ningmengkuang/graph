# TO-DO

## 我的规划（原版，2026-12-10 保留备查）

1. 补齐算法知识 （注意课本：程龚...）
    a. 平面图判定尚未有效实现
    b. 点染色 / 边染色
    c. 最小费用流
2. 将图的存储结构与图的使用分离
    a. 稀疏图 vector 套 vector / 池化链表
    b. 稠密图 二维矩阵
    c. 流网络 反向边
3. 零开销抽象我很喜欢，但是工作量很大。
4. 项目进度堪忧，不过老师对算法全面性的要求不高。
5. DDL 1.11 挂到GitHub上（网站连接极度不稳定，小心登不上），写清README.md便于助教使用LLM自动化检查

---

## 规划诊断（2026-12-10 实测核对）

### 与代码事实对齐

| 规划条目 | 实测事实（命令可复现） | 对规划的影响 |
|---|---|---|
| 1a 平面图判定 | `g++ -std=c++20 -fsyntax-only graph_algorithms.cpp` 只有 1 条警告：`planarity_test_ht()` **缺 return**（`graph_algorithms.cpp:200`）。另有 3 处硬伤：`dfn/low/low2/buckets` 只开到 `n` 而顶点编号是 `1..n`（顶点 n 越界）、循环 `for (u = 1; u < n; ++u)` 漏掉顶点 n、`_dfs_ht` 只做了 `low/low2` 分层而**没有 HT 必需的 DFS 定向与交错判定** | 桩不是"差最后一步"，是骨架不成立；继续啃 HT 等于从零重写 |
| 1a（另一半事实） | `theory_demo/planarity/planarity.cpp` 里的 `LeftRightPlanarity`（你自己 12.02–12.03 写的 demo，同目录还有你的 `pq_tree.md` 论文解读、`pq_tree.h`、`pc_tree.h`；文件 373 行）实测 **8/8 命中**：Petersen / K5 / K3,3 / K5−e / K3,3−e / K6 判 NO；C5 / W6 / 3×3 网格判 YES | **1a 的真实工作量是"把你自己 demo 里已经写对的实现搬进库"，约 1~2 天；**不涉及任何他人代码**（见「学术诚信与出处」） |
| 2c 流网络反向边 | `graph.cpp:351` 已有 `class flow_graph`：Dinic + 反向边（`p^1`）+ 当前弧 + 分层图，注释写"暂时不封装"；但**非模板、int 容量、`add_edge` 私有、无费用字段** | 2c 是"把已有东西收进类"，不是从零写；最小费用流（1c）在这上面加一维即可 |
| 1b 染色 | 库内无任何染色实现；`theory_demo/edge_coloring/` 是你自己写的 Python 版 + 5 个 fuzz/check 脚本 | 1b 是纯新增（C++ 侧从零写），对拍可直接复用你自己脚本的骨架 |
| 2 存储与使用分离 | 顶点编号是 `1..MAX_VERTEX_ID(2e5+3)` 的**稀疏编号**，`_adj` 按最大编号扩容；`edge_count()` 恒为 `_e.size()/2`；`degree()` 恒为 `_adj[x].size()` | 2b"稠密矩阵"**不能直接套现有编号体系**（2e5² 不可行），必须先做压缩重编号；有向图会同时破坏 `edge_count`/`degree` 语义 |
| 2/3 的模板现状 | 显式实例化只有 `unweighted_edge_type` 与 `weighted_edge_type<long long>`；`tools/*_verify/*.cpp` 只能靠 `#include "../../graph.cpp"` 才能用 int/double | 每加一种权类型要改 2 处；这是"零开销抽象"真正的成本来源，优先级应高于抽象本身 |
| 4 进度 | 库本体约 1100 行（graph/graph_algorithms 各 h+cpp）；**7 类算法 9 个入口**已实现（割点、割边、SCC、二分图、欧拉迹、Dijkstra×2、Prim×2），其中只有 SSSP / MST 有 verifier；学期作业已做到第 16 周 | 不是"从零赶工"，是"收敛 + 补 5~6 个点"的量级，但**验证覆盖远落后于实现** |
| 5 交付 | **`proj/.git` 不存在**（根目录也不是仓库），`g++ 14.2` 可用、`cl` 不在 PATH；AGENT.md 记录 GitHub 地址与"theory_demo 不上传" | DDL 项起点是 0，且是唯一"零技术风险、今天就能完成"的项 → 必须排第一 |
| 构建/测试基础设施 | 无 CMake / 无构建脚本 / 无统一测试入口；`graph.cpp` 内部 `#define OFFLINE_TEST`、`#define NDEBUG`（宏写在源文件里，测试永远拿不到带断言的版本）；两个 .cpp 的自测 `main` 都是空的 | 每个新算法都要手抄一套 main → 边际成本高，先补基础设施 |

### 四个结构性问题

1. **覆盖错位**：规划是"按 OI 经验补缺口"，但批改锚点是课本《图论与算法（程龚）》**10 章**。规划里的 1a/1b/1c 只对应第 10、9、7 章的各一节；而**第 4 章（块与连通度）、第 5 章（匹配）、第 6.3/6.4（赋权欧拉/赋权哈密顿）、第 8 章（独立、覆盖、支配）**是整章内容，规划里一个字都没有。
2. **顺序倒置**：第 2 项是第 1 项的**前置**（没有有向建图入口，`find_scc` 无法验证，第 7 章整章无从落地），但 2a/2b 一起做会变成重构黑洞。正确切法是"最小切口"：只做**有向入口 + 模板定义头文件化 + 压缩重编号**三件事，rest 全部砍掉。
3. **3 号的性价比**：零开销抽象在 32 天里回不了本，而且它的真正收益（换 backend、换算法复用）要等 2 完成才出现。降级为 2 天时间盒实验，做不出来就回退。
4. **5 号的位置错了**：网络不稳 + 从零建仓 + 唯一硬 DDL，把它放在最后等于把最大不确定性留在最后一天。

---

## 课程坐标：课本 10 章 × 现状 × 该做什么

> 把"补齐算法知识"重新定义为**"覆盖课本 10 章的算法小节"**，而不是"补 OI 题库"。
> 状态列沿用第 13 节口径；"动作"列是本轮规划真正要排期的东西。

| 章 | 节 | 课本内容 | 现状 | 动作（优先级） |
|---|---|---|---|---|
| 1 图的基本概念 | 1.2 图的表示 | 邻接表 / 邻接矩阵 / 关联矩阵 | ✅ 邻接表（稀疏编号） | 补 §1.2 表示对照文档；加压缩重编号工具（2b 的前置）**P1** |
| 2 连通和遍历 | 2.1 DFS / 2.2 割点割边 / 2.3 BFS 距离 | DFS、割点割边、BFS 分层 | ✅ 割点、割边（内嵌 DFS，无独立入口）；⬜ BFS | `bfs_distance()` / `dfs_order()` 公开入口 **P1** |
| 3 圈和遍历 | 3.1 圈和树 / 3.2 二分图 / 3.3 欧拉 / 3.4 哈密顿 | 生成树、二分图、欧拉图、哈密顿 | ✅ 二分图、欧拉迹；⬜ 生成森林、哈密顿 | 生成森林；哈密顿只做状压小 n 并明确标注 NP-hard **P3** |
| 4 连通度 | 4.1 块 / 4.2 割集与连通度 | 点双/块、κ、λ、Menger | 🚧 `blocks()` 桩（返回空）；⬜ κ/λ | **`blocks()` 真实现**（圆方树前置）**P1**；κ/λ 走最大流 **P3** |
| 5 匹配 | 5.1 最大匹配 / 5.2 完美匹配 | 匈牙利、增广路、带花树、完美匹配判定 | ⬜（旧代码在 `D:\code\dataStructure`，`theory_demo/matching/` 有 HK.py） | 匈牙利 + HK + 带花树 **P1**；König 输出最小点覆盖 **P1** |
| 6 赋权图 | 6.1 距离 / 6.2 MST / 6.3 赋权欧拉 / 6.4 赋权哈密顿 | Dijkstra、Prim/Kruskal、**中国邮递员**、TSP | ✅ Dijkstra ×2、Prim ×2；⬜ Kruskal；⬜ 6.3；⬜ 6.4 | **Kruskal** + **中国邮递员（建在已完成的欧拉迹上，性价比最高）** **P1**；TSP 2-近似 **P3** |
| 7 有向图 | 7.2 表示 / 7.3 强连通 / 7.4 有向距离 / 7.5 流网络与最大流 | 有向表示、SCC、有向最短路、最大流 | ✅ `find_scc`（但**建不出有向图**）；🚧 `flow_graph` 未封装 | **有向建图入口**（解锁整章）**P0**；`max_flow()` 封装 **P2** |
| 8 独立、覆盖、支配 | 8.1 边 / 8.2 顶点 | 匹配=边独立、点覆盖、König、支配集 | ⬜ | König 归约（最大匹配→最小点覆盖）**P2**；支配集贪心近似 **P3**；小 n 精确独立集/团 **P3** |
| 9 染色 | 9.1 边染色 / 9.2 顶点染色 | Vizing Δ+1、贪心、色数 | ⬜（demo 有 Python 版） | 见下文任务卡 1b **P1** |
| 10 平面 | 10.1 可平面图 / 10.2 面的染色 | 平面性判定、欧拉公式、对偶 | 🚧 桩 | 见下文任务卡 1a **P0（风险项，最先消除）** |

---

## 路线图（2026-12-10 → 2027-01-11，剩 32 天）

> 假设 DDL = 2027-01-11（周一）。若实际不是这天，保持里程碑的**相对顺序**即可，日期按比例缩放。
> 每个里程碑都以**周日**为检查点：12/13、12/20、12/27、1/3、1/10。

| 里程碑 | 日期 | 主题 | 交付物 | 超期即触发的"砍掉线" |
|---|---|---|---|---|
| **M0** | 12.10–12.13 | 交付骨架 | git 仓库 + `.gitignore` + 一条命令跑全部测试 + README 骨架 + **首次 push 成功** | 无（不可砍，这是唯一硬 DDL 相关项） |
| **M1** | 12.14–12.20 | 表示收敛 + 平面性 spike | 有向建图入口；模板定义头文件化；压缩重编号；**把自制 LR 判定搬进库并 1000 例对拍**（独立头文件，不依赖 Graph 改动） | 若 12.20 仍有配对不上：平面性退化为"LR 已搬入 + 文档写明限制" |
| **M2** | 12.21–12.27 | 遍历与赋权图 | BFS/0-1 BFS、Kruskal、中国邮递员、`blocks()`、Bellman-Ford、Floyd | 砍 Floyd / Bellman-Ford（文档里改为"n 次 `sssp` 即全源"的说明，不实现） |
| **M3** | 12.28–1.3 | 网络流 | `flow_network` 封装（最大流）+ **最小费用流（SSP+势能）** + 最小割 | 砍最小割树、上下界可行流 |
| **M4** | 1.4–1.7 | 匹配、覆盖、染色 | 匈牙利、HK、König 点覆盖、顶点染色（贪心+DSATUR+小 n 精确）、边染色 Vizing | 砍带花树、支配集、精确边色数 |
| **M5** | 1.8–1.11 | 冻结与文档 | README 定稿（面向 LLM 检查）、状态表与代码一致、`tag v1.0`、终推 | 无：1.4 起只修 bug，不加算法 |

### M0 细则（今天就能做完的 3 件事）

1. **建仓**：在 `proj/` 下 `git init`。`.gitignore` 至少包含
   `theory_demo/`、`refs/`、`*.pdf`、`__pycache__/`、`.venv/`、`*.exe`、`*.o`、`*.obj`、`build/`
   —— `AGENT.md` 已明确 `theory_demo` 不上传，`refs/` 里是 BGL/LEMON 第三方源码，也不该进仓库。
2. **push 一次**：用现成的 `一键修复GitHub.cmd` / `_fix-github-hosts.ps1` 先解决网络，**推空仓库验证凭据与网络**。此后每个里程碑结束都 push，别攒到 1.11。备份兜底：`git bundle create backup.bundle --all`。
3. **一条测试命令**：`test_all.ps1`（已建，见下方完成记录）。约定：**退出码 0 = 全绿**，README 里只写这一条命令（LLM 检查器最先看的就是它）。

### M0 完成记录（2026-12-10）

- ✅ `git init -b main`（分支 `main`），`.gitignore` 已排除 `theory_demo/`、`refs/`、`*.pdf`、`*.docx`、`*.png`、`*.jpeg`、`build/`、`*.exe`、`*.o`、`__pycache__/`、`.venv/`、`.vscode/`。
- ✅ 已 `git add -A`：**35 个文件**入库，`theory_demo/` 与 `refs/` 一个都没进去（待本人确认后再 `git commit`）。
- ✅ `test_all.ps1`：一条命令编译并运行 `tools/sssp_verify`、`tools/mst_verify`，实测 **18 s**、`checks=13482 + 917, failures=0`、退出码 0。
- ✅ `README.md` 骨架：构建/测试命令、文件表、**接口表（含状态与课本章节）**、已知限制、出处声明（自研 / 按论文实现 / 参考实现改写三类）。
- ✅ 提交并推送：`1af6ead` → `origin/main`（https://github.com/ningmengkuang/graph）。**远端原本只有 4 个文件**（`README.md`、`graph.cpp`、`graph.h`、顶层 `Code Style Standard.md`）共 6 个提交，故按"本地提交叠在远端历史之上"处理（线性历史）；顶层 `Code Style Standard.md` 以重命名方式移入 `doc/`。
- ✅ 隐私处置（2026-12-11）：首次提交时作者邮箱误用学校邮箱（含学号），且该邮箱在此前 6 个网页提交里已公开。已对 `graph`（8 个提交）与 `DLCO-verilog`（2 个提交）重写 author/committer 为 `242534822+ningmengkuang@users.noreply.github.com`（保留原始日期），本地与全局 `user.email` 一并改掉，旧对象已 `reflog expire` + `gc --prune=now` 清除；两个仓库均强推。**因此上一条的 SHA 已变**：`f683d08`→`1af6ead`，`5d4ffe6`→`a991a04`。2026-12-11 之前的历史公开期无法回收（第三方归档如 GH Archive 可能留有记录）。
- ✅ 隐私核对：远端 40 个文件里 `theory_demo/`、`refs/`、`*.pdf`、`*.docx`、`__pycache__/`、`.venv/`、`build/` 均为 0 个。

> M0 结论：**一条命令（`powershell -ExecutionPolicy Bypass -File test_all.ps1`）18 s 内跑完 14399 项检查、退出码 0，且首次 push 已通** —— DDL 相关的最大不确定性已经消除。下一步进入 M1（有向建图入口 + 模板头文件化 + 自研 LR 判定搬进库）。

> 顺带清理（M1 内完成，不改行为）：把 `graph.cpp` 里的 `#define OFFLINE_TEST` / `#define NDEBUG` 移到构建脚本的编译选项，否则测试永远跑在 `NDEBUG` 下、断言全失效；`planarity_test_ht()` 的 `-Wreturn-type` 警告必须清零（`Code Style Standard.md` 的 `-Wall -Wextra` 基线要求"不引入新警告"）。

---

## 五条规划的任务卡

### 1a 平面图判定 —— 决策：放弃手写 HT，复用你自己已经写对的 LR

- **决策依据**：`theory_demo/planarity/planarity.cpp` 的 `LeftRightPlanarity` 是你自己 12.02–12.03 的 demo（同目录有你的 `pq_tree.md` 论文解读与 `pq_tree.h` / `pc_tree.h` / `pc_test.cpp` 演化轨迹），实测 8 个 canonical 例子全对，代码 373 行；而 `_dfs_ht` 只有 `low/low2` 分层、缺定向与交错判定，继续补等于重写。LR 与 HT 同为 O(n+m)，LR 实现短得多。
- **性质**：这是**自研代码在库内的重构与复用**（demo → 库），不是引入第三方实现。
- **步骤**
  1. 抽出 `planarity_lr.h`：把 demo 里 `LeftRightPlanarity` 从匿名 namespace 移到 `graph::detail`（自研代码平移，不是外部代码），对外只留 `bool is_planar(int n, const vector<pair<int,int>>& edges)` —— **不依赖 `Graph`**，便于单测与对拍。
  2. 接到类上：`GraphAlgorithms::planarity_test()` 负责（i）压缩重编号（顶点是稀疏 `1..2e5` 编号，LR 需要 `0..n-1` 连续）；（ii）自环忽略、重边去重（平面性只看简单图）；（iii）按连通分量分别判定。
  3. 删掉 `planarity_test_ht()` / `_dfs_ht()` / `min2_in4()`（HT 版留档到 `theory_demo/planarity/`，不进库）。
  4. 验收：canonical 8 例回归 + 随机小图 **1000 例对拍 `networkx.check_planarity`**（本机已装 networkx 3.5）；非平面样例用 K5 / K3,3 的**细分（subdivision）**生成，避免"随机图几乎都平面"的假绿。
- **明确不做**：Kuratowski 子图输出、平面嵌入与对偶图（第 10.2 面的染色也不做，除非 1.8 后有余量）。

### 1b 点染色 / 边染色 —— 两块分开做，别混成一个"染色"

- **顶点染色**：`bipartite_coloring()`（把已有 `is_bipartite()` 改造成**输出染色向量**）→ `greedy_coloring(order)`（自然序 + DSATUR 两版）→ `chromatic_number_exact()`（n≤25，分支限界）。文档必须写明返回的是"贪心上界"还是"精确值"，这是第 9.2.1 节的理论口径。
- **边染色**：`edge_coloring()` 目标落在 Vizing 区间 `Δ ≤ χ' ≤ Δ+1`（简单图），实现用"补成二分图 + 交错路重着色"或贪心 + 局部改进；`chromatic_index_exact()` 只做小 n。
- **验收**：`Δ ≤ 用色数 ≤ Δ+1` 不变式 fuzz（任意简单图必须满足）；顶点染色对拍小 n 暴力最优值；边染色小 n 对拍暴力。`theory_demo/edge_coloring/` 的 Python 版与 `_fuzz_*.py` **是你自己写的脚本**，可直接复用其骨架当对拍 oracle（复用自研脚本，也不是外部代码）。

### 1c 最小费用流 —— 在 `flow_graph` 上长一维，不要重写

- 把 `graph.cpp:351` 的 `flow_graph` 提成 `flow_network`（单独 h/cpp 或放进 `graph_algorithms` 体系，二选一后写进文档）：残量边结构 `{cap, cost, to, next}` + `^1` 反向边 + 当前弧，公开 `add_edge(u, v, cap, cost)`、`max_flow(s, t)`、`min_cost_max_flow(s, t)`、`min_cost_flow(s, t, need)`。
- 算法：SSP + 势能（首轮用 Bellman-Ford/SPFA 初始化势，之后 Dijkstra）；**存在负费用边但无法保证无负环时直接 `assert`/返回失败**，不要悄悄给错答案。复杂度写成 `O(F·m log n)`（F 为流量）—— 现在的 TO-DO 表里 `O(F·VE)` 是 SPFA 版口径，改实现就要改口径。
- 顺带把第 7.5 章的入口补上：`GraphAlgorithms::max_flow(s, t)`（残量图 + Dinic 一行封装），否则最大流这一章在库里的"接口"仍然是空的。
- 验收：`networkx.max_flow_min_cost` / `network_simplex` 对拍 500 例小图；负费用 + 负环用例必须给出明确失败。

### 2 存储与使用分离 —— 只做最小切口，不做 backend 抽象

- **2a 有向入口（P0，解锁第 7 章）**：需要你拍板的一个决策点：
  - 方案 A（推荐）：`Graph<edge_type, graph_kind>`，`graph_kind` 为编译期枚举（`kUndirected / kDirected`）。零运行期开销，符合 3 号的取向；代价是类型签名传播、所有实例化行要同步。
  - 方案 B：新增独立类 `Digraph`，与 `Graph` 共用 `edge_type` / `edge_traits`。改动面小、无模板传播，但算法要写两份或抽公共基类。
  - **无论选哪个，语义修正清单必须同步**：`edge_count()` 对无向图是 `_e.size()/2`，有向图不能除 2；`degree()` 无向是邻接表长度，有向要拆 `out_degree` / `in_degree`；`edge_multiplicity` 方向敏感；`find_cut_vertex` / `find_cut_edge` / `is_bipartite` / `euler_trail` 只对无向图有定义 → 用 `requires` 或 `static_assert` **编译期拒绝**，别悄悄给错答案。
- **模板定义头文件化（P0）**：把定义搬进 `graph.tpp` / `graph_algorithms.tpp` 并由头文件包含，保留 `extern template` + 每个类型一次的显式实例化。收益：`tools/*_verify` 不再需要 `#include "../../graph.cpp"`，int/double 等权类型自动可用。验收：两个 verifier 改成普通链接编译通过。
- **2b 稠密矩阵（P2，降级）**：不做成 backend 抽象。加一个 `adjacency_matrix` 视图 + 一个 `sssp_dense()`（O(n²)，配 `Code Style` 的稠密图语义），用同一组 verifier 验证"接口够不够用"。**前置是 M1 的压缩重编号**（稀疏 `1..2e5` 编号放不进矩阵）。
- **2c 流网络**：即 1c，残量边本来就是"反向边"。
- **明确不做**：池化链表（除非 GAPBS 风格基准显示 `vector<vector>` 真是瓶颈）、BGL 式 property map/visitor 全套。

### 3 零开销抽象 —— 设限额，做不出来就回退

- **允许**：`edge_traits`（已有）、`graph_traits<G>`（顶点/边/权类型与遍历方式）、一个 `graph_concept`、`static_assert` 的可读报错。
- **禁止**：虚函数、运行期多态、为抽象而改存储布局。
- **时间盒 2 天**（放在 M1 之后）：产出是"把 BFS / Dijkstra / Kruskal 写成自由函数模板，`GraphAlgorithms` 退化成薄壳转发"，并用编译产物大小与运行期基准证明"零开销"。2 天没写顺 → 回退成成员函数，只在文档里记录取舍。

### 5 交付与 README —— 面向"LLM 自动检查"来写

- **README 必须机器可判定**（助教用 LLM 检查，要素缺一项就等于没写）：
  1. 一句话定位 + 环境（`g++ 14.2`，`-std=c++20`）；
  2. **一条**构建/测试命令（退出码 0 = 全绿）；
  3. 文件清单：每文件一句话职责；
  4. **接口表**：算法 / 签名 / 输入约束 / 复杂度 / 状态（✅🚧⬜）/ **对应课本章节与节号**；
  5. 已知限制（递归 Tarjan 有栈溢出风险、顶点编号稀疏、权类型需显式实例化、未支持负权/负环）；
  6. 3 个最小可运行样例（最短路、MST、平面性）；
  7. 引用与许可：**出处总声明**（自研 / 按论文实现 / 参考实现改写三类分列）；BGL、LEMON 等只读参考未复制代码；`refs/` 不进仓库（见「学术诚信与出处」）；
  8. 目录约定（`theory_demo/` 不上传）。
- **状态口径唯一化**：README 只列"已实现"，TO-DO 第 13 节保留全量清单与缺口；两边不一致时以第 13 节为准并当场改 README —— 或者把生成关系反过来（README 由第 13 节的表复制生成）。**不要维护两份手工表格**。
- 第 13 节的"状态口径（2026-11-05 起）：只统计 `graph.h` + `graph.cpp`"已过期（算法早就迁到 `graph_algorithms.*`）→ 改成 `graph.h` / `graph.cpp` / `graph_algorithms.h` / `graph_algorithms.cpp` 四个文件。

---

## 学术诚信与出处（Provenance）

> 回答一个必须写清楚的问题：**哪些代码是我写的，哪些是"按公开算法实现"，哪些参考了别人的实现。**
> 先给结论：本路线图**不包含任何"把第三方代码搬进库"的动作**。

### 事实

- 1a 要复用的 `theory_demo/planarity/planarity.cpp`（2026-12-02~03）在**你自己的 `theory_demo/` 里**，同目录有你的 `pq_tree.md`（Booth–Lueker 1976 论文解读，32 处直接引论文图号/引理）、`pq_tree.h`、`pc_tree.h`、`pq_test.cpp`、`pc_test.cpp` —— 从 PQ 树到 PC 树再到 LR 判定的完整演化轨迹。**"搬进库"= 把自己 demo 里的代码重构成库接口**，属于正常重构。
- 1c 要收进类的 `flow_graph` 写在 `graph.cpp:351`，是你自己的代码；1b 拿来对拍的 `theory_demo/edge_coloring/*.py` 也是你自己的脚本。
- 规划里出现的**第三方项目**（BGL、LEMON、cp-algorithms、KACTL、EAPS、OGDF… 见第 15 节）一律**只读参考**：看接口怎么设计、算法怎么讲，**不复制代码**；GPL/AGPL（igraph、OGDF）连改写都不做（第 15.5 节"许可红线"）。

### 三条纪律

1. **算法是公开知识，代码不是。** 按 Brandes 的 LR 判定、Dinic、Vizing、Booth–Lueker 的 PQ 树写出自己的实现，不算抄袭；把别人写好的代码文本贴进来而不标注，才是问题。
2. **每个文件头写一行 `来源：`**（加在现有文件说明块里）：
   - `来源：自研`；
   - `来源：按 <论文/教材> §x.y 实现`；
   - `来源：参考 <项目/链接>（<许可>）改写` —— 必须同时写清改了哪里，且只允许 MIT / BSD / Apache / CC0 / BSL 这类宽松许可。
   `planarity_lr.h`、`flow_network.*`、`edge_coloring.*`、`graph.tpp` / `graph_algorithms.tpp` 这几个新文件**先写这一行再写代码**。
3. **README 做一次总声明**：按三类列出（自研 / 按论文实现 / 参考实现改写），并写明 `theory_demo/`、`refs/` 不上传（`AGENT.md` 已有约定）。LLM 检查器读到这份声明，反而比"什么都没说"更容易判定为规范。

### 如果某段 demo 代码当初参考过别人的实现

也不影响规划，只需**把出处补上**（文件头 + README 声明同步）。会被判为不端的只有一种情况——**拿别人的代码当自己的、且不留痕迹**；而 `theory_demo/` 里有完整论文解读笔记 + 逐步演化的中间版本（`pq_tree` → `pc_tree` → `planarity`），这本身就是"自己走了一遍"的最好证据，建议**保留但不提交**。

---

## 范围冻结：必须 / 应该 / 可以砍

- **必须（不做完就别提 DDL 达标）**：M0 全部、有向建图入口、模板头文件化、`blocks()`、Kruskal、平面性（LR）、顶点染色、最小费用流、README 接口表。
- **应该（有余量就做）**：BFS/0-1 BFS、Bellman-Ford、Floyd、匈牙利 + HK、König 点覆盖、边染色（Vizing）、中国邮递员、`max_flow()` 封装、稠密矩阵视图。
- **砍掉（本轮不做，文档里写明"不在课本 10 章范围内"或"时间不足"）**：带花树、HLPP、最小割树、上下界可行流、HLD / LCT / 点分治 / 树分块、k 短路、支配树、TSP 近似、面染色、GPU 并行化、性能基准对照 GAPBS（**性能线整条推后**：没有稳定基线与可复现输入之前，计时数据没有可比性，这一点第 15.5 节已写过）。

---

## 风险表

| 风险 | 触发信号 | 应对 |
|---|---|---|
| 平面性继续超期（最大技术风险） | 12.20 对拍仍有差异 | 当场降级为"自制 LR 已搬入 + 限制写进文档"，**不要回去啃 HT** |
| 第 2 项变成重构黑洞 | M1 超过 6 天 | 只保留"有向入口 + tpp 化"，2b 与 3 整条砍 |
| 网络不可用导致 DDL 违约 | `git push` 连续失败 | 每个里程碑就 push；`git bundle` 本地备份；1.9 冻结内容 |
| 模板实例化膨胀、编译变慢 | 单 TU 编译 > 30s | 回到"显式实例化 + `extern template`"，算法定义不进头文件 |
| 学期末作业/考试挤占 | 第 16/17 周 | 里程碑只排到 M4，M5 已留 4 天缓冲；宁可砍"应该"项 |
| 两套状态表打架 | README 与第 13 节不一致 | 只保留一个来源，另一个复制生成 |

---

## 完成判据（每个算法都要过这五条）

1. 头文件里有注释：参数、返回值、**复杂度**、**限制**（`Code Style Standard.md` 的 doxygen 口径）。
2. 文件说明块里有 `来源：自研 / 按 <论文> §x.y 实现 / 参考 <链接>（<许可>）改写` 一行。
3. 有一条能跑的 verifier 命令，且被 `test_all.sh` 覆盖（退出码 0）。
4. 边界用例齐：`n = 0/1`、自环、重边、不连通、负权/负环（该拒绝的要拒绝）。
5. 第 13 节的状态表与 README 接口表同步更新。

> 一句话结论：**"7 类算法都验证过 + 一张诚实的复杂度/状态表"**，比 20 个半成品更容易过 LLM 自动检查；所以本轮的重心从"加算法"移到"先把已验证的部分交付出去，再按课本章节补 5~6 个点"。

## 最近更新（2026-12-10）

- 重写「我的规划」为可执行的路线图：诊断 + 课本 10 章坐标表 + M0~M5 里程碑 + 任务卡 + 风险表 + 完成判据。
- 实测核对：`graph.cpp` / `graph_algorithms.cpp` 在 `g++ 14.2 -std=c++20` 下可编译；`planarity_test_ht()` 缺 `return`（`-Wreturn-type`），且索引只到 `n`、`_dfs_ht` 缺定向与交错判定。
- 实测核对：`theory_demo/planarity/planarity.cpp` 的 `LeftRightPlanarity`（本人 12.02–12.03 的 demo）在 8 个 canonical 例子上全对（K5 / K3,3 / Petersen / K6 / K5−e / K3,3−e 判 NO，C5 / W6 / 3×3 网格判 YES）⇒ 1a 改为把这份自制实现搬进库，不再手写 HT。
- 新增「学术诚信与出处」一节：明确 1a/1b/1c 复用的都是自己 `theory_demo/` 与 `graph.cpp` 里的自研代码；第三方项目只读参考；每个文件头加 `来源：` 一行，README 做三类出处总声明。
- 发现 `graph.cpp:351` 已有未封装的 `flow_graph`（Dinic + 反向边 + 当前弧）⇒ 1c 是"收进类 + 加费用维"。
- 发现 `proj/` 下无 `.git`、无构建脚本、无统一测试入口 ⇒ M0 排到最前。
- 状态口径改为四个源文件；性能基准与 GPU 线推后。

## 最近更新（2026-12-09）

- 图表示已泛型化：`edge_type` 可区分 `unweighted_edge_type` 与 `weighted_edge_type<W>`。
- 已补齐加权建图入口 `add_edge(u, v, w)`；~~显式实例化覆盖 `int` 权值和 `long long` 权值~~（2026-12-10 核对：实际只实例化了 `unweighted_edge_type` 与 `weighted_edge_type<long long>`，没有 `int`）。
- 已实现最短路：二叉堆版 `sssp()`、斐波那契堆版 `sssp_fib_heap()`。
- 已实现最小生成树：二叉堆版 `minimum_spanning_tree()`、斐波那契堆版 `mst_fib_heap()`。
- 相应实现已拆到 `graph_algorithms.cpp`；`graph.cpp` 与 `graph_algorithms.cpp` 使用显式模板实例化配套。

## 当前优先级（2026-12-10 起由上面的「路线图」取代）

> 原五条优先级保留在此备查。变化：性能基准与 GPU 并行化**整条推后**（没有稳定基线与可复现输入之前，自研计时数据没有可比性，见第 15.5 节）；
> 有向建图入口升为 P0（解锁课本章 7）；"核查注释/接口一致性"降为每个算法的完成判据，不再单列。

1. ~~核查注释、接口和实现一致性~~ → 变成「完成判据」第 1、4 条。
2. 补强图表示：有向建图入口（**升为 P0**）、边权增删、异常与自环边界。
3. 最小化并收敛图类模板，补齐 `GraphAlgorithms` 的有意义公共接口。
4. ~~性能基准~~ → 推后到 DDL 之后。
5. ~~GPU 并行化~~ → 推后到基础图表示稳定之后（本轮不做）。

## 用途说明

> 用途：`proj/` 图论算法库的**总览 + 路线图**。
> 三条线：① 图算法怎么分类（维度）② 每类的代表算法与举例 ③ 库内实现状态。
> 状态标记：✅ 已实现　🚧 桩 / 半成品　⬜ 待实现
> **状态口径（2026-11-05 起）**：只统计课程项目本体 `proj/graph.h` + `proj/graph.cpp`。
> `SSSP.cpp` / `johnson.cpp` / `P3386.cpp` / `matching/` 等属外部素材或未整合的单文件旧版，
> 一律记 ⬜，不计入项目进度。
> 说明：下文"举例"只给**问题场景 / 模板题名**，不写题号；题号属引用，需核对原文后再填，
> 免得凭记忆写错（见 `验证规则`）。

---

## 0. 分类的两个正交维度

### 维度 A —— 从"图本身的性质"切（决定**哪些算法能用**）

| 性质 | 取值 | 对算法的约束 |
|---|---|---|
| 方向 | 无向 / 有向 | 有向才有 SCC、拓扑序、DAG DP；无向没有"强"连通 |
| 权 | 无权 / 非负权 / 可负无负环 / 有负环 | 决定 BFS、Dijkstra、Bellman-Ford 谁可用 |
| 结构 | 一般图 / 树 / DAG / 二分图 / 平面图 / 弦图 / 区间图 | 特殊结构常有线性或多项式专用算法 |
| 重边自环 | 简单图 / 多重图 | 影响建图（`multimap` 存边）与配对方式 |
| 稠密程度 | 稀疏 (E≈V) / 稠密 (E≈V²) | 堆优 O(E log V) vs 矩阵 O(V²) |
| 静态 / 动态 | 静态 / 加边 / 删边 | 动态连通性自成一类（LCT 等） |
| 连通性 | 连通 / 多分量 / 不连通 | 通常先缩点或分解分量 |

### 维度 B —— 从"要解决的问题"切（决定**用哪个算法**）

下面第 1~11 节按这个维度展开。每个算法给：代表算法 → 举例 → 复杂度 → 库内状态。

---

## 1. 遍历与搜索

| 算法 | 举例 | 复杂度 | 状态 |
|---|---|---|---|
| DFS / BFS | 泛洪、层级图、连通块计数 | O(V+E) | ⬜ |
| 拓扑排序（Kahn / DFS） | 任务依赖排序、DAG 上 DP 的前置 | O(V+E) | ⬜ |
| 欧拉路 / 欧拉回路（Hierholzer） | 一笔画、邮递员问题 | O(V+E) | ✅ `GraphAlgorithms::euler_trail()`（递归版） |
| 哈密顿路 / 回路 | TSP、旅行路线 | NP-hard（小 n 状压 DP O(2ⁿn²)） | ⬜ |

## 2. 连通性

| 算法 | 举例 | 复杂度 | 状态 |
|---|---|---|---|
| 割点 / 桥（Tarjan） | 网络单点故障、必经点 | O(V+E) | ✅ `find_cut_vertex()` / `find_cut_edge()` |
| 点双 / 边双连通分量 | 圆方树前置 | O(V+E) | 🚧 `get_block()` 桩（无定义、无调用） |
| 强连通分量（Tarjan / Kosaraju） | 缩点成 DAG 再做 DP | O(V+E) | ✅ `find_scc()`（但缺有向建图入口，见第 13 节） |
| 2-SAT | 布尔约束可满足性（"选 A 或选 B"） | O(V+E) | ⬜ |
| 动态连通性 | 离线加边（并查集）/ 加删边（LCT） | 近 O(1) / O(log V) | ⬜ |

## 3. 最小生成树 / 树形图

| 算法 | 举例 | 复杂度 | 状态 |
|---|---|---|---|
| Kruskal（+并查集） | 稀疏图 MST、按边排序的贪心 | O(E log E) | ⬜ |
| Prim（堆优 / 朴素） | 稠密图 MST | O(E log V) / O(V²) | ✅ `GraphAlgorithms::minimum_spanning_tree()`（二叉堆版）；✅ `mst_fib_heap()`（斐波那契堆版） |
| Boruvka | 并行友好、特殊结构 MST | O(E log V) | ⬜ |
| 次小生成树 / 瓶颈生成树 | Kruskal 重构树 | O(E log E) | ⬜ |
| 最小树形图（朱刘 / Edmonds） | **有向**图的最小生成树 | O(VE) | ⬜ |

## 4. 最短路径

| 算法 | 举例 | 复杂度 | 状态 |
|---|---|---|---|
| BFS | 无权图单源最短路 | O(V+E) | ⬜ |
| 0-1 BFS（双端队列） | 边权只有 0/1 | O(V+E) | ⬜ |
| Dijkstra（堆 / 斐波那契堆） | 非负权单源（标准版模板题） | 二叉堆 O(m log m)；斐波那契堆 O(m+n log n) 摊还 | ✅ `GraphAlgorithms::sssp()`；✅ `sssp_fib_heap()`。仅带权图使用；需加权建图入口已补齐，负权和负环仍不支持。 |
| Bellman-Ford | 可负权、判负环 | O(VE) | ⬜ |
| SPFA | 负权 + 差分约束 | O(VE) 最坏 | ⬜ |
| Floyd-Warshall | 全源最短路、传递闭包 | O(V³) | ⬜ |
| Johnson | 稀疏图全源、可负权 | O(VE + V² log V) | ⬜（`johnson.cpp` 同上，未整合） |
| k 短路（A* / Eppstein） | 次短路、第 k 短 | 依赖 A* 启发式 | ⬜ |
| 差分约束 | 不等式组 Max/Min 解 | 归约到 SPFA | ⬜ |

## 5. 匹配

| 算法 | 举例 | 复杂度 | 状态 |
|---|---|---|---|
| 二分图判定（染色） | 冲突检测 | O(V+E) | ✅ `GraphAlgorithms::is_bipartite()` |
| 匈牙利 / Kuhn | 二分图最大匹配（模板题） | O(VE) | ⬜（`P3386.cpp` 是 OJ 单文件版，未整合） |
| Hopcroft-Karp | 大规模二分图最大匹配 | O(E√V) | ⬜ |
| KM / 匈牙利算法（带权） | 二分图最大权完美匹配 | O(V³) | ⬜ |
| 一般图最大匹配（带花树 Blossom） | 一般图匹配 | O(V³) | ⬜（`matching/Edmonds_plain.cpp`、`ep.cpp` 是本人实现，未整合） |
| 稳定婚姻（Gale-Shapley） | 稳定配对 | O(V²) | ⬜ |

## 6. 网络流

| 算法 | 举例 | 复杂度 | 状态 |
|---|---|---|---|
| 最大流：EK | 入门、小规模 | O(VE²) | ⬜ `netflow/` |
| 最大流：Dinic / ISAP | 通用模板（单位容量更快） | O(V²E) | ⬜ |
| 最大流：HLPP | 大规模稠密 | O(V²√E) | ⬜ |
| 最小割 | 二分图最小点覆盖、最大权闭合子图 | 同最大流 | ⬜ |
| 最小费用最大流（MCMF） | 带代价运输 | O(F·VE) | ⬜ |
| 上下界 / 可行流 | 带流量下界的约束 | 归约 | ⬜ |
| 最小割树（Gomory-Hu） | 全图两两点对最小割 | O(V) 次最大流 | ⬜ |

## 7. 树上的结构与算法

| 算法 | 举例 | 复杂度 | 状态 |
|---|---|---|---|
| LCA（倍增 / Tarjan / 欧拉序+RMQ） | 树上距离、路径交 | O((V+Q) log V) 或 O(1) | ⬜ |
| 树链剖分（HLD） | 路径 / 子树修改与查询 | O(log² V) 每次 | ⬜ |
| 树上差分 | 路径加、最后单点求和 | O((V+Q) log V) | ⬜ |
| 点分治 | 树上计数型路径问题 | O(V log V) | ⬜ |
| 虚树 / dsu on tree | 关键点集合、子树统计 | 视具体 | ⬜ |
| 树形 DP | 树上背包、最大独立集 | O(V·) 视状态 | ⬜ |
| 基环树 | 树 + 一条多余边 | 环上 DP | ⬜ |

## 8. 覆盖 / 独立集 / 染色 / 团

| 问题 | 举例 | 复杂度 / 定理 | 状态 |
|---|---|---|---|
| 最大独立集（一般图） | 无冲突点集 | NP-hard | ⬜ |
| 最大独立集 = 最小点覆盖补（二分图） | König 定理 | 归约到匹配 | ⬜ |
| 最小路径覆盖（DAG） | 拆点二分图 | 归约到匹配 | ⬜ |
| 顶点染色 | 排考、频道分配 | NP-hard；二分图 = 2 | ⬜ |
| 最大团 | 完全子图 | NP-hard | ⬜ |
| 弦图的完美消除序列 | MCS 算法 | O(V+E) | ⬜ |

## 9. 支配与其它结构分解

| 问题 | 举例 | 复杂度 | 状态 |
|---|---|---|---|
| 支配树（Lengauer-Tarjan） | 必经点、编译器优化 | O(E log V) | ⬜ |
| 块 / 圆方树 | 点双缩成树 | O(V+E) | 🚧 `get_block()` 仍是桩 |

## 10. 特殊图类

| 图类 | 专用算法 / 性质 | 状态 |
|---|---|---|
| 二分图 | 匹配、点覆盖、着色归约 | ⬜ |
| DAG | 拓扑序 + DP、最小路径覆盖 | ⬜ |
| 平面图 | 欧拉公式、对偶图最短路 | 🚧 `planarity_test_ht()` 已声明并有部分构造，但未完成、当前无有效布尔返回值 |
| 弦图 / 区间图 | 完美消除序列、贪心 | ⬜ |
| 多重图 | `multigraph`（本项目用一对反平行边模拟无向边） | ✅ `graph.h` / `graph.cpp` |

## 11. 其它经典题族

| 题族 | 举例 | 状态 |
|---|---|---|
| 图的同构判定 | 子图同构（NP） | ⬜ |
| 补图 BFS | 补图连通块 | ⬜ |
| 二分答案 + 图判定 | "最大最小"型决策 | ⬜ |
| 矩阵树定理 | 生成树计数 | ⬜ |

---

## 12. 从"可计算性"再切一刀

- **多项式可解（P）**：遍历、连通性、MST、最短路径、二分图与一般图匹配、最大流、LCA/树剖。
- **NP-hard（一般图）**：TSP、最大团、最大独立集、顶点染色、哈密顿路、子图同构。
- **NP-hard 在特殊图上可解**：染色在二分图（=2）、独立集在二分图（=匹配）、
  哈密顿路在 DAG / 区间图上。
- ⇒ 见到 NP-hard 题先问三件事：图是否有特殊结构？规模是否小到能状压/暴搜？能否近似？

---

## 13. 库内进度汇总（口径：`graph.h` / `graph.cpp` / `graph_algorithms.h` / `graph_algorithms.cpp`）

> 口径变更（2026-12-10）：算法实现已全部迁到 `graph_algorithms.*`，旧的"只算 `graph.h` + `graph.cpp`"口径与本表内容自相矛盾，作废。

**✅ 已实现**
- 图表示：多重图、一对反平行有向边模拟无向边、顶点/边集、度、重数、两个诱导子图、`print()`
- 泛型边：`unweighted_edge_type` 与 `weighted_edge_type<W>`；`add_edge(u,v,w)` 加权建图入口
- 连通性：割点 `find_cut_vertex()`、桥 `find_cut_edge()`、强连通分量 `find_scc()`（仍需有向建图入口验证）
- 二分图判定 `GraphAlgorithms::is_bipartite()`
- 欧拉迹 `GraphAlgorithms::euler_trail()`（递归版）
- 最短路：二叉堆版 `sssp()`、斐波那契堆版 `sssp_fib_heap()`（均限非负权）
- 最小生成树：二叉堆版 `minimum_spanning_tree()`、斐波那契堆版 `mst_fib_heap()`

**🚧 半成品**
- 点双连通分量 `GraphAlgorithms::get_block()`：桩，无定义、无调用 ⇒ 块 / 圆方树仍被堵住
- 平面性测试 `planarity_test_ht()`：桩仍未返回判定结果
- Prim 的二叉堆版固定从编号 `1` 出发，编号集稀疏时语义需收敛到最小编号起点
- MST / SSSP 目前为模板显式实例化版本（`long long` 权值已实例化）；新增权类型需同步补实例化
- 递归版 Tarjan 未做栈模拟，长链会栈溢出

**⬜ 已知缺口（按依赖顺序）**
1. **有向建图入口与有向边语义**：当前二参数/三参数 `add_edge` 都生成无向边，无法验证非平凡强连通分量
2. 点双 / 边双 → 块 / 圆方树
3. 2-SAT、支配树（都依赖 SCC / 点双）
4. 最小生成树：补 Kruskal / Boruvka；校正 Prim 起点与非连通图语义
5. 最短路：BFS / 0-1 BFS / Bellman-Ford / SPFA / Floyd（全源）、Johnson、k 短路
6. 匹配：匈牙利、Hopcroft-Karp、KM / 带权、一般图带花树
7. 网络流（`netflow/` 只有 PDF）、树上算法（LCA / HLD / 点分治）

**不算项目进度的素材（别混进上表）**
- `SSSP.cpp`（Dijkstra）、`johnson.cpp`：OJ 单文件版，未改用 `Graph`
- `P3386.cpp`：二分图匹配 OJ 版
- `matching/Edmonds_plain.cpp`、`matching/ep.cpp`：本人写的 Blossom / MV，未整合
- `D:\code\dataStructure\*`：见第 14 节

> 下一步：先补**有向建图入口**再谈 SCC，否则 `find_scc` 无法验证；之后做点双 → 块分解。
> 新算法一律写进 `Graph` / `GraphAlgorithms`，不要再散成单文件。

---

## 14. 外部代码索引：`D:\code\dataStructure`（2026-10-16 整理）

> 这是磁盘上已有的图算法 / OJ 代码库，**不在本工作区内**，作为 `proj/` 的素材与参考。
> 归类依据是**实际读到的代码内容**，不是文件名 —— 已发现几处文件名与内容不符，用 ⚠ 标出。
> 题号一律按**文件名**转抄，**未逐个核对洛谷/POJ 原文**，引用前请自核。

### 14.1 `Graph\` —— 图算法本体

| 类别 | 文件（相对 `D:\code\dataStructure\Graph\`） | 说明 |
|---|---|---|
| 连通性 / 点双 | `luogu_p3225.cpp` | Tarjan 求点双连通分量、割点（P3225 矿场搭建） |
| 支配树 | `dominatorBF.cpp` | 支配树暴力：每删一点 DFS 一次，做正确性验证用 |
| 支配树 | `Lengauer-Tarjan.c` | 支配树半支配点算法；文件首行注 `// luogu_p5180` |
| 支配树应用 | `luogu_p2597.cpp` | DAG 上求每点祖先个数，dfs 暴力版（P2597 灾难） |
| 最短路径 | `Johnson.cpp` | Johnson 全源最短路（重赋权 + Dijkstra） |
| 最短路径 | `luogu_p4381.cpp` / `luogu_p4381_2.cpp` | 基环树直径：单调队列 + DP（P4381 Island） |
| 最短路 / k 短路 | `poj_2449.cpp` | A* 求第 k 短路（POJ 2449 Remmarguts' Date） |
| 网络流 | `HLPP.cpp` | 最高标号预流推进 HLPP |
| 网络流 | `HLPP_priority_queue.cpp` | HLPP（优先队列 / GAP 优化版） |
| 网络流 | `luogu_p2754_Dinic.cpp` | Dinic 最大流（P2754 家园，分层图建模） |
| 网络流 | `luogu_p2754_HLPP.cpp` | HLPP 最大流（P2754 家园） |
| 网络流 / 匹配 | `luogu_p2764.cpp` | 最小路径覆盖：拆点二分图 + 最大流 + 输出方案（P2764） |
| 匹配 | `luogu_p6268.c` | 匈牙利算法，二分图最大匹配（P6268 舞会） |
| 欧拉路 | `luogu_p2451.c` | 入/出度失衡 + 并查集，算连通且可一笔画的补充边数 |
| DAG 最长路 | `p4934.cpp` | 子集格上的分层 DAG 最长路（题名"礼物"，样例即 `gift_sample*`） |
| 平衡树 ⚠ | `luogu_p3690.cpp` | ⚠ 内容是 **Splay 顺序统计树**（insert / find / 第 k 小），`main` 为空；**不是** P3690 的动态树 |
| 建图骨架 | `..\graph.cpp`（上一级目录） | 仅邻接表 `add_edge` + 读入，无任何算法 |
| 工具 | `createGraph.cpp` | 随机生成连通有向图，输出 `graph.txt`（供 `luogu_p4381.cpp` 等读取） |

### 14.2 `Tree\` —— 树上的图算法

| 类别 | 文件（相对 `D:\code\dataStructure\Tree\`） | 说明 |
|---|---|---|
| LCT | `LCT.cpp` | Link-Cut Tree 完整实现（access / makeRoot / link / cut / split） |
| LCT | `luogu_p1501.cpp` | LCT 维护路径加乘 + 子树反转（P1501 Tree II） |
| LCT | `luogu_p3203.cpp` | LCT 跳跃（P3203 弹飞绵羊） |
| LCT ⚠ | `luogu_p3379.cpp` | ⚠ 内容是 **LCT**（access / makeRoot / link）；**不是** P3379 的 LCA |
| 点分治 | `luogu_p3806.cpp` | 点分治 + 距离桶（P3806 点分治1） |
| 点分树 | `luogu_p6329.cpp` | 点分树 + 动态开点线段树 + 倍增 LCA（P6329 震波） |
| 树上 K 级祖先 | `luogu_p5903.cpp` | 文件头自注 P5903【模板】树上 K 级祖先 |
| 树的直径 | `luogu_p3304.cpp` | ⚠ 只有邻接表建图骨架，`main` 为空（尚未实现） |
| 测试辅助 | `dataCreate.c` / `comp.c` | 造数据 / 对拍比较脚本（非算法） |

### 14.3 支撑数据结构（图算法会用到，非图算法本体）

| 结构 | 文件 | 说明 |
|---|---|---|
| 二叉堆 | `D:\code\dataStructure\binary_heap.cpp` | 堆（石头对撞题） |
| 斐波那契堆 | `D:\code\dataStructure\FibHeap.cpp` | 可作 Dijkstra / HLPP 的优先队列 |
| 左偏树 | `D:\code\dataStructure\leftist_heap.cpp` | 可并堆 |
| 左偏树 | `D:\code\dataStructure\luogu_p3377.cpp` | P3377【模板】左偏树（可并堆） |
| 左偏树 + 树 DP ⚠ | `D:\code\dataStructure\luogu_p1522.cpp` | ⚠ 内容是**可并堆在树上自底向上合并**（形如 APIO2012 派遣），题号与内容存疑 |
| Splay | `D:\code\dataStructure\BinaryTree\splay.cpp` | Splay 平衡树（LCT 辅助树的基础） |
| 线段树 | `D:\code\dataStructure\SegmentTree\segment_tree.hh` | 点分树（P6329）会用到 |

### 14.4 同批目录里**非图**的内容（不纳入）

`linear_structure.cpp`、`BinaryTree\RBtree.cpp`、`BinaryTree\brutforce.cpp`、
`BinaryTree\dataCreator.cpp`、`BinaryTree\BinaryTreeNode.hh`、
`SegmentTree\luogu_p13825.cpp`。

### 14.5 同目录参考资料（PDF / 笔记，非代码）

- 支配树：`Graph\支配树 - OI Wiki.pdf`、`Graph\A Fast Algorithm for Finding Dominators....pdf`、
  `Graph\Lengauer-Tarjan算法的相关证明....pdf`、`Graph\题解 P5180....pdf`
- k 短路：`Graph\k 短路 - OI Wiki.pdf`
- 网络流：`Graph\P2754 [CTSC1999] 家园 星际转移问题.md`
- 图论教材：`Graph\[GC]A First Course in Graph Theory.pdf`、`Graph\图论与算法 程龚.pdf`、
  `Graph\图论及其应用英语版水印.pdf`
- LCT：`Tree\A data structure for dynamic trees(LCT original paper).pdf`、
  `Tree\Link Cut Tree - OI Wiki.pdf`
- 树上 DP：`Tree\树上dp\`（树形 DP / 树上背包 若干 PDF）
- 堆：`Relaxed heaps....pdf`、`左偏树_黄源河.doc`（在 `D:\code\dataStructure` 根目录）

> 待办：上表若长期维护，建议在 `proj/` 下建 `REFS.md` 单独管理外部路径，
> TO-DO.md 只保留"缺哪些算法"的口径，避免两处不同步。

---

## 15. 可参考的开源项目（网络侧，2026-12-09 核对）

> 与第 14 节的分工：**第 14 节 = 本机磁盘上的旧代码**，本节 = **网上公开项目**。
> 用途定位（重要）：
> - **对照正确性 / 看接口怎么设计**，不是往里拷代码。
> - 抄之前先看许可证：**GPL / AGPL 有传染性**（`igraph`、`OGDF`），只适合"读"不适合"抄进本项目"；
>   可安全借鉴的是 BSL-1.0 / Apache-2.0 / MIT / BSD / CC0 这些宽松许可。
> - 链接与许可证为 2026-12-09 实际抓取 README / LICENSE 所得；标 ※ 的未能抓到许可证原文，需自查。

### 15.1 算法实现参考（竞赛风格，最接近本项目写法）

| 项目 | 链接 | 语言 / 许可 | 对本项目的用处 |
|---|---|---|---|
| cp-algorithms | https://github.com/cp-algorithms/cp-algorithms | 文档 + C++ / CC-BY-SA-4.0 | 缺口的**首选讲解 + 短实现**：SCC、2-SAT、Dinic/ISAP/HLPP、MCMF、KM、Hungarian、LCA、树剖、点分治、最小割 Stoer-Wagner 等都有专文；还带"找平面图面"一篇 |
| AtCoder Library (ACL) | https://github.com/atcoder/ac-library | C++ / CC0-1.0 | 接口设计范本：`maxflow` / `mincostflow` / `scc` / `twosat` 的 **API 形状**（构造、add_edge、返回结构体）值得照抄思路；代码短、有完整测试 |
| KACTL | https://github.com/kth-competitive-programming/kactl | C++ / 多数 CC0（※ 许可含混，逐文件看） | ICPC 模板书，短小且经过压力测试；适合查"某个经典算法的最短写法"。注意其自带 `template.cpp` 宏风格与本项目 Code Style 冲突，只取算法本体 |

### 15.2 工程化泛型图库（学接口与抽象）

| 项目 | 链接 | 语言 / 许可 | 对本项目的用处 |
|---|---|---|---|
| Boost.Graph (BGL) | https://github.com/boostorg/graph ；**本地只读副本 `proj/refs/bgl/`**（13 个关键头文件 / 8153 行，含 `README.md` 导读） | C++ / BSL-1.0 | 本项目正在做的"泛型化边类型 + 加权/无权切换"的工业界答案：`adjacency_list` 的 OutEdgeList/VertexList/Directed 模板参数、**property map**（把"权"从图结构里解耦）、**visitor**（把"算法骨架"与"每步回调"解耦）。BFS/DFS/Dijkstra/Bellman-Ford/Kruskal/Prim/Floyd/Johnson/最大流/平面性/同构 全有。注意：副本只覆盖架构主干，不是完整 Boost，**不能 `-I` 编译**；本机未装完整 Boost，故仍无编译/性能实测数据 |
| LEMON | 本地 `proj/refs/lemon-1.3.1/`（官网 https://lemon.cs.elte.hu/trac/lemon 已被 Anubis 反爬） | C++ / **BSL-1.0**（`LICENSE` 原文确认） | 专做组合优化与网络流的 C++ 库；"图 + 算法 + 数据结构"分层比 BGL 轻。**⚠ 1.3.1 发布于 2013，`bits/array_map.h` 用了 C++17 起弃用、C++20 已删除的 `allocator::construct/destroy`，`-std=c++20` 编译**失败**（2026-12-09 实测），须降到 `-std=c++17` 或自行打补丁** |
| NetworkX | https://github.com/networkx/networkx | Python / BSD-3-Clause | 算法**覆盖面清单**的现成目录（想做哪一类先看它有没有、参数怎么定义）；纯 Python 实现可读性最好，适合与 `proj/graph.py` 对照 |
| igraph | https://github.com/igraph/igraph | C / GPL-2.0（传染） | 高效 C 实现，性能与可读性折中很好；**只读不抄**（GPL） |

### 15.3 特定算法的权威实现（直接对应本项目的桩）

| 项目 | 链接 | 语言 / 许可 | 对应的库内缺口 |
|---|---|---|---|
| Edge Addition Planarity Suite (EAPS) | https://github.com/graph-algorithms/edge-addition-planarity-suite | C / BSD-3-Clause | 直接对应 `planarity_test_ht()` 桩：Boyer–Myrvold **边添加**平面性测试 + 平面嵌入 + Kuratowski 子图隔离的**参考实现**（配套论文见仓库 README） |
| planarity (Python 封装) | https://github.com/graph-algorithms/planarity | Python / BSD-3-Clause | 上一项的 Python API，`is_planar(edgelist)` 一行调用，适合当**对拍 oracle**（用外围 Python 验 C++ 实现，符合"Python 只做外围"的约定） |
| OGDF | https://github.com/ogdf/ogdf | C++ / GPL-2.0 或 GPL-3.0（传染） | 图绘制 + 平面性/嵌入 + 大量组合算法；**只读**。看它的类层次划分（Graph / GraphAttributes / 算法模块） |
| OR-Tools | https://github.com/google/or-tools | C++ / Apache-2.0 | 第 4/6/8 节的落地参考：`ortools/graph/` 下有最短路、**min cost flow**、max flow、linear sum assignment（带权二分匹配）；也是"算法库该有哪种 API"的对照 |
| 第 14 节同款 | — | — | 带花树（Blossom）、支配树（Lengauer-Tarjan）、k 短路（A\*）目前只在 `D:\code\dataStructure` 有本人旧版，网上权威实现未核实，暂不登记 |

### 15.4 并行 / GPU 方向（第 5 优先级的前置调研）

| 项目 | 链接 | 语言 / 许可 | 对本项目的用处 |
|---|---|---|---|
| GAP Benchmark Suite (GAPBS) | https://github.com/sbeamer/gapbs | C++11 + OpenMP / ※ LICENSE 文件未核实 SPDX | **基准测试的事实标准**：BFS（方向优化）、SSSP（delta-stepping）、CC（Afforest / Shiloach-Vishkin）、BC（Brandes）、PageRank、三角形计数。既能当**性能对照的 baseline**，其图加载器（`.el/.wel/.gr/.mtx`）也可借鉴 |
| Ligra / Ligra+ / Hygra | https://github.com/jshun/ligra | C++ / MIT | 单机共享内存并行的轻量框架，核心只有 `vertexSubset` + `edgeMap`（稀疏/稠密两路切换）；想给现有算法加 OpenMP 并行时的最小改动范本 |
| Gunrock | https://github.com/gunrock/gunrock | CUDA/HIP + C++ / Apache-2.0 | GPU 图算法的前端 DSL（bulk-synchronous + frontier 抽象），已内置 BFS/SSSP/PR/BC/Coloring；GPU 线开工前先读它的 `include/gunrock/algorithms/bfs.hxx` 看"一个算法在 GPU 上要写成什么样" |
| LAGraph | https://github.com/GraphBLAS/LAGraph | C / BSD-2-Clause | 用**稀疏矩阵代数**（GraphBLAS）表达图算法：BFS、连通分量、中心性、MIS、最大流等。对应"换一种数学视角看同一批算法"，与 GPU 化路线相容 |
| SuiteSparse:GraphBLAS | https://github.com/DrTimothyAldenDavis/GraphBLAS | C / ※ 需自查（SuiteSparse 各组件许可不同） | 上面 LAGraph 依赖的后端；本机若想试 GraphBLAS 视角从这里起 |

### 15.5 使用建议（按当前优先级）

1. **补缺口先看 cp-algorithms + KACTL**：短、能直接对着本项目的 `Graph` 接口重写。
2. **接口设计只看 BGL 与 ACL 两家**：BGL 学抽象（property map / visitor），ACL 学"最小可用 API"。
3. **`planarity_test_ht()` 桩**：EAPS（C，BSD）是实现参考，Python `planarity` 是对拍 oracle。
4. **性能基准**：先对齐 GAPBS 的 kernel 定义与输入格式，再谈自研优化；否则自己的计时数据没有可比性。
5. **GPU**：等基础图表示与 `MSVC`/`OFFLINE_TEST` 开关收敛后再开，参考 Gunrock / LAGraph。
6. 许可红线：`igraph`、`OGDF` 为 GPL，**不要粘贴代码进本项目**；其余宽松许可项目复制时也要在文件头标注来源与许可。
