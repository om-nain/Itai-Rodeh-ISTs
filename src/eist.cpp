#include "eist.hpp"
#include "st_numbering.hpp"
#include <queue>
#include <unordered_set>
#include <algorithm>
#include <cassert>

namespace ir {

static bool is_edge(const Graph& G, int a, int b) {
    for (int x : G.nbrs(a)) if (x == b) return true;
    return false;
}

// Build parents per Itai–Rodeh given a valid s–t numbering g on the whole BiCC.
static TwoEIST build_parents_from_numbering(const Graph& G, int s, int t,
                                            const std::vector<int>& g) {
    int n = G.n();
    TwoEIST out;
    out.parS.assign(n, -2);
    out.parT.assign(n, -2);
    out.s = s; out.t = t;

    // Tree S: for v != s choose a neighbor u with g[u] < g[v].
    // Special: for v == t choose u != s (so S avoids edge (s,t)).
    out.parS[s] = -1;
    for (int v = 0; v < n; ++v) if (v != s) {
        int best = -1;
        for (int u : G.nbrs(v)) {
            if (g[u] < g[v]) {
                if (v == t && u == s) continue; // avoid (s,t) in S
                best = u;
                break;
            }
        }
        out.parS[v] = best; // best must exist in a BiCC with valid st-numbering
    }

    // Tree T: include (s,t); for v not in {s,t}, choose neighbor w with g[w] > g[v].
    out.parT[s] = -1;
    out.parT[t] = s; // force edge (s,t) to be in T
    for (int v = 0; v < n; ++v) if (v != s && v != t) {
        int best = -1;
        for (int w : G.nbrs(v)) {
            if (g[w] > g[v]) { best = w; break; }
        }
        out.parT[v] = best;
    }
    return out;
}

bool is_spanning_tree(const Graph& G, int root, const std::vector<int>& parent) {
    const int n = G.n();
    // Check every vertex (except root) has exactly one valid parent and (parent,child) is an edge.
    int edges = 0;
    for (int v = 0; v < n; ++v) {
        if (v == root) { if (parent[v] != -1) return false; continue; }
        int p = parent[v];
        if (p < 0 || p >= n) return false;
        if (!is_edge(G, v, p)) return false;
        ++edges;
    }
    if (edges != n - 1) return false;

    // Check connectivity by walking parents to root.
    std::vector<char> seen(n, 0);
    for (int v = 0; v < n; ++v) {
        int u = v;
        int hops = 0;
        while (u != -1 && !seen[u]) {
            seen[u] = 1;
            if (++hops > n) return false; // cycle guard
            u = parent[u];
        }
        if (u != -1 && u != root) {
            // We reached a previously seen node that isn't root: ensure its chain leads to root.
            int w = u, guard = 0;
            while (w != -1 && guard++ <= n) w = parent[w];
            if (w != -1) return false;
        }
    }
    // Ensure every vertex chain reaches root.
    for (int v = 0; v < n; ++v) {
        int u = v, guard = 0;
        while (u != -1 && guard++ <= n) u = parent[u];
        if (guard > n) return false;
    }
    return true;
}

// For every vertex v, check that the r->v paths in A and B share no *undirected* edge.
bool root_to_v_edge_disjoint(const Graph&,
                             int root,
                             const std::vector<int>& parA,
                             const std::vector<int>& parB) {
    const int n = (int)parA.size();
    auto edge_key = [](int x, int y) -> std::uint64_t {
        if (x > y) std::swap(x, y);
        return (std::uint64_t)x << 32 | (std::uint32_t)y;
    };

    for (int v = 0; v < n; ++v) if (v != root) {
        // Collect A-path edges
        std::unordered_set<std::uint64_t> EA;
        {
            int u = v, p;
            int guard = 0;
            while (u != root) {
                p = parA[u];
                if (p == -1) return false; // disconnected
                if (++guard > n) return false;
                EA.insert(edge_key(u, p));
                u = p;
            }
        }
        // Walk B-path and ensure no overlap
        {
            int u = v, p;
            int guard = 0;
            while (u != root) {
                p = parB[u];
                if (p == -1) return false;
                if (++guard > n) return false;
                auto k = edge_key(u, p);
                if (EA.count(k)) return false; // shared edge found
                u = p;
            }
        }
    }
    return true;
}

std::optional<TwoEIST> build_two_eist_itai_rodeh(const Graph& G, int r) {
    if (r < 0 || r >= G.n()) return std::nullopt;

    // Try each neighbor t of r; require:
    //  - (r,t) ∈ E
    //  - st_numbering succeeds and numbers *all* vertices (single BiCC assumption)
    const int n = G.n();
    for (int t : G.nbrs(r)) {
        auto gopt = st_numbering_even_tarjan(G, r, t);
        if (!gopt) continue;

        // Check g covers the whole graph (single BiCC assumption here).
        const auto& g = *gopt;
        bool full = true;
        for (int v = 0; v < n; ++v) if (g[v] == 0) { full = false; break; }
        if (!full) continue;

        auto trees = build_parents_from_numbering(G, r, t, g);

        // Verify both are spanning trees and paths are edge-disjoint for every v.
        if (!is_spanning_tree(G, r, trees.parS)) continue;
        if (!is_spanning_tree(G, r, trees.parT)) continue;
        if (!root_to_v_edge_disjoint(G, r, trees.parS, trees.parT)) continue;

        return trees;
    }
    return std::nullopt;
}


// ---------- BiCC (block) decomposition utilities ----------
namespace {

struct Edge { int u, v; };

static void dfs_biconnected(const Graph& G, int u, int parent,
                            int& tim, std::vector<int>& disc, std::vector<int>& low,
                            std::vector<int>& parent_of, std::vector<Edge>& estack,
                            std::vector<std::vector<int>>& compsV,
                            std::vector<std::vector<Edge>>& compsE) {
    disc[u] = low[u] = ++tim;
    for (int v : G.nbrs(u)) {
        if (disc[v] == 0) {
            parent_of[v] = u;
            estack.push_back({u, v});
            dfs_biconnected(G, v, u, tim, disc, low, parent_of, estack, compsV, compsE);
            low[u] = std::min(low[u], low[v]);
            if (low[v] >= disc[u]) {
                std::vector<Edge> E; E.reserve(8);
                std::vector<int>  V; V.reserve(8);
                std::unordered_set<int> seen;
                while (!estack.empty()) {
                    Edge e = estack.back(); estack.pop_back();
                    E.push_back(e);
                    if (!seen.count(e.u)) { seen.insert(e.u); V.push_back(e.u); }
                    if (!seen.count(e.v)) { seen.insert(e.v); V.push_back(e.v); }
                    if ((e.u == u && e.v == v) || (e.u == v && e.v == u)) break;
                }
                compsE.push_back(std::move(E));
                compsV.push_back(std::move(V));
            }
        } else if (v != parent && disc[v] < disc[u]) {
            estack.push_back({u, v});
            low[u] = std::min(low[u], disc[v]);
        }
    }
}

struct Blocks {
    // blocks: list of vertex-sets
    std::vector<std::vector<int>> V;
    // incidence: for each vertex, the list of blocks it belongs to
    std::vector<std::vector<int>> blocks_of_vertex;
    // index of the block containing r (first one in DFS encounter that has r)
    int root_block = -1;
};

static Blocks compute_blocks(const Graph& G, int r) {
    const int n = G.n();
    std::vector<int> disc(n,0), low(n,0), parent(n,-1);
    std::vector<Edge> estack;
    int tim = 0;

    std::vector<std::vector<int>> compsV;
    std::vector<std::vector<Edge>> compsE;

    for (int i=0;i<n;++i) if (disc[i]==0) {
        dfs_biconnected(G, i, -1, tim, disc, low, parent, estack, compsV, compsE);
        if (!estack.empty()) {
            std::unordered_set<int> seen;
            std::vector<Edge> E;
            std::vector<int>  V;
            while (!estack.empty()) {
                Edge e = estack.back(); estack.pop_back();
                E.push_back(e);
                if (!seen.count(e.u)) { seen.insert(e.u); V.push_back(e.u); }
                if (!seen.count(e.v)) { seen.insert(e.v); V.push_back(e.v); }
            }
            if (!E.empty()) { compsE.push_back(std::move(E)); compsV.push_back(std::move(V)); }
        }
    }

    Blocks B;
    B.V = std::move(compsV);
    B.blocks_of_vertex.assign(n, {});
    for (int bi = 0; bi < (int)B.V.size(); ++bi) {
        for (int v : B.V[bi]) B.blocks_of_vertex[v].push_back(bi);
        if (B.root_block == -1) {
            for (int v : B.V[bi]) if (v == r) { B.root_block = bi; break; }
        }
    }
    return B;
}

} // namespace

// ---------- General 2-edge-connected builder ----------
// Strategy:
//  - Build the block-cut tree implicitly by parent pointers over blocks.
//  - Root at the block that contains r.
//  - For each block Bi:
//       * choose s = articulation toward the parent (or r for root block)
//       * choose t = any neighbor of s inside Bi
//       * run local Itai–Rodeh on the *induced subgraph of Bi* (with remapping)
//       * copy parents for v in Bi into global arrays, except we do not overwrite
//         parent of s if s is the articulation (it is set by the parent block).
//  - Articulation vertices appear in multiple blocks but have exactly one
//    global parent per tree (provided by their parent block).
std::optional<TwoEIST> build_two_eist_2ec(const Graph& G, int r) {
    const int n = G.n();
    if (n == 0 || r < 0 || r >= n) return std::nullopt;

    // Decompose
    Blocks B = compute_blocks(G, r);
    if (B.root_block == -1) return std::nullopt; // disconnected?

    // Quick sanity: no block should be a single edge in a 2-edge-connected graph
    // (bridges would create 2-vertex blocks). We'll still handle any size>=3.
    const int nb = (int)B.V.size();

    // Build a block adjacency (via articulation vertices)
    std::vector<std::vector<int>> badj(nb);
    for (int v = 0; v < n; ++v) {
        const auto& bs = B.blocks_of_vertex[v];
        for (int i = 0; i < (int)bs.size(); ++i)
            for (int j = i+1; j < (int)bs.size(); ++j) {
                int a = bs[i], b = bs[j];
                badj[a].push_back(b);
                badj[b].push_back(a);
            }
    }
    for (int i=0;i<nb;++i) {
        auto &L = badj[i];
        std::sort(L.begin(), L.end());
        L.erase(std::unique(L.begin(), L.end()), L.end());
    }

    // BFS over blocks to define a parent block and the articulation vertex connecting them.
    std::vector<int> parent_block(nb, -1);
    std::vector<int> parent_art(nb, -1); // articulation vertex by which child connects to parent block
    std::vector<int> order;
    {
        std::queue<int> q;
        q.push(B.root_block);
        parent_block[B.root_block] = B.root_block;
        order.push_back(B.root_block);
        while (!q.empty()) {
            int bi = q.front(); q.pop();
            for (int bj : badj[bi]) if (parent_block[bj] == -1) {
                // find their articulation (vertex shared by both blocks)
                int art = -1;
                {
                    std::unordered_set<int> seti(B.V[bi].begin(), B.V[bi].end());
                    for (int v : B.V[bj]) if (seti.count(v)) { art = v; break; }
                }
                parent_block[bj] = bi;
                parent_art[bj]   = art;
                q.push(bj);
                order.push_back(bj);
            }
        }
    }

    // Prepare global parents
    TwoEIST out;
    out.parS.assign(n, -2);
    out.parT.assign(n, -2);
    out.s = r; out.t = r; // will update at root block

    // Helper to build local Itai–Rodeh inside a block on its induced subgraph.
 auto build_local_on_block = [&](int bi, int s)
    -> std::optional<std::pair<std::vector<int>, std::vector<int>>> {

    const auto& Vb = B.V[bi];
    const int k = (int)Vb.size();
    std::unordered_map<int,int> id;
    id.reserve(k);
    for (int i = 0; i < k; ++i) id[Vb[i]] = i;

    // Build induced subgraph H on the block
    ir::Graph H(k);
    for (int u : Vb) {
        for (int v : G.nbrs(u)) {
            auto it = id.find(v);
            if (it != id.end()) H.add_edge(id[u], it->second);
        }
    }

    // Pick t: any neighbor of s inside the block
    int sH = id[s];
    int tH = -1;
    if (!H.nbrs(sH).empty()) tH = H.nbrs(sH).front();
    if (tH == -1) return std::nullopt;

    // s–t numbering on H
    auto gopt = st_numbering_even_tarjan(H, sH, tH);
    if (!gopt) return std::nullopt;
    const auto& g = *gopt;

    // Local Itai–Rodeh parents in H
    std::vector<int> parS(k, -2), parT(k, -2);

    parS[sH] = -1;
    for (int v = 0; v < k; ++v) if (v != sH) {
        int best = -1;
        for (int u : H.nbrs(v)) {
            if (g[u] < g[v]) {
                if (v == tH && u == sH) continue; // avoid (s,t) in S
                best = u; break;
            }
        }
        if (best == -1) return std::nullopt;
        parS[v] = best;
    }

    parT[sH] = -1; parT[tH] = sH;
    for (int v = 0; v < k; ++v) if (v != sH && v != tH) {
        int best = -1;
        for (int w : H.nbrs(v)) if (g[w] > g[v]) { best = w; break; }
        if (best == -1) return std::nullopt;
        parT[v] = best;
    }

    return std::make_optional(std::make_pair(std::move(parS), std::move(parT)));
};


    // Traverse blocks in BFS order starting from root_block.
    for (int idx = 0; idx < (int)order.size(); ++idx) {
        int bi = order[idx];
        int s = (bi == B.root_block) ? r : parent_art[bi];

        // Build local trees on this block rooted at s
        auto local = build_local_on_block(bi, s);
        if (!local) return std::nullopt;
        auto &parS = local->first;
        auto &parT = local->second;

        // Copy local parents into global arrays; remap indices back to G
        std::unordered_map<int,int> id;
        for (int i=0;i<(int)B.V[bi].size();++i) id[B.V[bi][i]] = i;

        // Update out.s,t if this is root block (just for info)
        if (bi == B.root_block) {
            out.s = s;
            // t is the unique child of s in T inside the block
            for (int v = 0; v < (int)B.V[bi].size(); ++v) {
                if (parT[v] == id[s]) { out.t = B.V[bi][v]; break; }
            }
        }

        // For each vertex v in this block:
        for (int v_global : B.V[bi]) {
            int v_local = id[v_global];

            // Do not overwrite s's parent here if s is an articulation handled by its parent block.
            bool is_local_root = (v_global == s);

            // S-tree
            if (!is_local_root) {
                int p_local = parS[v_local];
                int p_global = (p_local == -1 ? -1 : B.V[bi][p_local]);
                // If unset, set; if already set, keep existing (parent block wins for articulations)
                if (out.parS[v_global] == -2) out.parS[v_global] = p_global;
            } else {
                if (bi == B.root_block) out.parS[v_global] = -1; // global root
                else {
                    // Leave as -2; parent block must set it (articulation)
                }
            }

            // T-tree
            if (!is_local_root) {
                int p_local = parT[v_local];
                int p_global = (p_local == -1 ? -1 : B.V[bi][p_local]);
                if (out.parT[v_global] == -2) out.parT[v_global] = p_global;
            } else {
                if (bi == B.root_block) out.parT[v_global] = -1;
            }
        }
    }

    // All vertices should now have parents set; any remaining -2 on articulations
    // should be resolved because their parent block wrote them.
    for (int v = 0; v < n; ++v) {
        if (out.parS[v] == -2 || out.parT[v] == -2) return std::nullopt;
    }

    // Verify globally
    if (!is_spanning_tree(G, r, out.parS)) return std::nullopt;
    if (!is_spanning_tree(G, r, out.parT)) return std::nullopt;
    if (!root_to_v_edge_disjoint(G, r, out.parS, out.parT)) return std::nullopt;

    return out;
}






} // namespace ir


