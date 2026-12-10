# CS Academy 式图论可视化：资料地图与自研实现指南

> 定位：这是**给你自己动手实现**用的调研与技术地图，不包含成品编辑器代码。
>
> 核验日期：2026-11-05（所有“实测”均指这一天用无头 Edge + CDP 操作线上页面得到的观察）。
>
> 结论先行：这件事的难点不在“画图”，而在**输入解析、力导向参数、以及用模式化交互消除手势冲突**。

---

## 0. 一页结论

1. **CS Academy 的编辑器仍然活着，而且可以直接拆解。** 我实测了 Force / Draw / Edit / Delete / Config 五个模式，并成功导出它的 markup。它的核心只有六件事：边表输入、顶点数、编号制、力导向、点/边编辑、PNG/Markup 导出。
2. **它没有公开源码。** 检索未发现官方仓库；网上所谓“CS Academy 图编辑器源码”基本是仿写或课程作业。**不要把它当成开源项目来读**，只能当产品范本。
3. **最省力的自研技术栈是 Canvas 2D + 自己写一个 150 行左右的力导向。** 特性规模（几百个点、中等密度）完全够用；引入 Cytoscape.js / G6 反而会被它们的手势和布局模型牵着走。
4. **如果之后要加 500+ 节点、树/DAG 布局、复杂样式**，再迁移到 Cytoscape.js（编辑扩展最全）或 G6（中文生态、布局多），分层布局交给 dagre / ELK。
5. **资料质量断层很大。** 官方文档和论文（A 级）非常可靠；中文二手教程、CSDN 转载、AI 生成的“课程设计”大量过时或不可运行（C/D 级）。本次给出的清单里，A 级 19 条、B 级 14 条，其余明确标注“仅作灵感/不建议”。
6. **先读这 6 个**（详见 §6）：CS Academy 实测 → d3-force 文档 → Fruchterman–Reingold 原论文 → Sugiyama 四阶段（只读思想）→ MDN Canvas → Cytoscape.js 文档（选型时看）。

---

## 1. 实测：CS Academy Graph Editor 现在长什么样

### 1.1 界面结构

实测地址：<https://csacademy.com/app/graph_editor/>（页面可直接打开，无需登录）。

| 区域 | 内容 | 说明 |
|---|---|---|
| 顶部 | `Undirected` / `Directed` | 有向/无向切换 |
| 左侧 | `Node Count`、`Graph Data`（带行号的多行编辑区） | **顶点数与边表分离**；边表每行一条 `u v` |
| 中上 | `0-index` / `1-index` / `Custom Labels` | 编号体系；当前示例是 0-index（0–5） |
| 右 | `Force` / `Draw` / `Edit` / `Delete` / `Config` | 五个模式，互斥 |
| 右侧面板 | 当前模式的操作说明 | 每个模式都写了 3–5 条“怎么点”，学习成本极低 |
| 底部 | `Download as PNG`、`Generate Markup` | 图片导出 + 可再编辑的代码导出 |

一个容易忽略的细节：**`Node Count` 独立于 `Graph Data`**。所以它可以表示孤立点（边表里没有出现的点），这是纯边表方案做不到的。

### 1.2 五个模式的确切行为（面板原文归纳）

| 模式 | 你能做什么 | 实现提示 |
|---|---|---|
| **Force** | 向心重力 + 节点互斥，图会“像真实物体”一样动 | 拖拽节点；**松手后节点变为 fixed**；**单击节点可 fix/unfix** |
| **Draw** | 点击空白处**新建节点**；点击节点**开始拉一条新边**；再点目标节点**完成**；点空白**取消** | 注意：是**两次点击**，不是按住拖拽 |
| **Edit** | 点节点标签改标签；点边改“cost”（边权） | 就地编辑，回车或点别处提交 |
| **Delete** | 点节点删点（连带边）；点边删边 | 面板只描述了单击删除，未见框选/多选 |
| **Config** | 节点半径、理想边长、节点背景色/节点色/边色等 | 实测当前值：节点半径约 **19px**，理想边长约 **140px** |

这五个模式解决了一个核心问题：**同一种鼠标手势在不同意图下会冲突**。从可见 UI 看，它主要靠模式切换而不是右键菜单/组合键来区分意图。自研时值得直接照搬。

### 1.3 数据格式（实测导出）

`Graph Data` 的输入是纯边表，例如（Node Count = 6，0-index）：

```
0 2
0 4
0 5
1 4
1 5
2 3
2 4
4 5
```

点 `Generate Markup` 得到的导出（原样，个别坐标省略）：

```text
<Graph indexType="custom" height="400" width="400" nodes={[{label:0,center:{x:361.9,y:238.9}},{label:1,center:{x:341.9,y:401.5}},{label:2,center:{x:281.4,y:60}},{label:3,center:{x:68.2,y:60}},{label:4,center:{x:169.9,y:225}},{label:5,center:{x:154.3,y:401.5}}]} edges={[{source:0,target:2},{source:0,target:4},{source:0,target:5},{source:1,target:4},{source:1,target:5},{source:2,target:3},{source:2,target:4},{source:4,target:5}]} />
```

可以读出这些设计决策：

