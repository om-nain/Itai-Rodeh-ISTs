#include "graph.hpp"
#include "eist.hpp"
#include <fstream>
#include <iostream>

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: ir_build <edge_list.txt> [root_label]\n";
        return 1;
    }
    std::ifstream fin(argv[1]);
    if (!fin) { std::cerr << "Cannot open input file.\n"; return 1; }

    ir::Graph G = ir::Graph::from_edge_list_stream(fin);
    std::cout << "Loaded n=" << G.n() << " m=" << G.m() << "\n";

    int root_label = 0;
    if (argc >= 3) root_label = std::stoi(argv[2]);

    int r = 0;
    if (G.lab2id().count(root_label)) r = G.lab2id().at(root_label);
    else { std::cerr << "Root label not found; using compact id 0.\n"; r = 0; }

auto ans = ir::build_two_eist_itai_rodeh(G, r);
if (!ans) {
    // Try general 2-edge-connected builder
    ans = ir::build_two_eist_2ec(G, r);
}


    const auto& id2lab = G.id2lab();
    std::cout << "Using s=" << id2lab[ans->s] << " , t=" << id2lab[ans->t] << "\n";

    auto dump_tree = [&](const char* name, const std::vector<int>& par) {
        std::cout << "== " << name << " (parent edges as u v with parent[v]=u) ==\n";
        for (int v = 0; v < G.n(); ++v) {
            int p = par[v];
            if (p == -1) continue;
            std::cout << id2lab[p] << " " << id2lab[v] << "\n";
        }
    };

    dump_tree("Tree S (low-parents; avoids (s,t))", ans->parS);
    dump_tree("Tree T (high-parents; contains (s,t))", ans->parT);
    return 0;
}

