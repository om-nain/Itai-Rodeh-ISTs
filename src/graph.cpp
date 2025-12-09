#include "graph.hpp"
#include <algorithm>
#include <unordered_set>
#include <iostream>
#include <sstream>

namespace ir {

Graph::Graph(int n): n_(n), m_(0), adj_(n) {
    id2lab_.resize(n);
    for (int i = 0; i < n; ++i) id2lab_[i] = i;
    lab2id_.reserve(n);
    for (int i = 0; i < n; ++i) lab2id_.emplace(i, i);
}

void Graph::add_edge(int u, int v) {
    if (u == v) return;
    if (u < 0 || v < 0 || u >= n_ || v >= n_) return;
    adj_[u].push_back(v);
    adj_[v].push_back(u);
    ++m_;
}

Graph Graph::from_edges_0based(int num_vertices,
                               const std::vector<std::pair<int,int>>& edges) {
    Graph G(num_vertices);
    // Temporarily push, then dedup in finalize
    for (auto [u,v] : edges) {
        if (u == v) continue;
        if (u < 0 || v < 0 || u >= num_vertices || v >= num_vertices) continue;
        G.adj_[u].push_back(v);
        G.adj_[v].push_back(u);
        ++G.m_;
    }
    G.finalize_adjacency_();
    return G;
}

Graph Graph::from_edge_list_stream(std::istream& in) {
    std::vector<std::pair<int,int>> raw;
    raw.reserve(1 << 18);
    std::unordered_map<int,int> lab2id;
    std::vector<int> id2lab;

    auto get_id = [&](int lab) -> int {
        auto it = lab2id.find(lab);
        if (it != lab2id.end()) return it->second;
        int nid = (int)lab2id.size();
        lab2id.emplace(lab, nid);
        if ((int)id2lab.size() <= nid) id2lab.resize(nid+1);
        id2lab[nid] = lab;
        return nid;
    };

    int a, b;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        if (line[0] == '#') continue;
        std::istringstream ls(line);
        if (!(ls >> a >> b)) continue;
        if (a == b) continue;
        int u = get_id(a);
        int v = get_id(b);
        raw.emplace_back(u, v);
    }

    Graph G((int)lab2id.size());
    G.lab2id_ = std::move(lab2id);
    G.id2lab_ = std::move(id2lab);
    for (auto [u,v] : raw) {
        G.adj_[u].push_back(v);
        G.adj_[v].push_back(u);
        ++G.m_;
    }
    G.finalize_adjacency_();
    return G;
}

void Graph::finalize_adjacency_() {
    // Dedup neighbor lists and recompute m_ as number of unique undirected edges
    long long undirected_edges = 0;
    for (int u = 0; u < n_; ++u) {
        auto &L = adj_[u];
        std::sort(L.begin(), L.end());
        L.erase(std::unique(L.begin(), L.end()), L.end());
        undirected_edges += L.size();
    }
    // Each undirected edge counted twice
    m_ = (int)(undirected_edges / 2);
}

void Graph::dump(std::ostream& out) const {
    out << "Graph n=" << n_ << " m=" << m_ << "\n";
    for (int u = 0; u < n_; ++u) {
        out << u << ":";
        for (int v : adj_[u]) out << " " << v;
        out << "\n";
    }
}

} // namespace ir