- 导出的是**JSX 风格组件**（`<Graph ... />`），不是纯数据 JSON；`nodes` / `edges` 是**内联 JS 数组**。
- 坐标是**绝对画布像素**（`center.x/y`），并带 `width/height`；也就是说“布局结果”被保存了，而不是每次重新算。
- 节点标识用 `label`（可配合 Custom Labels 变成字符串），边用 `source/target` 引用 label。
- 边权字段在带权时是 `weight`（第三方兼容实现还兼容 `label` 当权重）。
- 有向模式在组件属性上会带 `directed={true}`（第三方序列化如此；我实测的是无向导出，未出现该属性）。

**注意**：这不是官方公开规范，而是我从线上导出 + 第三方兼容实现（wild-inter 的 Graph Editor，见 §6）交叉得到的观察。格式可能变，做兼容时要以“能读、能降级”为目标，不要写死。

### 1.4 与 2016 年发布时的差异

2016 年官方公告（Codeforces）说的是：支持最多 **30 个节点**、力导向带“重力吸引”、Draw/Edit/Delete 模式下暂停力学；多重边可用但自环绘制不便，树形布局被列入 TODO（见 §6.2 与 §6.4）。

今天看到的变化：
- 依然是“模式化 + 力导向 + 重力”，但配置项更完整（半径、理想边长、颜色）。
- 有了 `0-index / 1-index / Custom Labels` 三套编号体系。
- 有了 Markup 导出，坐标被持久化。
- **没有看到树形/分层布局**——这正好是你自己做时可以补的差异化能力。

### 1.5 可以直接借鉴的 6 条设计原则

1. **文本是主输入，画布是视图。** 用户从题目复制边表，比手画快一个数量级。
2. **顶点数与边表分离。** 支持孤立点、也避免“从边推断点数”的歧义。
3. **模式显式化。** Force/Draw/Edit/Delete 互斥，不为每种意图设计组合手势。
4. **力学可被“固定点”驯服。** 拖完就 fixed、单击切换 fix，用户能锁住已经摆好的部分。
5. **参数可调。** 半径、理想边长暴露到 UI；不同密度/屏幕下观感差异很大。
6. **双格式导出。** PNG 给人看，Markup/JSON 给下一次编辑。

---

## 2. 自研功能清单（按优先级）

| 优先级 | 功能 | 难度 | 备注 |
|---|---|---|---|
| **P0** | 边表解析（注释、可选 `n m`、0/1-index、可选边权） | 低 | 最容易低估，见 §4.1 |
| **P0** | 力导向布局 + 拖拽 + 固定点 | 中 | 本文的核心，见 §4.2 |
| **P0** | 加点 / 加边 / 删点 / 删边 | 低 | 建议照搬 CS Academy 的“两次点击画边” |
| **P0** | 缩放、平移、适应画布 | 低 | 变换公式见 §4.5 |
| **P0** | 导出 PNG + 导出 JSON/边表 | 低 | Canvas `toDataURL` 即可 |
| **P1** | 有向图（箭头）、带权（边标签）、自定义标签 | 中 | 箭头/曲线/自环是渲染细节 |
| **P1** | 就地编辑标签/边权 | 中 | 可以用覆盖在 Canvas 上的 `<input>` |
| **P1** | 撤销/重做 | 中 | 快照式最简单，见 §4.5 |
| **P1** | 树形布局 / DAG 分层布局 | 中高 | 交给 dagre/ELK，见 §4.3 |
| **P2** | 算法动画（BFS/DFS/Dijkstra/MST） | 高 | 需要“快照 + 播放器”，见 §3.5 |
| **P2** | 分享链接、SVG/PDF 导出、大图 WebGL | 高 | 按需 |

**建议第一版只做 P0**，两三天能出可用东西；P1 是一周内的事；P2 不要一开始就碰。

---

## 3. 架构与技术地图

### 3.1 分层

```text
┌──────────────────┐   parse / format   ┌──────────────────┐
│ 文本 / Markup     │◀──────────────────▶│   GraphDoc       │
│ (textarea)        │                    │ nodes / edges    │
└──────────────────┘                    └────────┬─────────┘
                                                 │
              ┌──────────────────────────────────┼──────────────────────────┐
              ▼                                  ▼                          ▼
      ┌──────────────┐                   ┌──────────────┐           ┌──────────────┐
      │ Layout        │                   │ Renderer     │◀──────────│ Interaction  │
      │ force / tree  │                   │ Canvas 2D    │  pointer  │ 模式状态机    │
      └──────────────┘                   └──────────────┘           └──────────────┘
```

关键边界：
- **GraphDoc 不存“选中态/悬停态/拖拽态”**，这些属于 UI 状态。
- **布局只读写节点坐标**，不碰渲染。
- **交互层只产出“命令”**（addNode/removeEdge/moveNode…），由模型层统一应用，便于撤销。

### 3.2 数据模型

```ts
type NodeId = string; // 稳定 ID 与显示 label 分离

interface GraphNode {
  id: NodeId;
  label: string;      // 显示用，支持 Custom Labels
  x: number;          // 世界坐标（不是屏幕坐标）
  y: number;
  vx?: number; vy?: number;
  fixed?: boolean;    // 被用户钉住
  color?: string;
}

interface GraphEdge {
  id: string;
  source: NodeId;
  target: NodeId;
  weight?: number;
  color?: string;
}

interface GraphDoc {
  version: 1;
  directed: boolean;
  indexType: '0' | '1' | 'custom';
  width: number; height: number; // 对应 markup 的画布尺寸
  nodes: GraphNode[];
  edges: GraphEdge[];
}
```

