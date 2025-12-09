#include "testh.hpp"
#include "graph.hpp"
#include <sstream>
#include <set>

using namespace ir;

TEST(graph_from_edges_basic) {
    std::vector<std::pair<int,int>> E = {
        {0,1},{1,2},{2,0},  // triangle
        {2,3},{3,4},{4,2}   // another triangle sharing vertex 2
    };
    Graph G = Graph::from_edges_0based(5, E);
    ASSERT_EQ(G.n(), 5);
    ASSERT_EQ(G.m(), 6);

    // Check neighbors are deduped and symmetric
    auto n0 = std::set<int>(G.nbrs(0).begin(), G.nbrs(0).end());
    ASSERT_TRUE(n0.count(1) && n0.count(2));
    ASSERT_EQ((int)n0.size(), 2);
}

TEST(graph_parse_and_dedup) {
    std::istringstream in(
        "10 11\n"
        "11 12\n"
        "11 12\n"   // duplicate
        "12 10\n"
        "10 10\n"   // self-loop
        "# comment\n"
        "12 11\n"   // duplicate again (reversed)
    );
    Graph G = Graph::from_edge_list_stream(in);
    ASSERT_EQ(G.n(), 3);
    ASSERT_EQ(G.m(), 3); // 10-11, 11-12, 12-10

    // Make sure compaction is consistent
    // Recover original labels for nodes 0..2 (order may be insertion order)
    auto back = G.id2lab();
    ASSERT_EQ((int)back.size(), 3);
}

