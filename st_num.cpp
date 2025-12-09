#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <limits>
#include <algorithm>
#include <list>
#include <unordered_map>
#include <cstdlib>   // atoll

using namespace std;

struct EdgeInput {
    long long u, v;  // original ids
};

int main(int argc, char** argv) {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (argc < 2) {
        cerr << "Usage:\n"
             << "  " << argv[0] << " <edge_list.txt> [s t]\n"
             << "If s and t are omitted, the first edge of the file is used.\n";
        return 1;
    }

    string filename = argv[1];

    bool have_st = (argc >= 4);
    long long s_orig = -1, t_orig = -1;

    if (have_st) {
        s_orig = atoll(argv[2]);
        t_orig = atoll(argv[3]);
    }

    // ---- 1. Read edges and collect vertex ids ----
    ifstream fin(filename);
    if (!fin) {
        cerr << "Error: cannot open file '" << filename << "'\n";
        return 1;
    }

    vector<EdgeInput> edges;
    edges.reserve(1 << 20);

    vector<long long> verts;
    verts.reserve(1 << 20);

    string line;
    bool first_edge_seen = false;
    long long first_u = -1, first_v = -1;

    while (getline(fin, line)) {
        if (line.empty()) continue;
        if (line[0] == '#') continue;

        istringstream iss(line);
        long long u, v;
        if (!(iss >> u >> v)) continue;
        if (u == v) continue;  // ignore self-loops

        if (!first_edge_seen) {
            first_edge_seen = true;
            first_u = u;
            first_v = v;
        }

        edges.push_back({u, v});
        verts.push_back(u);
        verts.push_back(v);
    }
    fin.close();

    if (edges.empty()) {
        cerr << "Error: no edges read from file.\n";
        return 1;
    }

    // If s,t not given on the command line, use the first edge
    if (!have_st) {
        s_orig = first_u;
        t_orig = first_v;
    }

    // ---- 2. Coordinate compression of vertex ids ----
    sort(verts.begin(), verts.end());
    verts.erase(unique(verts.begin(), verts.end()), verts.end());
    int n = static_cast<int>(verts.size());

    unordered_map<long long, int> id2idx;
    id2idx.reserve(n * 2);

    for (int i = 0; i < n; ++i) {
        id2idx[verts[i]] = i;
    }

    auto to_internal = [&](long long x) -> int {
        auto it = id2idx.find(x);
        if (it == id2idx.end()) return -1;
        return it->second;
    };
    auto to_original = [&](int idx) -> long long {
        return verts[idx];
    };

    int s = to_internal(s_orig);
    int t = to_internal(t_orig);
    if (s < 0 || t < 0) {
        cerr << "Error: specified s or t does not appear in any edge.\n";
        return 1;
    }

    // ---- 3. Build adjacency list (undirected) ----
    vector<vector<int>> adj(n);
    for (const auto &e : edges) {
        int u = to_internal(e.u);
        int v = to_internal(e.v);
        if (u == v) continue;
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    // Ensure that {s, t} is an edge
    {
        bool found = false;
        for (int w : adj[s]) {
            if (w == t) {
                found = true;
                break;
            }
        }
        if (!found) {
            cerr << "Error: edge {" << s_orig << ", " << t_orig
                 << "} does not exist in the BCC edge list.\n";
            return 1;
        }
    }

    // ---- 4. Reorder adjacency of s so that t is the first neighbor ----
    {
        vector<int> &nbrs = adj[s];
        int idx = -1;
        for (int i = 0; i < (int)nbrs.size(); ++i) {
            if (nbrs[i] == t) {
                idx = i;
                break;
            }
        }
        if (idx > 0) {
            std::swap(nbrs[0], nbrs[idx]);
        }
    }

    // ---- 5. Iterative DFS from s to compute pre, low, parent ----
    vector<int> pre(n, 0);    // preorder number
    vector<int> low(n, -1);   // vertex index of lowpoint
    vector<int> parent(n, -1);

    struct Frame {
        int v;
        int parent;
        size_t next_idx;
    };

    vector<Frame> stack;
    stack.reserve(n);
    int time_counter = 0;

    stack.push_back({s, -1, 0});

    while (!stack.empty()) {
        Frame &fr = stack.back();
        int v = fr.v;
        int p = fr.parent;

        if (pre[v] == 0) {
            pre[v] = ++time_counter;
            low[v] = v;       // low(v) starts as v
            parent[v] = p;
        }

        if (fr.next_idx < adj[v].size()) {
            int w = adj[v][fr.next_idx++];

            if (w == p) {
                // skip the edge back to parent
                continue;
            }
            if (pre[w] == 0) {
                // Tree edge v -> w
                stack.push_back({w, v, 0});
            } else {
                // Back/cross edge to an ancestor: update low[v]
                if (pre[w] < pre[v]) {
                    if (pre[w] < pre[low[v]]) {
                        low[v] = w;
                    }
                }
            }
        } else {
            // Finished exploring v; propagate low[v] upward
            stack.pop_back();
            if (p != -1) {
                if (pre[low[v]] < pre[low[p]]) {
                    low[p] = low[v];
                }
            }
        }
    }

    if (time_counter != n) {
        cerr << "Warning: DFS visited " << time_counter
             << " vertices, but there are " << n
             << " distinct ids. Graph may not be connected/biconnected.\n";
        // For a true BCC, time_counter should == n.
    }

    // ---- 6. Invert pre[] to get vertices in preorder ----
    vector<int> order(time_counter + 1, -1); // index 1..time_counter
    for (int v = 0; v < n; ++v) {
        if (pre[v] > 0) {
            order[pre[v]] = v;
        }
    }

    // ---- 7. Second phase: Tarjan's st-numbering using list L ----
    std::list<int> L;
    vector<list<int>::iterator> pos(n);
    vector<int> sign(n, 0);   // -1 = minus, +1 = plus

    // Initial list: [s, t]
    L.push_back(s);
    pos[s] = L.begin();
    sign[s] = -1;  // s gets "minus"

    L.push_back(t);
    auto it_t = std::next(L.begin());
    pos[t] = it_t;
    sign[t] = +1;  // t gets "plus"

    // Process vertices in preorder, skipping s and t
    for (int k = 1; k <= time_counter; ++k) {
        int v = order[k];
        if (v == -1) continue;
        if (v == s || v == t) continue;

        int p = parent[v];
        if (p == -1) continue; // should only happen for s

        int lv = low[v];
        int sgn = sign[lv];
        if (sgn == 0) {
            // Should not happen in a proper biconnected graph,
            // but treat as "minus" if it does.
            sgn = -1;
        }

        auto itParent = pos[p];
        if (sgn == -1) {
            // insert v BEFORE p in L
            auto itNew = L.insert(itParent, v);
            pos[v] = itNew;
            sign[p] = +1;
        } else {
            // sign(low(v)) == +1: insert v AFTER p in L
            auto itNext = std::next(itParent);
            auto itNew = L.insert(itNext, v);
            pos[v] = itNew;
            sign[p] = -1;
        }
    }

    // ---- 8. Assign st-numbers from 1..n according to list L ----
    vector<int> stnum(n, 0);
    int num = 1;
    for (int v : L) {
        stnum[v] = num++;
    }

    // ---- 9. Output: original vertex id and its st-number ----
    cout << "# st-numbering (vertex_id  st_number)\n";
    for (int v = 0; v < n; ++v) {
        long long orig = to_original(v);
        cout << orig << " " << stnum[v] << "\n";
    }

    return 0;
}