两个容易踩的坑：
1. **`id` 与 `label` 必须分开**。CS Academy 的 Custom Labels 允许把 0 显示成 "S"、"T"，但内部引用仍要稳定。
2. **坐标用世界坐标**。布局、markup、缩放都基于世界坐标；屏幕坐标只在渲染/命中测试时现算。

### 3.3 模式状态机

| 当前模式 | 点空白 | 点节点 | 拖节点 | 点边 |
|---|---|---|---|---|
| Force | 取消选择 | fix/unfix 或选中 | 移动；松手 fixed | 选中 |
| Draw | 新建节点 | 开始一条边 | （同点节点） | 忽略 |
| Edit | 取消编辑 | 编辑 label | 忽略 | 编辑 weight |
| Delete | — | 删除节点+关联边 | — | 删除边 |

实现建议：用 `mode` + `gesture` 两个字段，`gesture` 取值 `idle | panning | dragging-node | drawing-edge`。每次 pointerdown 先做命中测试，再按表分派。

### 3.4 建议的模块划分

```text
src/
  model/graph.ts        // GraphDoc、增删改查、序列化
  parse/edgelist.ts     // 边表解析
  parse/markup.ts       // <Graph .../> 解析（可选）
  layout/force.ts       // 力导向
  layout/tree.ts        // BFS / Reingold–Tilford
  layout/dag.ts         // dagre/ELK 适配
  render/canvas.ts      // 绘制
  render/geometry.ts    // 箭头、曲线、自环、命中测试
  interaction/modes.ts  // 状态机
  export/png.ts
  export/markup.ts
  ui/                   // 工具栏、文本编辑区、配置面板
```

### 3.5 为算法动画预留（P2）

不要把算法状态塞进节点对象。推荐：

```ts
interface AlgorithmFrame {
  message: string;
  nodeState: Record<NodeId, 'idle' | 'visiting' | 'done' | 'frontier'>;
  edgeState: Record<string, 'idle' | 'tree' | 'cross' | 'path'>;
  overlay?: { type: 'text'; at: { x: number; y: number }; text: string }[];
}
```

算法跑完后得到 `AlgorithmFrame[]`，渲染层只读当前帧。这样布局、编辑、动画三者互不污染。

---

## 4. 核心算法与工程要点（不含完整代码）

### 4.1 输入解析：最容易被低估的部分

需要处理的歧义：

1. **首行 `n m` 还是第一条边？** 例如 `6 8` 后面跟 8 条边，既可能是表头，也可能真的是边 `6-8`。
   - 启发式：若首行两数 `n, m`，且后续恰好 `m` 行、所有端点落在 `[1,n]` 或 `[0,n-1]`，才当表头。
   - 更稳：UI 上给一个“首行是 n m”开关（老工具 draw-graph 就是这么做的）。
2. **0-index 还是 1-index？** 不要自动重编号，保留原标签；用 `indexType` 显式记录。
3. **权重列是否存在**：一行 2 个数 vs 3 个数；允许混合时默认缺省权重为 1。
4. **注释与杂字符**：`#`、`//`、`u->v`、逗号、制表符。
5. **重复边 / 自环 / 孤立点**：自环和重边要允许；孤立点靠 `Node Count` 或单独的 `nodes` 列表表达。

建议的错误处理：**逐行解析、记录行号、跳过坏行并在 UI 上提示“第 7 行无法解析”**，不要整段失败。

### 4.2 力导向布局

#### 力模型

CS Academy 没有公开算法，但从可调参数（节点半径 19、理想边长 140）和“重力 + 节点互斥 + 弹簧”的行为看，属于**弹簧嵌入（spring embedder）**一类。工程上够用的模型：

```text
F_rep(i,j)  = k_r / d_ij^2 * d_hat      // 节点互斥
F_spring(i,j) = k_s * (d_ij - L) * d_hat // 边弹簧
F_grav(i)   = -k_g * p_i                 // 向心重力
```

其中 `L` 是理想边长，`k_r` 是斥力系数，`k_g` 是向心重力。每帧：

```text
v_i ← (v_i + (ΣF_i) · α) · damping
p_i ← p_i + v_i
α ← max(α_min, α · decay)
```

- `α` 是“温度”，编辑后 `α ← 1` 重新加热，收敛到 `α_min` 停帧。
- 被固定（fixed/pinned）的节点：跳过积分，但仍对别人施加斥力。

#### 参数速查（实测 + 经验）

| 参数 | 建议初值 | 作用 | 调大之后 |
|---|---|---|---|
| 节点半径 | 18–20 px | 视觉/命中 | 图更“挤” |
| 理想边长 `L` | 120–150 px | 边的自然长度 | 更松散 |
| 斥力 `k_r` | 5k–20k | 防重叠 | 更分散、更慢收敛 |
| 弹簧强度 `k_s` | 0.02–0.08 | 收边 | 边更硬、易抖 |
| 重力 `k_g` | 0.005–0.03 | 防分量漂散 | 更紧凑 |
| 阻尼 | 0.5–0.85 | 抑制振荡 | 更“黏” |
| 温度衰减 | 0.98–0.995/帧 | 收敛速度 | 更慢但更稳 |
| 最大速度 | 20–40 px/帧 | 数值稳定 | 更易过冲 |

