#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <unordered_map>
#include <limits>
#include <cstdlib> // atoll

using namespace std;

struct EdgeInput {
    long long u, v;
};

int main(int argc, char** argv) {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (argc < 3) {
        cerr << "Usage:\n"
             << "  " << argv[0] << " <edge_list.txt> <numbering.txt> [s t]\n";
        return 1;
    }

    string graphFile = argv[1];
    string numFile   = argv[2];

    bool have_st = (argc >= 5);
    long long s_orig = -1, t_orig = -1;
    if (have_st) {
        s_orig = atoll(argv[3]);
        t_orig = atoll(argv[4]);
    }

    // ---- 1. Read graph edges & collect vertex ids ----
    ifstream gin(graphFile);
    if (!gin) {
        cerr << "Error: cannot open graph file '" << graphFile << "'\n";
        return 1;
    }

    vector<EdgeInput> edges;
    edges.reserve(1 << 20);

    vector<long long> verts;
    verts.reserve(1 << 20);

    string line;
    bool first_edge_seen = false;
    long long first_u = -1, first_v = -1;

    while (getline(gin, line)) {
        if (line.empty()) continue;
        if (!line.empty() && line[0] == '#') continue;

        istringstream iss(line);
        long long u, v;
        if (!(iss >> u >> v)) continue;
        if (u == v) continue; // ignore self-loops

        if (!first_edge_seen) {
            first_edge_seen = true;
            first_u = u;
            first_v = v;
        }

        edges.push_back({u, v});
        verts.push_back(u);
        verts.push_back(v);
    }
    gin.close();

    if (edges.empty()) {
        cerr << "Error: no edges read from graph file.\n";
        return 1;
    }

    if (!have_st) {
        s_orig = first_u;
        t_orig = first_v;
    }

    // ---- 2. Coordinate compression (same idea as stnumber.cpp) ----
    sort(verts.begin(), verts.end());
    verts.erase(unique(verts.begin(), verts.end()), verts.end());
    int n = static_cast<int>(verts.size());

    unordered_map<long long,int> id2idx;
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
        cerr << "Error: s or t not found among graph vertices.\n";
        return 1;
    }

    // ---- 3. Build adjacency list ----
    vector<vector<int>> adj(n);
    for (const auto &e : edges) {
        int u = to_internal(e.u);
        int v = to_internal(e.v);
        if (u < 0 || v < 0) {
            cerr << "Error: edge with vertex not in id2idx map.\n";
            return 1;
        }
        if (u == v) continue;
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    // ---- 4. Read numbering file ----
    ifstream nin(numFile);
    if (!nin) {
        cerr << "Error: cannot open numbering file '" << numFile << "'\n";
        return 1;
    }

    vector<int> num(n, 0);        // num[v] = st-number
    int maxNum = 0;

    while (getline(nin, line)) {
        if (line.empty()) continue;
        if (!line.empty() && line[0] == '#') continue;

        istringstream iss(line);
        long long vid;
        int val;
        if (!(iss >> vid >> val)) continue;

        int idx = to_internal(vid);
        if (idx < 0) {
            cerr << "Warning: numbering contains vertex " << vid
                 << " that is not in graph; ignoring.\n";
            continue;
        }

        if (num[idx] != 0) {
            cerr << "Error: vertex " << vid
                 << " has duplicate st-number entries in numbering file.\n";
            return 1;
        }

        num[idx] = val;
        if (val > maxNum) maxNum = val;
    }
    nin.close();

    // ---- 5. Check that every graph vertex has a number ----
    for (int v = 0; v < n; ++v) {
        if (num[v] == 0) {
            cerr << "Error: vertex " << to_original(v)
                 << " has no st-number assigned (found 0).\n";
            return 1;
        }
    }

    // ---- 6. Check that numbers form a permutation of 1..n ----
    if (maxNum != n) {
        cerr << "Error: max st-number is " << maxNum
             << " but there are " << n << " vertices.\n";
        return 1;
    }

    vector<int> used(n + 1, 0);
    for (int v = 0; v < n; ++v) {
        int k = num[v];
        if (k < 1 || k > n) {
            cerr << "Error: vertex " << to_original(v)
                 << " has invalid st-number " << k << ".\n";
            return 1;
        }
        if (used[k]) {
            cerr << "Error: st-number " << k
                 << " is assigned to multiple vertices.\n";
            return 1;
        }
        used[k] = 1;
    }

    // ---- 7. Check s,t numbering ----
    if (!(num[s] == 1 && num[t] == n)) {
        cerr << "Error: expected num(s) = 1, num(t) = n.\n"
             << "  s = " << s_orig << " has num = " << num[s] << "\n"
             << "  t = " << t_orig << " has num = " << num[t] << "\n";
        // You can relax this if you want to allow swapped (n,1).
        return 1;
    }

    // ---- 8. Check st-property for all vertices ----
    for (int v = 0; v < n; ++v) {
        long long orig_v = to_original(v);
        int nv = num[v];

        if (v == s) {
            // Already checked num[s] == 1
            continue;
        }
        if (v == t) {
            // Already checked num[t] == n
            continue;
        }

        int minNbr = numeric_limits<int>::max();
        int maxNbr = numeric_limits<int>::min();

        for (int u : adj[v]) {
            int nu = num[u];
            if (nu < minNbr) minNbr = nu;
            if (nu > maxNbr) maxNbr = nu;
        }

        if (adj[v].empty()) {
            cerr << "Error: vertex " << orig_v
                 << " has degree 0 (graph not biconnected?).\n";
            return 1;
        }

        if (!(minNbr < nv && nv < maxNbr)) {
            cerr << "Error: st-property violated at vertex " << orig_v << ".\n"
                 << "  num(v) = " << nv << "\n"
                 << "  min neighbor num = " << minNbr << "\n"
                 << "  max neighbor num = " << maxNbr << "\n";
            return 1;
        }
    }

    cout << "OK: valid st-numbering.\n";
    cout << "n = " << n << " vertices.\n";

    return 0;
}
