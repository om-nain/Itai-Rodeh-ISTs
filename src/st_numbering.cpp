#include "st_numbering.hpp"
#include <vector>
#include <list>
#include <optional>
#include <algorithm>

namespace ir {

std::optional<std::vector<int>>
st_numbering_even_tarjan(const Graph& G, int s, int t) {
    const int n = G.n();
    if (n == 0) return std::nullopt;
    if (s < 0 || s >= n || t < 0 || t >= n || s == t) return std::nullopt;

    // ---- 1. Copy adjacency so we can safely reorder neighbors of s ----
    std::vector<std::vector<int>> adj(n);
    for (int v = 0; v < n; ++v) {
        adj[v] = G.nbrs(v);  // copy (Graph might keep its own ordering)
    }

    // Ensure {s, t} is an edge
    {
        bool found = false;
        for (int w : adj[s]) {
            if (w == t) { found = true; break; }
        }
        if (!found) {
            // (s,t) not an edge in this graph / block
            return std::nullopt;
        }
    }

    // ---- 2. Reorder adjacency of s so that t is the first neighbor ----
    {
        auto &nbrs = adj[s];
        auto it = std::find(nbrs.begin(), nbrs.end(), t);
        if (it != nbrs.end() && it != nbrs.begin()) {
            std::swap(nbrs[0], *it);
        }
    }

    // ---- 3. Iterative DFS from s to compute pre, low, parent ----
    std::vector<int> pre(n, 0);    // preorder number
    std::vector<int> low(n, -1);   // vertex index of lowpoint
    std::vector<int> parent(n, -1);

    struct Frame {
        int v;
        int parent;
        std::size_t next_idx;
    };

    std::vector<Frame> stack;
    stack.reserve(n);
    int time_counter = 0;

    stack.push_back({s, -1, 0});

    while (!stack.empty()) {
        Frame &fr = stack.back();
        int v = fr.v;
        int p = fr.parent;

        if (pre[v] == 0) {
            pre[v] = ++time_counter;
            low[v] = v;       // low(v) starts as v (store vertex index)
            parent[v] = p;
        }

        if (fr.next_idx < adj[v].size()) {
            int w = adj[v][fr.next_idx++];

            if (w == p) {
                // skip edge back to parent
                continue;
            }
            if (pre[w] == 0) {
                // Tree edge v -> w
                stack.push_back({w, v, 0});
            } else {
                // Back/cross edge to an ancestor: update low[v]
                if (pre[w] < pre[v]) {
                    if (pre[low[v]] == 0 || pre[w] < pre[low[v]]) {
                        low[v] = w;
                    }
                }
            }
        } else {
            // Finished exploring v; propagate low[v] upward
            stack.pop_back();
            if (p != -1) {
                if (low[p] == -1 || pre[low[v]] < pre[low[p]]) {
                    low[p] = low[v];
                }
            }
        }
    }

    // We require this graph to be exactly one (s,t)-block:
    // DFS from s must visit all vertices.
    if (time_counter != n) {
        return std::nullopt;
    }

    // ---- 4. Invert pre[] to get vertices in preorder ----
    std::vector<int> order(time_counter + 1, -1); // index 1..time_counter
    for (int v = 0; v < n; ++v) {
        if (pre[v] > 0) {
            order[pre[v]] = v;
        }
    }

    // ---- 5. Tarjan's st-numbering using list L (Even–Tarjan algorithm) ----
    std::list<int> L;
    std::vector<std::list<int>::iterator> pos(n);
    std::vector<int> sign(n, 0);   // -1 = minus, +1 = plus

    // Initial list: [s, t]
    L.push_back(s);
    pos[s] = L.begin();
    sign[s] = -1;  // s gets "minus"

    L.push_back(t);
    auto it_t = std::next(L.begin());
    pos[t] = it_t;
    sign[t] = +1;  // t gets "plus"

    // Process vertices in preorder, skipping s and t
    for (int k = 1; k <= time_counter; ++k) {
        int v = order[k];
        if (v == -1) continue;
        if (v == s || v == t) continue;

        int p = parent[v];
        if (p == -1) continue; // should only happen for s

        int lv = low[v];
        int sgn = sign[lv];
        if (sgn == 0) {
            // Very unlikely in a proper block; default to "minus"
            sgn = -1;
        }

        auto itParent = pos[p];
        if (sgn == -1) {
            // insert v BEFORE p in L
            auto itNew = L.insert(itParent, v);
            pos[v] = itNew;
            sign[p] = +1;
        } else {
            // sign(low(v)) == +1: insert v AFTER p in L
            auto itNext = std::next(itParent);
            auto itNew = L.insert(itNext, v);
            pos[v] = itNew;
            sign[p] = -1;
        }
    }

    // ---- 6. Assign st-numbers from 1..n according to list L ----
    std::vector<int> stnum(n, 0);
    int num = 1;
    for (int v : L) {
        stnum[v] = num++;
    }

    // ---- 7. Validate s–t numbering property (defensive check) ----
    if (stnum[s] != 1 || stnum[t] != n) {
        return std::nullopt;
    }
    for (int v = 0; v < n; ++v) {
        if (v == s || v == t) continue;
        bool hasSm = false, hasLg = false;
        for (int w : G.nbrs(v)) {
            if (stnum[w] < stnum[v]) hasSm = true;
            if (stnum[w] > stnum[v]) hasLg = true;
        }
        if (!(hasSm && hasLg)) {
            return std::nullopt;
        }
    }

    return stnum;
}

} // namespace ir

