#### 收敛、增量与固定点

- **初次布局**：随机圆环/网格起步，`α=1`，约 300–500 帧收敛。
- **增量布局**：保留已有点坐标；新点放在邻居质心附近（或随机小偏移），`α=0.5` 局部重排。不要每次增删都全图重置。
- **固定点**：拖拽时临时 `fixed=true`，松手后按 CS Academy 的行为保留 fixed；单击切换。
- **冻结**：切到非 Force 模式就停止积分，只重绘。否则用户点不中目标。

#### 复杂度与升级路径

- 每帧 `O(n^2 + m)`；`n=200` 约 2 万对，60fps 无压力。
- `n=1000` 约 50 万对，开始掉帧 → **Barnes-Hut 四叉树**（`O(n log n)`，θ≈0.9），d3-force 内置。
- 再大（>5k）才考虑 WebGL + 社区检测/聚类，别在 Canvas 上硬扛。

#### 常见坑

| 现象 | 原因 | 处理 |
|---|---|---|
| 出现 `NaN` | 两点重合，除以 0 | 距离下限 `1e-3`，重合时加随机抖动 |
| 图一直抖 | 弹簧太硬 / 阻尼太小 | 降 `k_s`、加阻尼、降温 |
| 不连通分量飘走 | 只有斥力没有重力 | 向心重力或每帧平移回包围盒中心 |
| 新点把旧布局炸开 | 全图重新随机 | 保留旧坐标 + 局部 reheat |
| 缩放后手感不对 | 用屏幕坐标做布局 | 布局永远用世界坐标 |
| 小图“挤成一团” | 理想边长相对半径太小 | `L >= 4 ×` 半径 |

#### 现成实现怎么选

- **d3-force**：文档最好、代码可读，`forceLink/forceManyBody/forceCenter/forceCollide` 齐全；适合直接学或直接用（ISC）。
- **ForceAtlas2**：适合“聚类感”强的网络，带 LinLog/强重力；`graphology-layout-forceatlas2` 有 JS 实现。
- **FR 原始算法**：公式漂亮但工程细节少（温度、初始布局），适合理解，不建议照抄。

### 4.3 树形 / DAG 分层布局

**树（有根）**：BFS/DFS 分层 + 每层水平排布；更讲究用 Reingold–Tilford（`d3-hierarchy.tree()` 已实现）。叶子按子树宽度分配 x，父节点取子节点中点。

**DAG（Sugiyama 四阶段）**：

1. **去环**：DFS 找 back edge，临时反向。
2. **分层**：最长路径 / 网络单纯形 / Coffman–Graham（控制宽度）。
3. **层内排序**：重心法/中位数法多轮扫描 + 相邻交换，减少交叉。
4. **坐标分配**：Brandes–Köpf 或优先级法，让边尽量直。

工程上**不要自己写完整 Sugiyama**：DAG 用 `dagre`（简单、停更但稳定）或 `ELK`（布局质量更好、维护活跃、支持端口/嵌套），树用 `d3-hierarchy` 或自己写 BFS。切换布局时把节点坐标写回并**冻结力学**，否则会被弹簧拉走。

### 4.4 渲染

| 方案 | 适合规模 | 优点 | 缺点 |
|---|---|---|---|
| Canvas 2D | < 5k 元素 | 快、命中测试简单、导出图片容易 | 无 DOM、无障碍差 |
| SVG | < 1k | DOM 事件、可访问性、CSS 样式 | 元素多时慢 |
| WebGL | 10k+ | 极快 | 开发成本高（Sigma.js 可代劳） |

关键细节：

- **DPR**：`canvas.width = cssWidth * dpr`，`ctx.setTransform(dpr,0,0,dpr,0,0)`，否则高分屏模糊。
- **边**：先按半径缩短两端；有向边画三角箭头；多重边/反向边用二次贝塞尔错开（按无向边分组，注意反向边法线要翻转）；自环画圆弧。
- **标签**：`measureText` 后画半透明底；低缩放时可隐藏权重标签。
- **层级**：先画边再画点；选中/悬停最后画。
- **主题**：CS Academy 是白底黑字 + 蓝色选中；自研可直接用 slate/blue/amber 三色体系。

### 4.5 交互

- **点击 vs 拖拽**：pointerdown 记录起点，移动超过 3–4px 才算拖拽；否则按 click 处理，否则“单击 fix”会失效。
- **命中测试**：节点用圆距离；边用“点到线段距离”（曲线采样 10–20 段）；阈值 6–8px。
- **缩放以光标为中心**：

  ```text
  world = (screen - offset) / k
  k' = clamp(k * factor)
  offset' = screen - world * k'
  ```

