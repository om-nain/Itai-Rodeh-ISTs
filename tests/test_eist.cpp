#include "testh.hpp"
#include "graph.hpp"
#include "eist.hpp"
#include <vector>
using namespace ir;

TEST(eist_cycle5) {
    // C5 is 2-vertex-connected. Root = 0.
    std::vector<std::pair<int,int>> E = { {0,1},{1,2},{2,3},{3,4},{4,0} };
    Graph G = Graph::from_edges_0based(5, E);
    auto res = build_two_eist_itai_rodeh(G, 0);
    ASSERT_TRUE(res.has_value());
    ASSERT_TRUE(is_spanning_tree(G, res->s, res->parS));
    ASSERT_TRUE(is_spanning_tree(G, res->s, res->parT));
    ASSERT_TRUE(root_to_v_edge_disjoint(G, res->s, res->parS, res->parT));
}

TEST(eist_K4) {
    // K4 with root 0.
    std::vector<std::pair<int,int>> E;
    for (int i=0;i<4;++i) for (int j=i+1;j<4;++j) E.push_back({i,j});
    Graph G = Graph::from_edges_0based(4, E);
    auto res = build_two_eist_itai_rodeh(G, 0);
    ASSERT_TRUE(res.has_value());
    ASSERT_TRUE(is_spanning_tree(G, res->s, res->parS));
    ASSERT_TRUE(is_spanning_tree(G, res->s, res->parT));
    ASSERT_TRUE(root_to_v_edge_disjoint(G, res->s, res->parS, res->parT));
}

TEST(eist_wheel) {
    // Wheel W6: center 0; rim 1..5 cycle. Root at hub is fine.
    std::vector<std::pair<int,int>> E = { {1,2},{2,3},{3,4},{4,5},{5,1} };
    for (int i=1;i<=5;++i) E.push_back({0,i});
    Graph G = Graph::from_edges_0based(6, E);
    auto res = build_two_eist_itai_rodeh(G, 0);
    ASSERT_TRUE(res.has_value());
    ASSERT_TRUE(is_spanning_tree(G, res->s, res->parS));
    ASSERT_TRUE(is_spanning_tree(G, res->s, res->parT));
    ASSERT_TRUE(root_to_v_edge_disjoint(G, res->s, res->parS, res->parT));
}

TEST(eist_reject_disconnected_or_not_bicc) {
    // Two triangles sharing an articulation (vertex 2) is NOT 2-vertex-connected as a whole.
    std::vector<std::pair<int,int>> E = {
        {0,1},{1,2},{2,0},
        {2,3},{3,4},{4,2}
    };
    Graph G = Graph::from_edges_0based(5, E);
    auto res = build_two_eist_itai_rodeh(G, 0);
    // Our Step 3 demands a single BiCC covering all vertices; this should fail.
    ASSERT_TRUE(!res.has_value());
}