// #include "st_numbering.hpp"
// #include <vector>
// #include <stack>
// #include <algorithm>
// #include <optional>
// #include <unordered_set>
// #include <deque>

// namespace ir {

// // ---------- Helpers: biconnected components (Tarjan) ----------

// struct Edge { int u, v; };

// static bool is_edge(const Graph& G, int a, int b) {
//     for (int x : G.nbrs(a)) if (x == b) return true;
//     return false;
// }

// static void dfs_biconnected(
//     const Graph& G,
//     int u, int parent,
//     int& time,
//     std::vector<int>& disc,
//     std::vector<int>& low,
//     std::vector<int>& parent_of,
//     std::stack<Edge>& estack,
//     std::vector<std::vector<int>>& components_vertices,
//     std::vector<std::vector<Edge>>& components_edges)
// {
//     disc[u] = low[u] = ++time;
//     for (int v : G.nbrs(u)) {
//         if (disc[v] == 0) {
//             parent_of[v] = u;
//             estack.push({u, v});
//             dfs_biconnected(G, v, u, time, disc, low, parent_of, estack,
//                             components_vertices, components_edges);
//             low[u] = std::min(low[u], low[v]);

//             if (low[v] >= disc[u]) {
//                 // Pop edges to form one biconnected component
//                 std::vector<Edge> compE;
//                 std::unordered_set<int> verts;
//                 while (!estack.empty()) {
//                     Edge e = estack.top(); estack.pop();
//                     compE.push_back(e);
//                     verts.insert(e.u); verts.insert(e.v);
//                     if ((e.u == u && e.v == v) || (e.u == v && e.v == u)) break;
//                 }
//                 components_edges.push_back(std::move(compE));
//                 components_vertices.emplace_back(verts.begin(), verts.end());
//             }
//         } else if (v != parent && disc[v] < disc[u]) {
//             // back-edge (to ancestor)
//             estack.push({u, v});
//             low[u] = std::min(low[u], disc[v]);
//         }
//     }
// }

// // Return the vertex set of the (s,t)-block, or empty if (s,t) not in any block.
// static std::vector<int> st_block_vertices(const Graph& G, int s, int t) {
//     std::vector<std::vector<int>> compsV;
//     std::vector<std::vector<Edge>> compsE;

//     int n = G.n();
//     std::vector<int> disc(n, 0), low(n, 0), parent_of(n, -1);
//     std::stack<Edge> estack;
//     int tim = 0;

//     for (int i = 0; i < n; ++i) if (disc[i] == 0) {
//         dfs_biconnected(G, i, -1, tim, disc, low, parent_of, estack, compsV, compsE);
//         // leftover edges form a component
//         if (!estack.empty()) {
//             std::unordered_set<int> verts;
//             std::vector<Edge> compE;
//             while (!estack.empty()) {
//                 Edge e = estack.top(); estack.pop();
//                 compE.push_back(e);
//                 verts.insert(e.u); verts.insert(e.v);
//             }
//             if (!compE.empty()) {
//                 compsE.push_back(std::move(compE));
//                 compsV.emplace_back(verts.begin(), verts.end());
//             }
//         }
//     }

//     // Find component that contains both s and t AND the edge (s,t)
//     // Note: In a simple graph, the (s,t)-block must contain s,t and an st-path; we
//     // also require (s,t) to be an edge (as per Itai–Rodeh).
//     if (!is_edge(G, s, t)) return {}; // must be an edge