- **就地编辑**：在 Canvas 上覆盖一个绝对定位的 `<input>`，位置由节点/边中点换算成屏幕坐标，失焦/回车提交。
- **撤销/重做**：最简单是每次变更前 `structuredClone(doc)` 压栈（上限 50）；复杂后再换命令模式。
- **键盘**：Delete 删除选中、Esc 取消、数字键切模式；输入框聚焦时要屏蔽。

### 4.6 导入 / 导出 / 持久化

| 格式 | 用途 | 实现 |
|---|---|---|
| 边表文本 | 题目输入/输出 | 解析器 + 序列化 |
| `<Graph .../>` markup | 与 CS Academy 互操作 | 平衡括号提取 `nodes`/`edges`，再用 JSON5/自写 tokenizer **安全解析**（绝不 `eval` 不可信文本） |
| JSON | 自己保存/加载 | `GraphDoc` 直接序列化 |
| PNG | 贴图/报告 | `canvas.toDataURL('image/png')`，记得带白底 |
| SVG | 矢量图 | 单独写 SVG 渲染器，或 `canvas2svg`（质量一般） |
| DOT | 交给 Graphviz | 生成 `digraph { a -> b [label=3]; }` |
| URL hash | 分享 | `lz-string` 压缩 JSON 后放 `#`；注意长度上限 |

### 4.7 测试策略

- **解析器**：表驱动用例（表头、0/1-index、注释、坏行、重边、自环、空图）。
- **布局不变量**：无 `NaN`、坐标有限、收敛后边长在合理区间、固定点不动。
- **随机图 fuzz**：随机生成 1–100 点图跑布局，断言不崩。
- **交互回归**：Playwright 点击/拖拽脚本 + 截图对比（像素阈值别太死）。
- **性能**：记录 100/500/1000 点的每帧耗时，设预算。

---

## 5. 技术选型对照

| 方案 | 类型 | 许可 | 适合场景 | 注意 |
|---|---|---|---|---|
| **自研 Canvas + 自写力导向** | 从零 | 你自己的 | 想完全掌控、规模 ≤ 数百点、学习目的 | 布局质量要自己调参 |
| **Cytoscape.js** | 图论库 | MIT | 需要成熟选择器/布局/算法 + 编辑扩展 | 手势模型和 CS Academy 不同，改造成本中等 |
| **AntV G6** | 图可视化引擎 | MIT | 中文文档、布局多、复杂交互 | v5 与 v4 API 差异大，锁版本 |
| **vis-network** | 网络图库 | Apache-2.0/MIT（以仓库为准） | 想最快做出“加点/加边/删除”工具栏 | 内置 `manipulation` 模块很省事；项目节奏偏慢，视觉偏老 |
| **Sigma.js + graphology** | WebGL 渲染 | MIT | 大图（万级）展示 | 编辑能力弱，不是编辑器 |
| **React Flow** | 节点编辑器 | MIT | 表单/流程图/节点式 UI | 不是图论布局，需自己接 dagre/ELK |
| **Graphviz WASM（viz.js / @hpcc-js/wasm）** | 静态布局 | EPL-1.0 | “输入→出图”，布局质量最高 | 不能交互编辑 |
| **ECharts `series-graph`** | 图表库 | Apache-2.0 | 已有 ECharts 项目里顺手画关系图 | 力导向可调项少，编辑弱 |
| **OGDF / yFiles** | C++ / 商业 | GPL / 商业 | 工业级布局或商业产品 | 许可和集成成本高 |

**决策建议**：

- 目标是“像 CS Academy 一样轻、自己能改每一行” → **自研 Canvas**。
- 目标是“两周内交付一个能编辑、能跑算法的教学工具” → **Cytoscape.js + edgehandles**，省掉大量交互代码。
- 目标是“只读展示大图/网络分析” → **Sigma.js**。
- 目标是“输入 DOT 出漂亮图” → **Graphviz WASM**。

---

## 6. 资料清单与质量分级

### 6.1 分级标准

| 级别 | 定义 | 典型信号 |
|---|---|---|
| **A** | 可直接依赖/引用 | 官方文档、同行评审论文、大学出版社教材、活跃官方仓库 |
| **B** | 可靠参考，需核对版本 | 成熟开源项目文档、大学课程页、知名教学站、有署名且可复现的长文 |
| **C** | 仅作灵感，需交叉验证 | 个人博客、StackOverflow、二手教程、版本可能过时 |
| **D** | 不建议作为依据 | 内容农场、洗稿、废弃 API、停更多年、AI 生成且无 demo/测试 |

核验标记：`✅` 正文已打开/实测；`☑` 核验到 HTTP 状态码或仓库信息；`📖` 书目/论文，按出版信息核对（未逐篇下载）；`—` 未单独核验（依据官方域名/仓库常识，使用前请点开确认）。

### 6.2 A 级：可以直接依赖

