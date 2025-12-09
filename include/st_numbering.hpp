#pragma once
#include "graph.hpp"
#include <vector>
#include <utility>
#include <optional>

namespace ir {

// s–t numbering: g[v] in [1..k] for vertices in the (s,t)-block,
// with g[s]=1, g[t]=k, and every internal vertex has a neighbor
// with smaller and a neighbor with larger number.
// Returns std::nullopt if (s,t) is not an edge or the (s,t)-block
// is not 2-vertex-connected.
std::optional<std::vector<int>> st_numbering_even_tarjan(const Graph& G, int s, int t);

} // namespace ir
