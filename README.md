
# Itai–Rodeh 2-Edge-Independent Spanning Trees (C++)

This project implements the **Itai–Rodeh** construction of **two edge-independent spanning trees (2-EISTs)** in undirected graphs, using a linear-time implementation of the **Even–Tarjan s–t numbering** algorithm.


| Graph | Overlay |
|:---:|:---:|
| ![SVG Icon 1](out_ist/G.svg) | ![SVG Icon 2](out_ist/overlay.svg) |

<!-- ![Description of image](out_ist/overlay.svg) ![Description of image](out_ist/overlay.svg) -->

Given an undirected graph \(G = (V, E)\) and a root vertex \(r \in V\), the code constructs two spanning trees \(S\) and \(T\) such that:

> For **every vertex** \(v\), the paths from \(r\) to \(v\) in \(S\) and \(T\) share **no edge**.

The code supports:

- **Single biconnected graphs** (2-vertex-connected),
- **General 2-edge-connected graphs** via biconnected (block) decomposition and stitching local trees,
- Verification that two given trees are:
  - spanning,
  - and **root→v edge-independent** for all vertices.

> ⚠️ This project focuses on **edge-independent spanning trees**, *not* vertex-independent spanning trees.  
> Input graphs must be **2-edge-connected** (no bridges). If a bridge is detected, the algorithm aborts.

---

## Contents