| 资料 | 类型/用途 | 链接/出处 | 核验 | 备注 |
|---|---|---|---|---|
| CS Academy Graph Editor | 产品范本、格式参考 | <https://csacademy.com/app/graph_editor/> | ✅ | 五模式 + 导出实测；**无公开源码**，仅作 UX 参考 |
| Codeforces 官方发布帖（2016） | 一手功能说明 | <https://codeforces.com/blog/entry/45758> | ✅ | “最多 30 节点”、重力、模式暂停力学 |
| Cytoscape.js 官方文档 | 图论库 | <https://js.cytoscape.org/> | ✅ | 图模型/布局/选择器/序列化完整；MIT |
| AntV G6 官方文档 | 图可视化引擎 | <https://g6.antv.antgroup.com/> | ✅ | 布局多、中文文档；锁 v5 |
| Sigma.js 官方站 | WebGL 大图渲染 | <https://www.sigmajs.org/> | ✅ | 基于 graphology；编辑弱 |
| d3-force 官方文档 | 力导向参考实现 | <https://d3js.org/d3-force> | ✅ | 速度 Verlet，代码短，最适合学习 |
| Eclipse ELK | 分层布局引擎 | <https://eclipse.dev/elk/> | ✅ | Sugiyama 系布局；EPL-2.0 |
| Graphviz DOT 语言 | 静态布局/导出 | <https://graphviz.org/doc/info/lang.html> | ☑ | dot 布局质量高，不适合交互 |
| MDN Canvas API | 渲染基础 | <https://developer.mozilla.org/en-US/docs/Web/API/Canvas_API> | ☑ | DPR、路径、文本、导出 |
| Fruchterman & Reingold (1991) | 力导向原论文 | <https://doi.org/10.1002/spe.4380211102> | 📖 | 斥力 `k^2/d`、引力 `d^2/k`、温度 |
| Sugiyama, Tagawa & Toda (1981) | 分层布局原论文 | <https://doi.org/10.1109/TSMC.1981.4308636> | 📖 | 四阶段思想的源头 |
| ForceAtlas2 (Jacomy et al., 2014) | 力导向变体 | <https://doi.org/10.1371/journal.pone.0098679> | ☑ | 开放获取；LinLog/强重力，聚类感好 |
| Di Battista et al., *Graph Drawing* (1998) | 教材 | Prentice Hall，ISBN 0-13-301615-3 | 📖 | 图绘制算法系统教材 |
| Tamassia (ed.), *Handbook of Graph Drawing and Visualization* (2013) | 手册 | CRC Press | 📖 | 查具体算法/复杂度；不必通读 |
| Reingold & Tilford (1981) | 树布局 | IEEE TSE 7(2):223–228 | 📖 | 经典树绘制；`d3-hierarchy` 有实现 |
| Brandes & Köpf (2001) | 分层坐标分配 | GD 2001, LNCS 2265, pp. 31–44 | 📖 | Sugiyama 第 4 步的常用解 |
| VisuAlgo | 算法可视化教学 | <https://visualgo.net/en/graphds> | ✅ | 交互范式极佳；**条款明确禁止 fork/镜像**，只能看不能抄 |
| CP-Algorithms（图论章节） | 算法参考 | <https://cp-algorithms.com/graph/breadth-first-search.html> | ☑ | 社区维护但质量稳定；适合算法动画的正确性 |
| USACO Guide（Intro to Graphs） | 教学材料 | <https://usaco.guide/bronze/intro-graphs> | ☑ | 面向竞赛，结构清晰 |

### 6.3 B 级：可靠参考，注意版本/维护状态

| 资料 | 类型/用途 | 链接 | 核验 | 备注 |
|---|---|---|---|---|
| wild-inter Graph Editor | 现代教学向图编辑器 | <https://www.wild-inter.net/teaching/ads/graph-editor> | ✅ | 单作者课程工具，但**明确支持读写 CS Academy markup**，是格式实现对拍的好参考 |
| vis-network `manipulation` 文档 | 开箱即用编辑器 | <https://visjs.github.io/vis-network/docs/network/manipulation.html> | ✅ | addNode/addEdge/delete 回调齐全；项目节奏偏慢 |
| Cytoscape.js `edgehandles` 扩展 | 拖拽连边 | <https://github.com/cytoscape/cytoscape.js-edgehandles> | — | 与 CS Academy 的“点击-点击”不同，是拖拽式 |
| Graphology | 图数据 + 算法 | <https://graphology.github.io/> | ✅ | 与 Sigma 配套；ForceAtlas2 布局 |
| React Flow | 节点编辑器 | <https://reactflow.dev/> | ✅ | 适合做节点式 UI；无内置图论布局 |
| dagre | 分层布局（JS） | <https://github.com/dagrejs/dagre> | — | 简单好用，但多年未大更新；新项目优先 ELK |
| elkjs | ELK 的 JS 移植 | <https://github.com/kieler/elkjs> | — | 布局质量好；体积较大 |
| ECharts `series-graph` | 图表库关系图 | <https://echarts.apache.org/zh/option.html#series-graph> | — | 上手快，编辑能力弱 |
| Gephi / Gephi Lite | 桌面/网页网络分析 | <https://gephi.org/> | ☑ | 大图分析强，不适合做轻编辑器 |
| yEd | 桌面图编辑器 | <https://www.yworks.com/products/yed> | ☑ | 布局和导出强；免费但闭源 |
| GraphOnline | 在线图+算法 | <https://graphonline.top/en/> | ☑ | 功能全、有广告；闭源 |
| Observable / D3 示例库 | 交互与视觉参考 | <https://observablehq.com/@d3/gallery> | — | 代码可读，适合找交互灵感 |
| Algorithm Visualizer | 算法动画 | <https://algorithm-visualizer.org/> | — | 开源项目；维护状态需看仓库；核验时本机 TLS 握手失败，访问前留意 |
| David Galles 可视化 | 经典算法可视化 | <https://www.cs.usfca.edu/~galles/visualization/Algorithms.html> | ☑ | 界面老但稳定，适合对照算法步骤 |

