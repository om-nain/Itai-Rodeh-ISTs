#!/bin/bash
# ==========================================================
# run_full_pipeline.sh — Complete IST Pipeline Automation
# ==========================================================
# Usage:
#   ./run_full_pipeline.sh <input_graph.txt>
#
# Example:
#   ./run_full_pipeline.sh input.txt
#
# This script performs:
#   1. Extracts largest BiCC  → Graph.txt
#   2. Builds the project (CMake)
#   3. Chooses the first node in Graph.txt as ROOT
#   4. Runs ir_build (positional root mode) → out_ist/out.txt
#   5. Extracts S_edges.txt and T_edges.txt using awk
#   6. Verifies trees with ir_verify
#   7. Visualizes all graphs via visualize_ist.sh
# ==========================================================

set -e

# ----------------------------------------------------------
# 1. Parse arguments
# ----------------------------------------------------------
if [ $# -lt 1 ]; then
  echo "Usage: $0 <input_graph.txt>"
  exit 1
fi

INPUT_GRAPH="$1"
BICC_GRAPH="Graph.txt"
OUT_DIR="out_ist"

# ----------------------------------------------------------
# 2. Extract Largest BiCC
# ----------------------------------------------------------
echo "=========================================================="
echo "[step] Extracting largest BiCC from $INPUT_GRAPH ..."
echo "=========================================================="
python3 extract_largest_bicc.py --in "$INPUT_GRAPH" --out "$BICC_GRAPH"

# ----------------------------------------------------------
# 3. Build the Project (CMake)
# ----------------------------------------------------------
echo
echo "=========================================================="
echo "[step] Building project ..."
echo "=========================================================="
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j

# ----------------------------------------------------------
# 4. Select Root Node (first vertex in Graph.txt)
# ----------------------------------------------------------
echo
echo "=========================================================="
echo "[step] Selecting root node ..."
echo "=========================================================="
if ! ROOT=$(awk 'NF>=2 {print $1; exit}' "$BICC_GRAPH"); then
  echo "[error] Could not determine root node from $BICC_GRAPH"
  exit 2
fi
echo "[info] Root node selected: $ROOT"

# ----------------------------------------------------------
# 5. Run ir_build (Alternative Output Mode)
# ----------------------------------------------------------
echo
echo "=========================================================="
echo "[step] Running ir_build (positional root mode) ..."
echo "=========================================================="
mkdir -p "$OUT_DIR"
./build/ir_build "$BICC_GRAPH" "$ROOT" > "$OUT_DIR/out.txt"

# ----------------------------------------------------------
# 6. Extract S_edges.txt and T_edges.txt from output
# ----------------------------------------------------------
echo
echo "=========================================================="
echo "[step] Extracting tree edge lists ..."
echo "=========================================================="
awk '/^== Tree S/{flag=1;next}/^== Tree T/{flag=0} flag && !/^==/ {print}' \
  "$OUT_DIR/out.txt" > "$OUT_DIR/S_edges.txt"

awk '/^== Tree T/{flag=1;next} flag && !/^==/ {print}' \
  "$OUT_DIR/out.txt" > "$OUT_DIR/T_edges.txt"

if [ ! -s "$OUT_DIR/S_edges.txt" ] || [ ! -s "$OUT_DIR/T_edges.txt" ]; then
  echo "[error] Failed to extract S or T edges from out.txt"
  exit 3
fi
echo "[info] Extracted S_edges.txt and T_edges.txt successfully."

# ----------------------------------------------------------
# 7. Run Verification
# ----------------------------------------------------------
echo
echo "=========================================================="
echo "[step] Verifying edge independence ..."
echo "=========================================================="
./build/ir_verify "$BICC_GRAPH" "$OUT_DIR/S_edges.txt" "$OUT_DIR/T_edges.txt" --root "$ROOT"

# ----------------------------------------------------------
# 8. Visualize Graph + Trees
# ----------------------------------------------------------
echo
echo "=========================================================="
echo "[step] Visualizing results (overlaying S & T on input graph) ..."
echo "=========================================================="

chmod +x visualize_ist.sh
./visualize_ist.sh "$BICC_GRAPH" "$ROOT" "$OUT_DIR"

# ----------------------------------------------------------
# 9. Summary
# ----------------------------------------------------------
echo
echo "=========================================================="
echo "[done] Pipeline completed successfully!"
echo "=========================================================="
echo "Results:"
echo "  • $OUT_DIR/out.txt"
echo "  • $OUT_DIR/S_edges.txt"
echo "  • $OUT_DIR/T_edges.txt"
echo "  • $OUT_DIR/G.svg"
echo "  • $OUT_DIR/S.svg"
echo "  • $OUT_DIR/T.svg"
echo "  • $OUT_DIR/overlay.svg"
echo
echo "Tip: open overlay.svg in a browser or viewer."
echo "     macOS → open $OUT_DIR/overlay.svg"
echo "     Linux → xdg-open $OUT_DIR/overlay.svg"