//     for (size_t idx = 0; idx < compsV.size(); ++idx) {
//         const auto& V = compsV[idx];
//         bool has_s = std::find(V.begin(), V.end(), s) != V.end();
//         bool has_t = std::find(V.begin(), V.end(), t) != V.end();
//         if (!has_s || !has_t) continue;

//         // Ensure this block is truly 2-vertex-connected:
//         // In biconnected decomposition, each "block" here is a bicomponent.
//         // If s and t are both in it, accept.
//         return V;
//     }
//     return {};
// }

// // ---------- A simple, correct st-numbering via incremental insertion ----------
// // Idea: Maintain an order L (deque) starting [s, t]. Repeatedly insert an
// // unplaced vertex v between two already-placed neighbors that appear in L
// // in left-to-right order. In a 2-vertex-connected graph with edge (s,t),
// // such a vertex always exists until all are placed.
// // Complexity: O(n^2 + m) with simple scans; good for Step 2 and tests.

// // ---------- Build an s–t numbering via an open-ear decomposition ----------
// // Start with L = [s, t]. Repeatedly find an ear: a path whose endpoints are in
// // the already-placed set P and whose internal vertices are all unplaced.
// // Insert the internal vertices of the ear between its endpoints in L.
// //
// // Implementation detail:
// // We find one ear per round using a BFS that runs only over *unplaced* vertices,
// // “anchored” at the boundary of P. The BFS tracks, for each discovered vertex,
// // which placed endpoint it originated from (orig[]). When we reach an unplaced
// // vertex y that has a neighbor q in P with q != orig[y], we’ve found an ear
// // from orig[y] to q through the unplaced chain that led to y.

// static std::optional<std::vector<int>>
// simple_st_numbering_on_block(const Graph& G, int s, int t, const std::vector<int>& blockV) {
//     const int n = G.n();

//     // Mark vertices of the (s,t)-block
//     std::vector<char> inB(n, 0);
//     for (int v : blockV) inB[v] = 1;

//     // Position array in the current order L; -1 means "not yet placed"
//     std::vector<int> pos(n, -1);
//     std::deque<int> L;
//     L.push_back(s);
//     L.push_back(t);
//     pos[s] = 0; pos[t] = 1;

//     // Unplaced set size
//     int remaining = 0;
//     for (int v : blockV) if (v != s && v != t) ++remaining;

//     // Helper: insert a *sequence* of internal vertices right after index li in L.
//     auto insert_after = [&](int li, const std::vector<int>& seq) {
//         std::deque<int> L2;
//         int idx = 0;
//         for (int x : L) {
//             L2.push_back(x);
//             if (idx == li) {
//                 for (int v : seq) L2.push_back(v);
//             }
//             ++idx;
//         }
//         L.swap(L2);
//         int j = 0;
//         for (int x : L) pos[x] = j++;
//     };

//     // Build set P of placed vertices dynamically via pos[] checks.
//     // Repeat until we place every block vertex.
//     const int INF = -1;
//     std::vector<int> parent(n, INF), origin(n, INF);
//     std::vector<char> seen(n, 0);

//     while (remaining > 0) {
//         // Multi-source BFS over *unplaced* vertices, seeded from the boundary of P.
//         std::fill(parent.begin(), parent.end(), INF);
//         std::fill(origin.begin(), origin.end(), INF);
//         std::fill(seen.begin(),   seen.end(),   0);

//         std::deque<int> q;

//         // Seeds: for every edge (p, x) with p in P and x unplaced (inB && pos[x]==-1),
//         // push x with origin[x] = p and parent[x] = INF (marks boundary).
//         for (int p : L) {
//             for (int x : G.nbrs(p)) {
//                 if (!inB[x] || pos[x] != -1) continue; // not in block or already placed
//                 if (!seen[x]) {
//                     seen[x] = 1;
//                     origin[x] = p;
//                     parent[x] = INF; // boundary entry
//                     q.push_back(x);
//                 }
//             }
//         }

//     bool found = false;
//     int meet_type = 0;          // 1 = hit placed neighbor; 2 = two-fronts meet
//     int u_hit = -1, q_hit = -1; // for type 1: unplaced u, placed q!=origin[u]

//     int u1 = -1, u2 = -1;       // for type 2: two unplaced vertices with different origins (frontiers meet)

//     while (!q.empty() && !found) {
//         int u = q.front(); q.pop_front();

