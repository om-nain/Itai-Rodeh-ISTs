#include "testh.hpp"
#include "graph.hpp"
#include "st_numbering.hpp"
#include <vector>
#include <set>

using namespace ir;

static bool check_st_numbering(const Graph& G, int s, int t, const std::vector<int>& g) {
    if (g.empty()) return false;
    if (g[s] != 1) return false;
    int k = 0;
    for (int v = 0; v < G.n(); ++v) k = std::max(k, g[v]);
    if (g[t] != k) return false;

    for (int v = 0; v < G.n(); ++v) {
        if (g[v] == 0) continue;               // outside (s,t)-block
        if (v == s || v == t) continue;
        bool hasSm=false, hasLg=false;
        for (int w : G.nbrs(v)) if (g[w] != 0) {
            if (g[w] < g[v]) hasSm = true;
            if (g[w] > g[v]) hasLg = true;
        }
        if (!(hasSm && hasLg)) return false;
    }
    return true;
}

TEST(stnum_cycle5) {
    // Cycle C5: 0-1-2-3-4-0. Pick s=0, t=1 (edge).
    std::vector<std::pair<int,int>> E = {
        {0,1},{1,2},{2,3},{3,4},{4,0}
    };
    Graph G = Graph::from_edges_0based(5, E);
    auto gopt = st_numbering_even_tarjan(G, 0, 1);
    ASSERT_TRUE(gopt.has_value());
    ASSERT_TRUE(check_st_numbering(G, 0, 1, *gopt));
}

TEST(stnum_K4) {
    // K4 with vertices 0,1,2,3; pick s=0,t=1
    std::vector<std::pair<int,int>> E;
    for (int i=0;i<4;++i) for (int j=i+1;j<4;++j) E.push_back({i,j});
    Graph G = Graph::from_edges_0based(4, E);
    auto gopt = st_numbering_even_tarjan(G, 0, 1);
    ASSERT_TRUE(gopt.has_value());
    ASSERT_TRUE(check_st_numbering(G, 0, 1, *gopt));
}

TEST(stnum_wheel) {
    // Wheel W6: center 0, rim 1-5 cycle
    std::vector<std::pair<int,int>> E = {
        {1,2},{2,3},{3,4},{4,5},{5,1}
    };
    for (int i=1;i<=5;++i) E.push_back({0,i});
    Graph G = Graph::from_edges_0based(6, E);
    auto gopt = st_numbering_even_tarjan(G, 0, 1); // (0,1) is an edge
    ASSERT_TRUE(gopt.has_value());
    ASSERT_TRUE(check_st_numbering(G, 0, 1, *gopt));
}

TEST(stnum_reject_not_biconnected) {
    // Two triangles sharing an articulation (vertex 2) -> not 2-vertex-connected
    std::vector<std::pair<int,int>> E = {
        {0,1},{1,2},{2,0},
        {2,3},{3,4},{4,2}
    };
    Graph G = Graph::from_edges_0based(5, E);
    auto gopt = st_numbering_even_tarjan(G, 0, 1);
    // (0,1) is an edge but s and t are not in a 2-vertex-connected block containing t=1 and s=0 with the other triangle;
    // still, (0,1,2) is a block; numbering exists only within that small block.
    ASSERT_TRUE(gopt.has_value());
    // It should number vertices in that (s,t)-block (0,1,2), others get 0.
    int cnt = 0;
    for (int v=0; v<G.n(); ++v) if ((*gopt)[v] != 0) ++cnt;
    ASSERT_EQ(cnt, 3);
    ASSERT_TRUE(check_st_numbering(G, 0, 1, *gopt));
}

TEST(stnum_reject_no_edge) {
    // s and t not adjacent
    std::vector<std::pair<int,int>> E = { {0,1},{1,2},{2,0} }; // K3
    Graph G = Graph::from_edges_0based(3, E);
    auto gopt = st_numbering_even_tarjan(G, 0, 2); // 0-2 is an edge actually; try 0-1-2 path without 0-2 edge
    // Rebuild graph without 0-2
    std::vector<std::pair<int,int>> E2 = { {0,1},{1,2} };
    Graph H = Graph::from_edges_0based(3, E2);
    auto g2 = st_numbering_even_tarjan(H, 0, 2);
    ASSERT_TRUE(!g2.has_value());
}
