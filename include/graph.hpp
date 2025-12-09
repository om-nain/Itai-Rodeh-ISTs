#pragma once
#include <vector>
#include <unordered_map>
#include <string>
#include <istream>
#include <ostream>
#include <utility>
#include <cstdint>

namespace ir {

// Simple undirected simple-graph (no self-loops, multi-edges removed).
// Vertices are 0..n-1 (we remap arbitrary input labels).
class Graph {
public:
    Graph() = default;
    explicit Graph(int n);

    int n() const { return n_; }
    int m() const { return m_; }

    // Add an undirected edge (u,v); ignores self-loops; dedups multiples.
    void add_edge(int u, int v);

    const std::vector<int>& nbrs(int u) const { return adj_[u]; }

    // Build from raw edges (u,v) with vertex ids already 0..k-1
    static Graph from_edges_0based(int num_vertices,
                                   const std::vector<std::pair<int,int>>& edges);

    // Parse "u v" per line; arbitrary integer labels allowed.
    // Ignores self-loops, deduplicates, and compacts labels to 0..n-1.
    static Graph from_edge_list_stream(std::istream& in);

    // Mapping helpers when reading non-0-based inputs.
    // id2lab[i] = original label for compacted vertex i
    // lab2id[orig] = compacted id in [0..n-1]
    const std::vector<int>& id2lab() const { return id2lab_; }
    const std::unordered_map<int,int>& lab2id() const { return lab2id_; }

    // Debug print
    void dump(std::ostream& out) const;

private:
    int n_ = 0;
    int m_ = 0;
    std::vector<std::vector<int>> adj_;
    std::vector<int> id2lab_;
    std::unordered_map<int,int> lab2id_;

    void finalize_adjacency_(); // sort & unique neighbor lists
};

} // namespace ir