### 6.4 C 级：仅作灵感，必须交叉验证

| 资料 | 为什么降级 | 用法 |
|---|---|---|
| 2016 年 Codeforces 评论 | 一手用户反馈，但不是权威规格 | 了解当年的痛点（抖动、冻结、树布局需求） |
| 2023 年“CS Academy 还能用吗”帖 <https://codeforces.com/blog/entry/127572> | 只有提问、无官方回复 | 说明站点其他功能停摆，不要依赖账号体系 |
| 个人博客 / 知乎专栏 / Medium | 版本/API 常过时，代码未必能跑 | 找思路，不照抄 |
| StackOverflow 答案 | 片段化、上下文缺失 | 解决具体报错 |
| CSDN 转载 | 大量复制粘贴、缺出处 | 默认降一级；看是否给出官方链接/可运行仓库 |
| awesome-* 清单 | 收录标准不一，可能含死链 | 当索引，不当结论 |

### 6.5 D 级：不建议作为依据（含反例）

| 资料/类型 | 问题 |
|---|---|
| mxwell `draw-graph` <https://mxwell.github.io/draw-graph/> | 依赖 **Google Image Charts（已废弃）**；原帖自己都写明 deprecated。适合看“粘贴输入”的产品思路，技术栈不要学 |
| 各类“图论可视化课程设计”整包代码 | 多数无 license、无测试、布局直接抄旧博客；法律和质量风险都高 |
| AI 生成且没有 demo/测试的教程 | 常见“看起来能跑”的伪 API；必须自己跑通再信 |
| 聚合/采集站、翻译洗稿 | 无法追溯一手来源，错误会被放大 |
| 停更 5 年以上且 issue 无人处理的布局库 | 新浏览器/新框架下容易坏；选型时先看最近 release |

### 6.6 中文资料特别说明

- **优先用官方中文文档**：G6、ECharts、AntV 的中文文档质量高（A/B）。
- **论文/教材优先看原版**：图绘制领域的中文系统资料很少，二手总结容易漏掉复杂度与适用条件。
- **中文博客的判断方法**：是否给出官方链接？是否标注版本号？是否附带可运行 demo/仓库？三者缺二，默认 C。
- 如果只是要“算法演示”的交互灵感，VisuAlgo 和 David Galles 比大多数中文教程更值得看（但注意 VisuAlgo 禁止 fork）。

### 6.7 本次检索与核验方法（可复用）

我做的事：

1. 用搜索引擎找线索，再打开**一手页面**核对原文。
2. 对 CS Academy 不只读介绍，而是**用无头浏览器实际点击五个模式**、抓面板文案、生成 markup。
3. 对候选链接做 HTTP 状态检查（200/202/403/超时），区分“链接死了”和“站点反爬”。
4. 对论文只核对出版信息（期刊/会议/年份/页码），没有逐篇下载 PDF。
5. 对 GitHub 项目看仓库是否存在、README 是否与文档一致；本次 GitHub 直连多次超时，所以仓库类条目多标为 `—`（未单独核验），使用前请自己点开确认。

局限（写论文/做选型时请自行复核）：

- CS Academy 的 markup 是**观察 + 第三方实现交叉**得到的，不是官方规范。
- 没有测试移动端/触摸手势；CS Academy 的触摸行为未验证。
- 没有验证 CS Academy 当前的节点数上限（2016 年公告说 30）。
- 论文的 DOI/页码以出版记录为准，引用前请再查一次。
- Algorithm Visualizer 在本机 TLS 握手失败，未能确认当前可用性。

---

## 7. 替代产品：不想从零写时可以看什么

| 产品 | 能借鉴什么 | 不能做什么/风险 |
|---|---|---|
| **CS Academy** | 五模式、文本优先、固定点、Markup | 无源码、无 API；账号/提交功能有停摆报告 |
| **GraphOnline** | 在线编辑 + 算法演示的完整闭环 | 闭源、广告；交互偏重 |
| **yEd** | 自动布局、导出、复杂图编辑 | 桌面软件，不能嵌入网页 |
| **Gephi** | 大图分析、社区发现、布局插件 | 重，非轻量编辑器 |
| **GraphvizOnline / Edotor** | DOT 即时渲染 | 只能看，不能交互编辑 |
| **wild-inter Graph Editor** | 教学向交互、CS Academy 格式兼容 | 单作者工具，长期维护未知 |
| **VisuAlgo** | 算法步进、讲解、测验 | 禁止 fork/镜像，不能作为代码基础 |
| **Algorithm Visualizer** | 算法动画框架 | 不是图编辑器；维护状态需确认 |
| **David Galles** | 经典算法可视化范式 | 界面老，偏演示 |

---

## 8. 风险与合规

