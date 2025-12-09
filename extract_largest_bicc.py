#!/usr/bin/env python3
# extract_largest_bicc.py
"""
Read an undirected SNAP graph edgelist and write the largest biconnected
component (largest block) as a new edge list (u v per line).

Usage:
  python3 extract_largest_bicc.py --in ca-GrQc.txt --out ca-GrQc_bicc.txt
  python3 extract_largest_bicc.py --in com-amazon.ungraph.txt --out amazon_bicc.txt
  python3 extract_largest_bicc.py --in roadNet-CA.txt --out roadNet-CA_bicc.txt
"""

import argparse
import networkx as nx

def load_graph(path: str) -> nx.Graph:
    # SNAP files often have comments starting with '#'
    # Example formats work out-of-the-box (space or tab delimited).
    G = nx.read_edgelist(
        path,
        comments="#",
        nodetype=int,
        data=False,
        create_using=nx.Graph()
    )
    # remove self-loops just in case
    G.remove_edges_from(nx.selfloop_edges(G))
    return G

def largest_biconnected_component(G: nx.Graph) -> nx.Graph:
    # biconnected_components returns sets of nodes (each set is a block)
    blocks = list(nx.biconnected_components(G))
    if not blocks:
        raise SystemExit("No biconnected components found (graph too small or disconnected).")

    # print diagnostic info for all blocks
    print(f"[info] Found {len(blocks)} biconnected components:")
    for i, B in enumerate(sorted(blocks, key=len, reverse=True), start=1):
        ecount = G.subgraph(B).number_of_edges()
        print(f"   Block {i:>3}: |V|={len(B):>5}, |E|={ecount:>6}")

    # pick the largest block by number of vertices
    nodes_largest = max(blocks, key=len)
    H = G.subgraph(nodes_largest).copy()
    assert nx.is_biconnected(H), "Internal error: chosen subgraph is not biconnected."

    # extra global context
    print(f"[info] Chosen largest BiCC: |V|={H.number_of_nodes()}  |E|={H.number_of_edges()}")
    print(f"[info] Articulation points in original graph: {len(list(nx.articulation_points(G)))}")

    return H


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--in", dest="inp", required=True, help="Input SNAP edge list file")
    ap.add_argument("--out", dest="out", required=True, help="Output file for largest BiCC (u v per line)")
    args = ap.parse_args()

    print(f"[info] Loading graph from {args.inp} ...")
    G = load_graph(args.inp)
    print(f"[info] Loaded: |V|={G.number_of_nodes()}  |E|={G.number_of_edges()}")

    print("[info] Extracting largest biconnected component ...")
    H = largest_biconnected_component(G)
    print(f"[info] Largest BiCC: |V|={H.number_of_nodes()}  |E|={H.number_of_edges()}")

    print(f"[info] Writing edge list to {args.out}")
    nx.write_edgelist(H, args.out, data=False)

    print("[ok] Done.")

if __name__ == "__main__":
    main()
