# Extract Largest BiCC:

python3 extract_largest_bicc.py --in <input_graph.txt> --out <output_graph.txt>



# Build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j


# Output Trees Edgelists

# Can use any node as root.
# Replace <GRAPH.txt> and <ROOT_LABEL>
./build/ir_build <GRAPH.txt> --root <ROOT_LABEL> --out out_ist --quiet
# Outputs:
#   out_ist/S_edges.txt
#   out_ist/T_edges.txt


# Alternative for above:(Use this):

# Run with positional root (no flags)
./build/ir_build <GRAPH.txt> <ROOT_LABEL> > out_ist/out.txt

# Extract S and T edges from the output into separate files
awk '/^== Tree S/{flag=1;next}/^== Tree T/{flag=0} flag && !/^==/ {print}' out_ist/out.txt > out_ist/S_edges.txt
awk '/^== Tree T/{flag=1;next} flag && !/^==/ {print}' out_ist/out.txt > out_ist/T_edges.txt





# Verification

./build/ir_verify <GRAPH.txt> out_ist/S_edges.txt out_ist/T_edges.txt --root <ROOT_LABEL>

# Expected: [OK] Both are spanning trees and root->v paths are edge-disjoint for all vertices.


# Visualization:

chmod +x visualize_ist.sh

# After running ir_build etc.
./visualize_ist.sh <GRAPH.txt> <ROOT_LABEL> out_ist