1. **CS Academy 不是开源项目。** 可以学习交互、实现兼容格式，但不要抓取/复用它的前端资源；截图引用注意来源。
2. **Markup 格式没有官方规范。** 逆向实现要做“宽松解析 + 失败降级”，并在 UI 上标明兼容性。
3. **许可证**：
   - Cytoscape.js / G6 / Sigma / React Flow / d3 / dagre：MIT 或 ISC，宽松。
   - ELK / elkjs：EPL-2.0（弱 copyleft，修改其源码时注意义务）。
   - Graphviz：EPL-1.0。
   - OGDF：GPL 系，商业项目慎用。
   - yFiles：商业授权。
4. **学术引用**：论文中的算法（FR、Sugiyama、ForceAtlas2、Brandes–Köpf）在文档/论文里要引用原始出处。
5. **安全**：解析 `<Graph .../>` 这类内联 JS 数组时，**绝对不要 `eval`**；用 JSON5 或自写 tokenizer，限制输入长度。
6. **性能/移动端**：触摸没有 hover，`pointerdown` 的点击/拖拽阈值要更宽；大图必须走 Barnes-Hut/WebGL。

---

## 9. 建议的 14 天实现计划

| 天 | 目标 | 验收 |
|---|---|---|
| 1 | 定数据模型 + 边表解析 + 静态 Canvas 渲染 | 粘贴样例能出点/边 |
| 2 | 力导向 + 收敛/停帧 | 20 点图 3 秒内稳定，无 NaN |
| 3 | 拖拽 + 固定点 + 缩放平移 | 拖完不弹回；缩放以光标为中心 |
| 4 | Force/Draw/Edit/Delete 模式 | 两次点击能连边；删除正确 |
| 5 | 有向箭头、带权标签、多重边/自环 | 视觉正确、命中正确 |
| 6 | 文本双向同步 + 节点数 + 0/1-index | 改文本/改画布都不丢数据 |
| 7 | PNG + JSON/Markup 导出 | 重新导入位置不丢 |
| 8 | 撤销/重做 + 快捷键 | 连续 50 步可回退 |
| 9–10 | 树形布局 + dagre/ELK DAG 布局 | 树图不交叉；切换后冻结力学 |
| 11 | 配置面板（半径/边长/颜色） | 参数实时生效 |
| 12 | 测试（解析器/布局/交互） | 单测 + 截图回归 |
| 13 | 性能与边界（200/500 点） | 记录帧时间，必要时上 Barnes-Hut |
| 14 | 打磨：空状态、错误提示、文档 | 陌生人 5 分钟能上手 |

---

## 10. 关键参考（Top 8，按阅读顺序）

1. **CS Academy Graph Editor**（先玩 20 分钟，记录它每个模式的操作）— <https://csacademy.com/app/graph_editor/>
2. **d3-force 文档**（理解力模型与速度 Verlet；源码很短）— <https://d3js.org/d3-force>
3. **Fruchterman–Reingold 1991**（知道 `k^2/d` 与 `d^2/k` 的来历）— <https://doi.org/10.1002/spe.4380211102>
4. **Sugiyama 1981**（只读四阶段思想，不必啃公式）— <https://doi.org/10.1109/TSMC.1981.4308636>
5. **ELK 文档**（分层布局的工程化参数）— <https://eclipse.dev/elk/>
6. **MDN Canvas API**（DPR、路径、文本、导出）— <https://developer.mozilla.org/en-US/docs/Web/API/Canvas_API>
7. **Cytoscape.js 文档**（选型/迁移时看它怎么抽象图）— <https://js.cytoscape.org/>
8. **VisuAlgo 图页面**（观察“讲解 + 步进”的交互，不抄代码）— <https://visualgo.net/en/graphds>

书目补充：Di Battista et al. *Graph Drawing*（1998）、Tamassia *Handbook of Graph Drawing and Visualization*（2013）。

---

## 附录 A：参数速查

| 项 | 建议值 |
|---|---|
| 节点半径 | 18–20 px |
| 理想边长 | 120–150 px |
| 斥力系数 | 5k–20k |
| 弹簧强度 | 0.02–0.08 |
| 重力 | 0.005–0.03 |
| 阻尼 | 0.5–0.85 |
| 温度衰减 | 0.98–0.995 / 帧 |
| 收敛阈值 | α < 0.005 |
| 点击/拖拽判定 | 3–4 px |
| 边命中阈值 | 6–8 px |
| 撤销栈 | 50 步 |

## 附录 B：验收清单

- [ ] 粘贴一段真实题目输入，能正确识别表头/编号/权重
- [ ] 20–50 点图布局稳定，不抖、不 NaN、不飘散
- [ ] 拖拽松手后节点 fixed；单击能 fix/unfix
- [ ] Draw 模式两次点击能连边，点空白能取消
- [ ] Edit 模式能改标签和边权，回车提交
- [ ] Delete 模式删点自动删关联边
- [ ] 有向箭头方向正确；多重边不重叠；自环可见
- [ ] 缩放以光标为中心；适应画布不裁切
- [ ] 导出 PNG 白底高清；导出 JSON 再导入位置不丢
- [ ] 切换树形/DAG 布局后力学冻结，不弹回
- [ ] 撤销/重做覆盖增删改
- [ ] 输入框聚焦时快捷键不误触发
- [ ] 500 点图仍能操作（允许降帧），有性能记录
