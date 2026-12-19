<div class="hero">
  <p class="eyebrow">GRAPH · C++20 · ALGORITHMS</p>
  <h1>图论笔记与<br />工程实践</h1>
  <p class="intro">从一个 Graph 类出发，记录算法原理、实现取舍与调试过程。这里既是项目文档，也是持续生长的学习博客。</p>
  <p class="hero-actions">
    <a class="button primary" href="#/Project%20Diary">阅读项目日记</a>
    <a class="button secondary" href="https://github.com/ningmengkuang/graph">查看源码 ↗</a>
  </p>
</div>

## 从这里开始

<div class="card-grid">
  <a class="note-card" href="#/Graph%20Visualization">
    <span class="card-label">RESEARCH</span>
    <strong>图可视化</strong>
    <span>从交互原型到力导向布局，整理一份可落地的自研技术地图。</span>
  </a>
  <a class="note-card" href="#/Python%20OOP">
    <span class="card-label">LANGUAGE</span>
    <strong>Python 面向对象</strong>
    <span>不只罗列语法，重点解释机制、适用场景和常见陷阱。</span>
  </a>
  <a class="note-card" href="#/TO-DO">
    <span class="card-label">ROADMAP</span>
    <strong>项目路线图</strong>
    <span>对齐代码事实与课程目标，记录当前缺口、优先级和完成判据。</span>
  </a>
</div>

## 笔记与项目

| 页面 | 内容 |
| --- | --- |
| [项目日记](Project%20Diary.md) | 开发过程中的尝试、问题与结论 |
| [文章索引](posts/README.md) | 独立文章入口与写作说明 |
| [图可视化](Graph%20Visualization.md) | CS Academy 式编辑器的调研与实现指南 |
| [Python OOP](Python%20OOP.md) | Python 面向对象机制清单与落地写法 |
| [TO-DO](TO-DO.md) | 算法路线图、任务卡与项目风险 |
| [代码规范](Code%20Style%20Standard.md) | 本项目的 C++20 编码约定 |

## 项目速览

这是一个小型 C++20 图算法工具库：统一的 <code>Graph</code> 表示配合 <code>GraphAlgorithms</code> 算法层，当前包含连通性、欧拉路径、最短路径和最小生成树等实现。

~~~powershell
powershell -ExecutionPolicy Bypass -File test_all.ps1
~~~

退出码为 <code>0</code> 表示所有正确性检查通过。完整接口、实现状态与已知限制见[仓库 README](https://github.com/ningmengkuang/graph#readme)。

## 写下一篇

从[文章模板](posts/template.md)开始，把一个问题写清楚：背景是什么、为什么这样做、如何验证，以及还有哪些限制。

<div class="site-footer">
  Built with Docsify v5 · 内容源于 Graph 项目的真实开发记录 ·
  <a href="https://github.com/ningmengkuang/graph/tree/main/doc">在 GitHub 上编辑</a>
</div>
