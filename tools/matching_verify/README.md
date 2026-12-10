# matching_verify —— 一般图最大匹配验证脚本（2026-10 归档）

> 来源：原本分散在 `matching/implementation/{deepseek_tests,kimi_tests,deepseek_scratch}/`。
> 用途：2026-10 验证"AI 生成的 MV（Micali–Vazirani）实现"时写的验证 / 基准 / 最小化脚本。
> 现状：被验证的 `mv.cpp` 正确性不达标，已连同上千个调试产物打包到
> `matching/AI_MV_2026-10.zip` 并从工作区移除；**脚本作为"验证方法"保留**，不随代码一起删。

## 一、注意：这些脚本现在跑不起来

- 除 `analyze_seg*.py` 外，所有脚本都把被测程序路径写成
  `matching/implementation/mv.exe`（或经 `mvlib.ROOT` 拼出来），该文件已删除。
  要复跑：先解压 `matching/AI_MV_2026-10.zip`，重新编译 `mv.cpp` 到原路径。
- 外部依赖：`networkx`（用作 Edmonds blossom 交叉参照）。
- `analyze_seg*.py` 解析的是 debug 探针程序打印的 `[seg] ...` 行，
  那些探针（`probe_*.cpp`）同在被删清单里，单独运行没有输入。

## 二、留下的价值：三层 oracle

| 层次 | 实现 | 规模 | 特点 |
|---|---|---|---|
| 位掩码 DP 暴力 | `brute.py`、`mvlib.brute_force`、`quick_small.py` | n ≤ 22~26 | 真最优，金标准 |
| networkx blossom | `check_small.py`、`check_medium.py`、`fuzz_small.py` | 中大规模 | 现成库交叉参照 |
| 增广路自证 | `verify.py` | 任意 | **不依赖任何参照实现** |

`verify.py` 的思路最通用，值得抄进自己的库自测里：先验证"输出是一个合法匹配"
（对称、边确实存在、点不重复使用），再用穷举交替 DFS 找增广路——
**有增广路就说明不是最大匹配，没有才是最大**（Berge 定理）。这样连参照库都不需要。

## 三、清单

| 文件 | 原目录 | 作用 |
|---|---|---|
| `brute.py` | kimi_tests | 暴力最大匹配 + 匹配合法性校验（`validate` / `max_matching_size`），被下面几个 import |
| `gen.py` | kimi_tests | 图族生成器：ER 随机、网格、单三角形链、三三角形链，以及小规模特殊图 |
| `fuzz_small.py` | kimi_tests | 差分模糊测试：mv.exe 四个变体 vs networkx，失败时把最小反例写 `fuzz_min.txt` |
| `check_small.py` | kimi_tests | 小规模总校验（n ≤ 26 走暴力，其余走 networkx），全部通过才 exit 0 |
| `check_medium.py` | kimi_tests | 中等规模：ER / 网格 / 花密集三角形链 vs networkx |
| `check_p6113.py` | kimi_tests | 真实 OJ 数据 P6113（n=1000, m=2768，期望 500）跑四个变体并校验 |
| `bench.py` | kimi_tests | 复现 SEA 2017 实验：跑四个变体，从 stderr 抓 phases / augmentations / time，输出 `bench_results.csv` |
| `bench2.py` | kimi_tests | 上者的稳健版（容忍超时与预算耗尽），输出 `bench2_results.csv` |
| `debug_shrink.py` | kimi_tests | delta-debugging：把 P6113_4 缩到"与 networkx 结果不一致"的最小图 |
| `verify.py` | deepseek_tests | 独立方法验证：合法性 + 增广路自证（见上） |
| `mvlib.py` | deepseek_scratch | 公共库：`ROOT`/`EXE` 路径、`brute_force`、`check_valid`、三个图族生成器 |
| `findfail.py` / `findfail2.py` | deepseek_scratch | 随机搜索"mv 与参照结果不一致"的输入 |
| `shrink.py` | deepseek_scratch | 反对拍参照程序的最小化 |
| `test_small.py` / `test_medium.py` | deepseek_scratch | 基于 `mvlib` 的小/中规模回归测试 |
| `quick_small.py` | deepseek_scratch | 自带位掩码 DP 的快速小规模抽检（不依赖 mvlib） |
| `checkp.py` | deepseek_scratch | 读 `P6113_4.in`，校验指定输出文件的匹配数 |
| `timelarge.py` | deepseek_scratch | 大图计时 |
| `analyze_seg.py` / `analyze_seg2.py` | deepseek_scratch | 解析探针 `[seg]` 调试输出、找出 `E(e)/E(t)` 与期望值不符的位置 |

未归档（属"改代码"而非"验证"，留在 zip 里）：
`patch1..12.py`、`patch_rev.py`、`patch_below.py`（字符串打补丁改 mv.cpp）、
`add_comments.py`（注释注入）、`extract.py`（PDF 抽文本）、
`ref_mv_paper.py` / `ref_mv_soloviev.py`（另两份 Python 版 MV 参考实现）。

## 四、教训（给以后复用）

1. **三层 oracle 里两层是"两个 AI 互测"没有意义**：kimi 与 deepseek 的脚本都拿
   `networkx` 当参照，只有 `verify.py` 的增广路自证是真正独立的判据。
2. `check_small.py` 头部有一行自注：`ref_Edmonds_plain.cpp was evaluated and rejected:
   it hangs on a 5-cycle.` —— 参照实现本身也要先验证。
3. 只靠"能跑通模板数据"（P6113 期望 500）不足以说明正确：最终是
   "花密集"的小图反例推翻了实现。
