#include "graph.hpp"
#include "eist.hpp"  // for is_spanning_tree & root_to_v_edge_disjoint
#include <fstream>
#include <iostream>
#include <unordered_set>
#include <string>

using namespace ir;

static bool read_parent_edges(const Graph& G,
                              const std::string& path,
                              int root_global,
                              std::vector<int>& parent) {
    parent.assign(G.n(), -2);

    std::ifstream fin(path);
    if (!fin) { std::cerr << "Cannot open " << path << "\n"; return false; }

    // map original labels to compact ids
    const auto& lab2id = G.lab2id();

    int u_lab, v_lab;
    int edges = 0;
    while (fin >> u_lab >> v_lab) {
        auto it_u = lab2id.find(u_lab);
        auto it_v = lab2id.find(v_lab);
        if (it_u == lab2id.end() || it_v == lab2id.end()) {
            std::cerr << "Edge (" << u_lab << "," << v_lab << ") has unknown label(s)\n";
            return false;
        }
        int u = it_u->second, v = it_v->second;
        if (parent[v] != -2) {
            std::cerr << "Duplicate parent assignment for vertex " << v_lab << "\n";
            return false;
        }
        parent[v] = u; // files are saved as "parent child"
        ++edges;
    }

    // root parent must be -1; set it now
    parent[root_global] = -1;

    // ensure everyone else is set
    for (int v = 0; v < G.n(); ++v) {
        if (v == root_global) continue;
        if (parent[v] == -2) {
            std::cerr << "Missing parent for vertex with compact id " << v
                      << " (label " << G.id2lab()[v] << ")\n";
            return false;
        }
    }

    if (edges != G.n() - 1) {
        std::cerr << "Edge count in " << path << " is " << edges
                  << " but a tree on n=" << G.n() << " needs " << (G.n()-1) << "\n";
        // still continue; is_spanning_tree will catch it precisely
    }
    return true;
}

// Same as root_to_v_edge_disjoint but returns first offending vertex (or -1 if ok)
static int first_conflict_vertex(const Graph&,
                                 int root,
                                 const std::vector<int>& parA,
                                 const std::vector<int>& parB) {
    const int n = (int)parA.size();
    auto ek = [](int x, int y)->std::uint64_t{ if (x>y) std::swap(x,y); return (std::uint64_t)x<<32 | (std::uint32_t)y; };

    for (int v = 0; v < n; ++v) if (v != root) {
        std::unordered_set<std::uint64_t> EA;
        int u = v, guard = 0;
        while (u != root) {
            int p = parA[u];
            if (p == -1 || ++guard > n) return v; // malformed A-path
            EA.insert(ek(u,p));
            u = p;
        }
        u = v; guard = 0;
        while (u != root) {
            int p = parB[u];
            if (p == -1 || ++guard > n) return v; // malformed B-path
            if (EA.count(ek(u,p))) return v;      // shared edge
            u = p;
        }
    }
    return -1;
}

int main(int argc, char** argv) {
    if (argc < 5) {
        std::cerr << "Usage:\n  ir_verify <graph.txt> <S_edges.txt> <T_edges.txt> --root <label>\n";
        return 1;
    }
    std::string gpath = argv[1], spath = argv[2], tpath = argv[3];
    int root_label = 0;
    if (std::string(argv[4]) == "--root" && argc >= 6) {
        root_label = std::stoi(argv[5]);
    } else {
        std::cerr << "Expected --root <label>\n"; return 1;
    }

    std::ifstream fin(gpath);
    if (!fin) { std::cerr << "Cannot open " << gpath << "\n"; return 1; }
    Graph G = Graph::from_edge_list_stream(fin);

    auto it = G.lab2id().find(root_label);
    if (it == G.lab2id().end()) {
        std::cerr << "Root label " << root_label << " not found in graph\n"; return 1;
    }
    int r = it->second;

    std::vector<int> parS, parT;
    if (!read_parent_edges(G, spath, r, parS)) return 2;
    if (!read_parent_edges(G, tpath, r, parT)) return 2;

    if (!is_spanning_tree(G, r, parS)) {
        std::cerr << "[FAIL] S is not a spanning tree rooted at " << root_label << "\n";
        return 3;
    }
    if (!is_spanning_tree(G, r, parT)) {
        std::cerr << "[FAIL] T is not a spanning tree rooted at " << root_label << "\n";
        return 3;
    }

    int bad = first_conflict_vertex(G, r, parS, parT);
    if (bad != -1) {
        std::cerr << "[FAIL] Paths from root to vertex " << G.id2lab()[bad]
                  << " share at least one edge in S and T\n";
        return 4;
    }

    std::cout << "[OK] Both are spanning trees and root->v paths are edge-disjoint for all vertices.\n";
    return 0;
}
