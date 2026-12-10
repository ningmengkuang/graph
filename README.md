# graph

A small C++20 graph algorithm toolkit: one `Graph` class for the representation, one
`GraphAlgorithms` layer for the algorithms.

Course project for *问题求解*. The roadmap, current status and known gaps live in
[doc/TO-DO.md](doc/TO-DO.md); coding rules live in [doc/Code Style Standard.md](doc/Code%20Style%20Standard.md).

## Build and test

```
powershell -ExecutionPolicy Bypass -File test_all.ps1
```

Exit code `0` means every correctness check passed. Takes about 20 s (the SSSP verifier
includes scaling benchmarks). Toolchain: `g++ (GCC) 14.2`, `-std=c++20`. Each verifier
under `tools/` is a single translation unit that includes the library sources directly, so
no separate build system is needed yet. Objects land in `build/`, which is not tracked.

## Files

| File | Responsibility |
| --- | --- |
| `graph.h` / `graph.cpp` | `Graph<edge_type>`: vertex/edge sets, adjacency list, add/query, induced subgraphs, Tarjan cut vertices / bridges / SCC |
| `graph_algorithms.h` / `graph_algorithms.cpp` | `GraphAlgorithms<edge_type>`: bipartite test, Euler trail, blocks (stub), planarity (stub), Dijkstra, Prim |
| `FibHeap.h` | Fibonacci heap with `decrease_key`; backs the `*_fib_heap` variants |
| `polynomial.h` / `polynomial.cpp` | Modular polynomial arithmetic (different module, in progress, not part of the graph roadmap) |
| `tools/sssp_verify/` | SSSP verifier: hand-made cases + random cross-check + size scaling |
| `tools/mst_verify/` | MST verifier: hand-made cases + random cross-check against Kruskal + weight-type variants |
| `test_all.ps1` | Builds and runs every verifier, aggregates the exit code |
| `doc/` | Roadmap (`TO-DO.md`), code style, notes |

Source files and headers stay flat on purpose: directories are only introduced when the
file count forces it.

## Interface

Status: ✅ implemented and verified, 🚧 stub / half-finished, ⬜ not implemented.

| Member | Signature | Notes | Status | Textbook |
| --- | --- | --- | --- | --- |
| `Graph::add_vertex` | `int add_vertex(int x)` | vertex ids are `0 < x <= 2e5+3`; returns the vertex count | ✅ | §1.2 |
| `Graph::add_edge` | `void add_edge(int u, int v)` | undirected; self-loops ignored; **cannot build a directed graph yet** | ✅ | §1.2 |
| `Graph::add_edge` | `void add_edge(int u, int v, weight_type w)` | weighted graphs only (`requires` clause) | ✅ | §6.1 |
| `Graph::edge_count` / `degree` / `edge_multiplicity` | — | `edge_count()` is `_e.size()/2`, i.e. undirected-only semantics | ✅ | §1.2 |
| `Graph::vertex_induced_subgraph` / `edge_induced_subgraph` | — | edge ids are not preserved in the result | ✅ | §1.4 |
| `Graph::find_cut_vertex` | `std::vector<int>` | recursive Tarjan, O(V+E); deep chains can overflow the stack | ✅ | §2.2 |
| `Graph::find_cut_edge` | `std::vector<std::pair<int,int>>` | one direction of each bridge | ✅ | §2.2 |
| `Graph::find_scc` | `std::vector<std::vector<int>>` | recursive Tarjan, O(V+E); needs a directed build entry to be meaningfully testable | ✅ | §7.3 |
| `GraphAlgorithms::is_bipartite` | `bool` | 2-colouring, O(V+E) | ✅ | §3.2 |
| `GraphAlgorithms::euler_trail` | `std::vector<int>` | Hierholzer, recursive; returns an empty vector when no trail exists | ✅ | §3.3 |
| `GraphAlgorithms::blocks` | `std::vector<std::vector<std::pair<int,int>>>` | currently returns an empty vector | 🚧 | §4.1 |
| `GraphAlgorithms::planarity_test_ht` | `bool` | stub; see the roadmap for the planned replacement | 🚧 | §10.1 |
| `GraphAlgorithms::sssp` | `std::vector<weight_type> sssp(int s)` | non-negative weights only, lazy-deletion binary heap, O(m log m); unreachable = `-1` | ✅ | §6.1 |
| `GraphAlgorithms::sssp_fib_heap` | `std::vector<weight_type> sssp_fib_heap(int s)` | O(m + n log n) amortized; larger constants, wins only on dense graphs | ✅ | §6.1 |
| `GraphAlgorithms::minimum_spanning_tree` | `weight_type` | Prim, binary heap; covers the start vertex's component only | ✅ | §6.2 |
| `GraphAlgorithms::mst_fib_heap` | `weight_type` | Prim, Fibonacci heap; starts at the smallest vertex id | ✅ | §6.2 |

## Known limitations

- Undirected graphs only: `add_edge` always creates a pair of anti-parallel edges.
- Weight types must be signed (`-1` encodes "unreachable") and must be explicitly
  instantiated; only `unweighted_edge_type` and `weighted_edge_type<long long>` exist today.
- Vertex ids are sparse (`1 .. 2e5+3`); a dense-matrix backend would need renumbering first.
- Recursive Tarjan (cut vertices, bridges, SCC, Euler) is not stack-simulated.
- Negative weights and negative cycles are not supported.

## Examples

Runnable examples: [tools/sssp_verify/sssp_test.cpp](tools/sssp_verify/sssp_test.cpp) and
[tools/mst_verify/mst_test.cpp](tools/mst_verify/mst_test.cpp) both show graph construction
plus verification.

<!-- TODO(M5): add three minimal snippets here — shortest path, MST, planarity. -->

## Provenance

The author's declaration. Every source file also starts with a one-line `Source:` marker.

- **Own work** — `graph.*`, `graph_algorithms.*`, `FibHeap.h`, `polynomial.*`, all files
  under `tools/`.
- **Implemented from published algorithms** (algorithm is public knowledge, code is
  written here): Tarjan 1972 for cut vertices, bridges and SCC; Dijkstra 1959 and
  Fredman–Tarjan 1987 for the two priority-queue variants; Prim 1957; Hierholzer 1873;
  the Hopcroft–Tarjan planarity stub follows Hopcroft–Tarjan 1974.
- **Adapted from third-party code** — none.
- Reference material (BGL, LEMON) is kept outside this repository and was never copied
  into it; lessons drawn from it are limited to API design. GPL/AGPL sources are read-only.

<!-- TODO(owner): confirm the Source: line of each file before the first push. -->

## Reference

1. Combinatorial Optimization by Bernhard Korte and Jens Vygen.
2. Introduction to Graph Theory by D.B. West.
3. CLRS.
4. 图论与算法 (程龚) — the chapter numbers in the interface table refer to this textbook.

## Repository conventions

- `theory_demo/` and `refs/` are local only (study artifacts and third-party sources) and
  are excluded by `.gitignore`; they never appear here.
- Source files and headers stay flat until the file count forces a reorganization.

