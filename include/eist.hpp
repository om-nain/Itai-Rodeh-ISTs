#pragma once
#include "graph.hpp"
#include <vector>
#include <optional>
#include <utility>

namespace ir {

struct TwoEIST {
    std::vector<int> parS, parT;
    int s, t; // used in the top block
};

// Single BiCC version (kept from Step 3)
std::optional<TwoEIST> build_two_eist_itai_rodeh(const Graph& G, int r);

// New: general 2-edge-connected graphs.
// Assumes the input graph is connected and has no bridges.
// Returns global parents (par[r] = -1). s,t are from the root block.
std::optional<TwoEIST> build_two_eist_2ec(const Graph& G, int r);

// --- Verification helpers (unchanged) ---
bool is_spanning_tree(const Graph& G, int root, const std::vector<int>& parent);
bool root_to_v_edge_disjoint(const Graph& G, int root,
                             const std::vector<int>& parA,
                             const std::vector<int>& parB);

} // namespace ir