//         // Type-1 closure: reach a placed neighbor q != origin[u]
//         for (int qv : G.nbrs(u)) {
//             if (!inB[qv]) continue;
//             if (pos[qv] != -1 && qv != origin[u]) {
//                 meet_type = 1;
//                 u_hit = u; q_hit = qv;
//                 found = true;
//                 break;
//             }
//         }
//         if (found) break;

//         // Explore unplaced neighbors; also check Type-2 closure (two frontiers meet)
//         for (int v : G.nbrs(u)) {
//             if (!inB[v] || pos[v] != -1) continue; // skip non-block or already placed

//             if (!seen[v]) {
//                 seen[v]   = 1;
//                 origin[v] = origin[u];
//                 parent[v] = u;
//                 q.push_back(v);
//             } else {
//                 // Already seen from some frontier; if origins differ, we found an ear
//                 if (origin[v] != origin[u]) {
//                     meet_type = 2;
//                     u1 = u; u2 = v;
//                     found = true;
//                     break;
//                 }
//             }
//         }
//     }


//         if (!found) {
//             // Should not happen in a 2-vertex-connected block with edge (s,t).
//             return std::nullopt;
//         }

//         std::vector<int> chain; // internal vertices to insert (in left-to-right order)
//         int a = -1, b = -1;     // placed endpoints (must appear in current L)

//         if (meet_type == 1) {
//             // Type-1: origin[u_hit] ... u_hit  — q_hit
//             // Reconstruct chain from boundary(origin[u_hit]) to u_hit (unplaced only)
//             int cur = u_hit;
//             while (cur != INF) { chain.push_back(cur); cur = parent[cur]; }
//             std::reverse(chain.begin(), chain.end());
//             a = origin[u_hit];
//             b = q_hit;
//         } else {
//             // Type-2: two frontiers meet at edge (u1, u2) with different origins a=origin[u1], b=origin[u2].
//             // Reconstruct left chain: boundary(a) -> ... -> u1
//             std::vector<int> left;
//             { int cur = u1; while (cur != INF) { left.push_back(cur); cur = parent[cur]; } std::reverse(left.begin(), left.end()); }

//             // Reconstruct right chain: u2 -> ... -> boundary(b); we will append it forward (u2 ...), so overall
//             // internal sequence is left + [u2, parent[u2], ...] with no duplication.
//             std::vector<int> right;
//             { int cur = u2; while (cur != INF) { right.push_back(cur); cur = parent[cur]; } }
//             // chain = left + right
//             chain = std::move(left);
//             chain.insert(chain.end(), right.begin(), right.end());

//             a = origin[u1];
//             b = origin[u2];
//         }

//         // Ensure a is to the left of b in current L
//         if (pos[a] > pos[b]) { std::swap(a, b); std::reverse(chain.begin(), chain.end()); }

//         // Insert the internal vertices between a and b
//         int left_index = pos[a];
//         insert_after(left_index, chain);

//         // Update remaining count
//         for (int v : chain) if (pos[v] != -1) --remaining;

//     }

//     // Convert L positions to numbering g[v] = 1..k, restricted to block vertices.
//     std::vector<int> g(n, 0);
//     int k = (int)L.size();
//     for (int i = 0; i < k; ++i) g[L[i]] = i + 1;

//     // Validate s/t endpoints and the st-numbering property inside the block
//     if (g[s] != 1 || g[t] != k) return std::nullopt;
//     for (int v : blockV) if (v != s && v != t) {
//         bool hasSm = false, hasLg = false;
//         for (int w : G.nbrs(v)) if (g[w] != 0) {
//             if (g[w] < g[v]) hasSm = true;
//             if (g[w] > g[v]) hasLg = true;
//         }
//         if (!(hasSm && hasLg)) return std::nullopt;
//     }
//     return g;
// }


// std::optional<std::vector<int>> st_numbering_even_tarjan(const Graph& G, int s, int t) {
//     if (s < 0 || t < 0 || s >= G.n() || t >= G.n() || s == t) return std::nullopt;
//     if (!is_edge(G, s, t)) return std::nullopt;

//     auto Vblock = st_block_vertices(G, s, t);
//     if (Vblock.empty()) return std::nullopt;

//     // Produce a numbering on this block (others get 0).
//     auto g = simple_st_numbering_on_block(G, s, t, Vblock);
//     return g; // may be nullopt on failure
// }

// } // namespace ir
