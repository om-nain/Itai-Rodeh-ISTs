#include "testh.hpp"
#include "graph.hpp"
#include "eist.hpp"
#include <vector>
using namespace ir;

TEST(eist_two_triangles_shared_vertex) {
    // Two triangles sharing vertex 2 (no bridges): 2-edge-connected but not 2-vertex-connected.
    // Block1: {0,1,2}  Block2: {2,3,4}
    std::vector<std::pair<int,int>> E = {
        {0,1},{1,2},{2,0},
        {2,3},{3,4},{4,2}
    };
    Graph G = Graph::from_edges_0based(5, E);
    auto res = build_two_eist_2ec(G, 2); // root at articulation
    ASSERT_TRUE(res.has_value());
    ASSERT_TRUE(is_spanning_tree(G, 2, res->parS));
    ASSERT_TRUE(is_spanning_tree(G, 2, res->parT));
    ASSERT_TRUE(root_to_v_edge_disjoint(G, 2, res->parS, res->parT));
}