- [1. Theory overview](#1-theory-overview)
- [2. Project structure](#2-project-structure)
- [3. Build instructions](#3-build-instructions)
- [4. Input format](#4-input-format)
- [5. Usage](#5-usage)
  - [5.1 Building trees (`ir_build`)](#51-building-trees-ir_build)
  - [5.2 Verifying trees (`ir_verify`)](#52-verifying-trees-ir_verify)
- [6. End-to-end pipeline from raw graph (`run_full_pipeline.sh`)](#6-end-to-end-pipeline-from-raw-graph-run_full_pipelinesh)
- [7. Visualizing graphs and trees](#7-visualizing-graphs-and-trees)
- [8. Implementation details](#8-implementation-details)
  - [8.1 Graph representation](#81-graph-representation)
  - [8.2 Even–Tarjan s–t numbering (O(m+n))](#82-even–tarjan-s–t-numbering-omn)
  - [8.3 Itai–Rodeh 2-EIST in a single BiCC](#83-itai–rodek-2-eist-in-a-single-bicc)
  - [8.4 General 2-edge-connected graphs](#84-general-2-edge-connected-graphs)
  - [8.5 Verification](#85-verification)
- [9. Complexity & limitations](#9-complexity--limitations)
- [10. Testing](#10-testing)

---

## 1. Theory overview

### Edge-independent spanning trees

Given a root \(r\), two spanning trees \(S\) and \(T\) are **edge-independent** if for **every vertex** \(v\):

- The path \(P_S(r, v)\) in tree \(S\),
- And the path \(P_T(r, v)\) in tree \(T\),

share **no common edge**.

This is a useful structure for **fault-tolerant routing**: if an edge on one path fails, the other path still connects \(r\) to \(v\).

This project constructs such pairs of trees whenever the graph is **2-edge-connected** (no bridges).

> We do **not** enforce vertex-independence (no common internal vertices).  
> The code checks only **edge-disjointness** of root–v paths.

### s–t numbering

In a 2-vertex-connected graph with an edge \((s,t)\), an **s–t numbering** is a labelling \(g : V \to \{1, \dots, |V|\}\) such that:

- \(g(s) = 1\),
- \(g(t) = |V|\),
- For every \(v \notin \{s, t\}\), there exists:
  - a neighbor \(u\) with \(g(u) < g(v)\),
  - a neighbor \(w\) with \(g(w) > g(v)\).

Itai–Rodeh show that an s–t numbering yields two edge-independent spanning trees rooted at \(s\):

- **Tree S** (“low-parent tree”): each \(v\) chooses a parent with **smaller** number,
- **Tree T** (“high-parent tree”): each \(v\) chooses a parent with **larger** number,
- With a special rule for \(t\) so that the edge \((s,t)\) appears only in one of the trees.

This project uses a linear-time **Even–Tarjan** algorithm to compute s–t numberings.

---

## 2. Project structure

```text
.
├── CMakeLists.txt
├── run_full_pipeline.sh   # One-shot pipeline: BiCC extraction -> build -> IST -> verify -> visualize
├── visualize_ist.sh       # Graphviz-based visualization of BiCC + trees (S, T)
├── extract_largest_bicc.py# Python helper to extract largest BiCC from input graph
├── include
│   ├── graph.hpp          # Graph class (adjacency lists, label↔id mapping, loader)
│   ├── st_numbering.hpp   # Even–Tarjan s–t numbering API
│   └── eist.hpp           # 2-EIST construction APIs
├── src
│   ├── graph.cpp          # Graph implementation
│   ├── st_numbering.cpp   # Even–Tarjan s–t numbering (O(m+n))
│   └── eist.cpp           # Itai–Rodeh trees + 2EC block-based builder + checks
├── app
│   ├── ir_build.cpp       # CLI to build 2-EISTs, save edge lists
│   └── ir_verify.cpp      # CLI to verify two trees are spanning and edge-independent
└── tests
    ├── test_graph.cpp         # Basic graph tests
    ├── test_st_numbering.cpp  # s–t numbering tests (C5, K4, etc.)
    ├── test_eist.cpp          # Single-BiCC 2-EIST tests
    └── test_eist_2ec.cpp      # 2-edge-connected (multi-block) tests
````

---

## 3. Build instructions

Requirements:

* A C++17 compiler (e.g. `g++`, `clang++` / AppleClang).
* CMake ≥ 3.15.
* Python 3.x (for `extract_largest_bicc.py`).
* [Optional but recommended] Graphviz (`sfdp`, `twopi`) for visualization via `visualize_ist.sh`.

Build the C++ binaries:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

This produces:

* `build/ir_build`
* `build/ir_verify`
* `build/test_graph`
* `build/test_st_numbering`
* `build/test_eist`
* `build/test_eist_2ec`

---

## 4. Input format

All tools expect a **simple undirected edge list**:

* One edge per line: `u v`
* Lines starting with `#` are ignored as comments.
* `u` and `v` are integer labels (can be arbitrary, not necessarily 0..n-1).
* Self-loops are ignored, parallel edges are collapsed.

Example (`k4.txt`):

```text
# K4 on vertices 10, 11, 12, 13
10 11
10 12
10 13
11 12
11 13
12 13
```

Internally, the graph is relabelled to contiguous ids `0..n-1`, but all output (`ir_build`, `ir_verify`) uses the **original labels**.

---

## 5. Usage

### 5.1 Building trees (`ir_build`)

```bash
./build/ir_build <graph.txt> --root <root_label> [--out <dir>] [--quiet]
```

* `<graph.txt>` – edge list file for the graph.
* `--root <root_label>` – label of the root vertex (r) (in the same label space as in the file).
* `--out <dir>` – if provided, writes two files:

  * `<dir>/S_edges.txt`
  * `<dir>/T_edges.txt`
* `--quiet` – if given, suppresses printing the trees to stdout.

**What it does:**

1. Loads the graph from `<graph.txt>`.
2. Checks if the graph has a **bridge**:

   * If yes → prints an error and exits (no 2-EISTs exist).
3. Tries the **single-BiCC fast path**:

   * Assumes the graph is one biconnected component.
   * Uses Even–Tarjan s–t numbering + Itai–Rodeh construction.
4. If that fails, runs the **general 2-edge-connected builder**:

   * Biconnected decomposition,
   * Block tree,
   * Local s–t numbering + Itai–Rodeh per block,
   * Stitch to global trees.
5. Verifies internally that **both trees are spanning** and **root→v paths are edge-disjoint**.
6. If `--out` is given, writes:

   * `S_edges.txt` – one `parent child` edge per line for tree S,
   * `T_edges.txt` – same for tree T.

Example:

```bash
# Build 2-EISTs on a C5, root at vertex 0, and write edge lists to out_c5/
./build/ir_build c5.txt --root 0 --out out_c5

# Same but without printing trees to stdout:
./build/ir_build c5.txt --root 0 --out out_c5 --quiet
```

Output directory `out_c5/`:

```text
out_c5/
├── S_edges.txt
└── T_edges.txt
```

Each line is `parent child` in terms of **original labels**.

---

### 5.2 Verifying trees (`ir_verify`)

```bash
./build/ir_verify <graph.txt> <S_edges.txt> <T_edges.txt> --root <root_label>
```

* `<graph.txt>` – original edge list.
* `<S_edges.txt>` – edge list of tree S from `ir_build` (or another source).
* `<T_edges.txt>` – edge list of tree T.
* `--root <root_label>` – label of the root vertex.

**Checks performed:**

1. Both S and T are **spanning trees**:

   * Exactly (n-1) edges,
   * Connected when interpreted via parent pointers,
   * No cycles (parent chains from every vertex end at root).
2. For every vertex (v):

   * Path (P_S(r, v)) in S,
   * Path (P_T(r, v)) in T,
     share **no common undirected edge**.

On success:

```text
[OK] Both are spanning trees and root->v paths are edge-disjoint for all vertices.
```

On failure, it reports which property failed.

Example:

```bash
./build/ir_build big_bicc.txt --root 3466 --out out_big --quiet
./build/ir_verify big_bicc.txt out_big/S_edges.txt out_big/T_edges.txt --root 3466
```

---

## 6. End-to-end pipeline from raw graph (`run.sh`)

Raw graphs are often **not** 2-vertex-connected. This repo includes a one-shot script to go from a raw graph to:

* largest BiCC,
* constructed 2-EISTs,
* verification,
* and SVG visualizations.

### 6.1 One-shot command

```bash
chmod +x run.sh visualize_ist.sh

# Basic mode
./run.sh input.txt

# Skip visualization (e.g., on a cluster / headless)
./run.sh input.txt --no-viz
```

Where:

* `input.txt` is the original undirected graph (edge list, as in section 4).
* The script creates:

  * `Graph.txt` – largest biconnected component (BiCC) extracted from `input.txt`.
  * `out_ist/` – directory containing:

    * `out.txt` – textual output from `ir_build` (including S/T blocks),
    * `S_edges.txt`, `T_edges.txt` – extracted tree edge lists,
    * `G.svg`, `S.svg`, `T.svg`, `overlay.svg` (if visualization is enabled).

### 6.2 What `run.sh` does

High-level steps:

1. **Extract largest BiCC**

   Uses the Python helper:

   ```bash
   python3 extract_largest_bicc.py --in "$INPUT_GRAPH" --out Graph.txt
   ```

   to compute and write the largest biconnected component to `Graph.txt`.

2. **Build the project**

   ```bash
   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build -j
   ```

3. **Select root node**

   Picks the **first vertex label** that appears in `Graph.txt` as the root:

   ```bash
   ROOT=$(awk 'NF>=2 {print $1; exit}' Graph.txt)
   ```

4. **Run Itai–Rodeh builder**

   ```bash
   ./build/ir_build Graph.txt "$ROOT" > out_ist/out.txt
   ```

5. **Extract `S_edges.txt` and `T_edges.txt`**

   Using simple `awk` filters on the structured output of `ir_build`:

   ```bash
   # Tree S
   awk '/^== Tree S/{flag=1;next}/^== Tree T/{flag=0} flag && !/^==/ {print}' \
     out_ist/out.txt > out_ist/S_edges.txt

   # Tree T
   awk '/^== Tree T/{flag=1;next} flag && !/^==/ {print}' \
     out_ist/out.txt > out_ist/T_edges.txt
   ```

6. **Verify edge-independent spanning trees**

   ```bash
   ./build/ir_verify Graph.txt out_ist/S_edges.txt out_ist/T_edges.txt --root "$ROOT"
   ```

7. **Visualize (optional)**

   If not run with `--no-viz`, the script calls:

   ```bash
   ./visualize_ist.sh Graph.txt "$ROOT" out_ist
   ```

   which produces SVGs for:

   * BiCC overlay on the original graph,
   * S and T individually,
   * and S/T overlaid on the original graph with the root highlighted.

---

## 7. Visualizing graphs and trees

Visualization is handled by the helper script **`visualize_ist.sh`**, which wraps Graphviz and is designed to be more friendly for large graphs (e.g., SNAP Amazon) by sampling edges before layout.

### 7.1 Using `visualize_ist.sh` directly

`run.sh` calls this for you, but you can also run it manually:

```bash
# Assume:
#   Graph.txt      – BiCC you want to visualize
#   input.txt      – original full graph, in the parent directory of OUT
#   S_edges.txt,
#   T_edges.txt    – tree edge lists in OUT
#   ROOT           – root vertex label

chmod +x visualize_ist.sh
./visualize_ist.sh Graph.txt "$ROOT" out_ist
```

This generates (inside `out_ist/`):

* `G.svg` – overlay of BiCC (`Graph.txt`) on top of `input.txt`.
* `S.svg` – radial layout of Tree S (red).
* `T.svg` – radial layout of Tree T (blue).
* `overlay.svg` – S (red) and T (blue) overlaid on `input.txt`, root highlighted in gold.

### 7.2 Large-graph behaviour (sampling)

For very large graphs, drawing *all* edges with `sfdp` can be too slow or unstable. The script therefore samples edges, with configurable caps:

* `MAX_BG_EDGES` – max edges from `input.txt` used as background.
* `MAX_BICC_EDGES` – max edges from `Graph.txt` used as BiCC foreground.
* `MAX_TREE_EDGES` – max edges drawn from each of `S_edges.txt` / `T_edges.txt`.
* `LAYOUT_MAXITER` – maximum iterations for `sfdp`.

You can override these via environment variables:

```bash
export MAX_BG_EDGES=80000
export MAX_BICC_EDGES=80000
export MAX_TREE_EDGES=40000
export LAYOUT_MAXITER=200

./visualize_ist.sh Graph.txt "$ROOT" out_ist
```

If you do nothing, the script uses built-in defaults that should work decently on a laptop for mid/large graphs.

> If you prefer fully manual control (custom DOT styles, etc.), you can still generate your own `.dot` files and call `sfdp`/`dot` directly, similar to the snippets in the original README.

---

## 8. Implementation details

### 8.1 Graph representation

`Graph` (in `graph.hpp/.cpp`) provides:

* `int n() const` – number of vertices.
* `const std::vector<int>& nbrs(int v) const` – adjacency list for vertex `v`.
* `static Graph from_edge_list_stream(std::istream&)` – loader:

  * ignores comments (`# ...`),
  * ignores self-loops,
  * collapses parallel edges,
  * maps original labels → internal ids `0..n-1`.
* `const std::vector<int>& id2lab() const` – internal id → original label mapping.

### 8.2 Even–Tarjan s–t numbering (O(m+n))

API (in `st_numbering.hpp`):

```cpp
std::optional<std::vector<int>>
st_numbering_even_tarjan(const Graph& G, int s, int t);
```

Key points:

* Uses an **iterative DFS** from `s` to compute:

  * `pre[v]` – preorder index,
  * `low[v]` – vertex index of the lowest reachable ancestor,
  * `parent[v]` – DFS tree parent.
* Makes sure `t` is the **first neighbor** of `s` in the adjacency list (as required by the original algorithm).
* Builds a doubly-linked list `L` and a `sign[v] ∈ {−1, +1}`:

  * Start with `L = [s, t]`, `sign[s] = −1`, `sign[t] = +1`.
  * Process vertices in preorder (excluding s, t):

    * Let `p = parent[v]`, `lv = low[v]`, `sgn = sign[lv]`.
    * If `sgn == −1`: insert `v` **before** `p`, and set `sign[p] = +1`.
    * If `sgn == +1`: insert `v` **after** `p`, and set `sign[p] = −1`.
* Assign numbers along `L`: `stnum[v] = 1..n`.
* Validates s–t numbering:

  * `stnum[s] == 1`, `stnum[t] == n`,
  * every internal vertex has both a lower and higher numbered neighbor.

If any check fails, returns `std::nullopt`.

This function is used:

* on the **entire graph** in the single-BiCC case,
* on each **block induced subgraph** in the 2-edge-connected builder.

### 8.3 Itai–Rodeh 2-EIST in a single BiCC

`build_two_eist_itai_rodeh(const Graph& G, int r)`:

1. For each neighbor `t` of `r`:

   * Call `st_numbering_even_tarjan(G, r, t)`.
   * If it returns a full numbering `g` (no zeros) on all vertices:

     * Use Itai–Rodeh rules to build two parent arrays:

       * **Tree S** (low-parent): each `v ≠ r` picks a neighbor `u` with `g[u] < g[v]`, except `t` cannot pick `r`.
       * **Tree T** (high-parent): `t` picks `r`, all other `v` pick neighbor `w` with `g[w] > g[v]`.
     * Verify:

       * both parent arrays define spanning trees,
       * root→v paths are edge-disjoint.
2. Return the first successful pair of trees, or `std::nullopt` if none.

### 8.4 General 2-edge-connected graphs

`build_two_eist_2ec(const Graph& G, int r)`:

1. Run a **bridge-finding DFS**:

   * If any bridge found → return `std::nullopt`.
2. Compute **biconnected components (blocks)** using Tarjan’s algorithm:

   * `B.V[bi]` – vertex set of block `bi`.
   * `blocks_of_vertex[v]` – list of blocks containing `v`.
   * `root_block` – any block containing `r`.
3. Construct a **block adjacency graph**:

   * Two blocks are adjacent if they share a vertex (articulation).
   * Run BFS from `root_block`:

     * For each child block `bj`, record:

       * its parent block `bi`,
       * the articulation vertex `parent_art[bj]` connecting them.
4. Initialize global parents `parS`, `parT` to −2 (unset).
5. For each block `bi` in BFS order:

   * Local root `s`:

     * if `bi == root_block` → `s = r`,
     * else → `s = parent_art[bi]`.
   * Build the **induced subgraph** `H` on `B.V[bi]`.
   * Choose a neighbor `t` of `s` in `H`.
   * Run `st_numbering_even_tarjan(H, s, t)`.
   * Build **local** S and T in `H` using Itai–Rodeh.
   * Map local parents back to global ids, and write into `parS`, `parT`:

     * For articulation vertices, do **not overwrite** parents already set by parent blocks.
6. After all blocks:

   * Check no parent remains −2.
   * Verify:

     * both `parS` and `parT` are spanning trees rooted at `r`,
     * root→v paths are edge-disjoint.

### 8.5 Verification

Two layers:

1. **Internal checks** inside `build_two_eist_*`:

   * `is_spanning_tree(G, r, parent)`:

     * parent validity,
     * exactly (n−1) edges,
     * parent chains reach root without cycles.
   * `root_to_v_edge_disjoint(G, r, parS, parT)`:

     * for each vertex v, build the set of edges on S path and check no edge repeats on T path.

2. **External CLI**: `ir_verify` (same logic, using input files).

---

## 9. Complexity & limitations

* **Time complexity:**

  * Even–Tarjan s–t numbering: **O(m + n)**.
  * Bridge detection: **O(m + n)**.
  * Biconnected decomposition: **O(m + n)**.
  * Itai–Rodeh parent selection + verification: **O(m + n)**.
  * Overall: **O(m + n)**.

* **Space complexity:**

  * Linear in (n + m) for adjacency lists, DFS arrays, parent arrays, etc.

* **Limitations:**

  * Graph must be **2-edge-connected** to admit two edge-independent spanning trees.
  * Project guarantees **edge**-independence, not vertex-independence.
  * DFS implementations are iterative in the s–t numbering (to avoid recursion limits); other DFSs can be made iterative if needed for extremely large graphs.

---

## 10. Testing

After building:

```bash
# Graph module tests
./build/test_graph

# s–t numbering tests (C5, K4, wheel, etc.)
./build/test_st_numbering

# Itai–Rodeh EIST tests on single BiCCs
./build/test_eist

# General 2-edge-connected graphs (multi-block)
./build/test_eist_2ec
```

All tests should report:

```text
[OK] <N> tests passed
```
---
<!-- If you use this in a report or viva, the key points to emphasize are:

* Linear-time **Even–Tarjan s–t numbering**,
* Itai–Rodeh low-/high-parent construction of two trees,
* Extension from **single BiCC** to **general 2-edge-connected graphs** via block decomposition,
* Explicit **edge-independence verification** with a separate tool (`ir_verify`),
* And an end-to-end pipeline (`run_full_pipeline.sh`) that turns a raw graph into verified 2-EISTs plus visualizations.

``` -->
<!-- ``` -->
