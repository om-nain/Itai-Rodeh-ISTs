#!/bin/bash
# ==========================================================
# visualize_ist.sh — Large-Graph Friendly Version
# ==========================================================
# Usage:
#   ./visualize_ist.sh <GRAPH.txt> <ROOT_LABEL> <OUT_DIR>
#
# Example:
#   ./visualize_ist.sh Graph.txt 3466 out_ist
#
# Notes:
#   - G.svg      : overlays BiCC (Graph.txt) over input.txt (with sampling).
#   - overlay.svg: shows S & T trees over input.txt (with sampling).
#   - S.svg/T.svg: radial tree layouts, sampled if very large.
#
# Tunables (environment variables):
#   MAX_BG_EDGES    : max edges from input.txt in background (default: 150000)
#   MAX_BICC_EDGES  : max edges from Graph.txt in G.svg foreground (default: 150000)
#   MAX_TREE_EDGES  : max edges from S/T trees (default: 80000)
#   LAYOUT_MAXITER  : sfdp iterations (default: 300)
# ==========================================================

set -euo pipefail

# ----------------------------------------------------------
# 0. Tunable parameters (with sane defaults)
# ----------------------------------------------------------
MAX_BG_EDGES="${MAX_BG_EDGES:-150000}"
MAX_BICC_EDGES="${MAX_BICC_EDGES:-150000}"
MAX_TREE_EDGES="${MAX_TREE_EDGES:-80000}"
LAYOUT_MAXITER="${LAYOUT_MAXITER:-300}"

# ----------------------------------------------------------
# 1. Parse arguments
# ----------------------------------------------------------
if [ $# -lt 3 ]; then
  echo "Usage: $0 <GRAPH.txt> <ROOT_LABEL> <OUT_DIR>" >&2
  exit 1
fi

RAW_GRAPH="$1"   # typically Graph.txt (largest BiCC)
ROOT="$2"
OUT="$3"

# ----------------------------------------------------------
# 2. Resolve Absolute Paths (macOS-safe)
# ----------------------------------------------------------
if command -v realpath >/dev/null 2>&1; then
  GRAPH="$(realpath "$RAW_GRAPH")"
  mkdir -p "$OUT"
  ABS_OUT="$(realpath "$OUT")"
else
  GRAPH="$(cd "$(dirname "$RAW_GRAPH")"; pwd)/$(basename "$RAW_GRAPH")"
  mkdir -p "$OUT"
  ABS_OUT="$(cd "$OUT"; pwd)"
fi

echo "[info] Visualizing from:"
echo "  Graph file : $GRAPH"
echo "  Root label : $ROOT"
echo "  Output dir : $ABS_OUT"
echo

# ----------------------------------------------------------
# 3. Helpers: edge counting & sampling
# ----------------------------------------------------------

# Count edges = non-comment lines with >=2 fields
count_edges() {
  local file="$1"
  if [ ! -f "$file" ]; then
    echo 0
    return
  fi
  awk '!/^[[:space:]]*#/ && NF>=2 {c++} END{print c+0}' "$file"
}

# Emit sampled edges from a file as DOT edges
# Args: file max_edges color penwidth
emit_sampled_edges() {
  local file="$1"
  local max_edges="$2"
  local color="$3"
  local penwidth="$4"

  if [ ! -f "$file" ]; then
    return
  fi

  local total
  total=$(count_edges "$file")
  if [ "$total" -eq 0 ]; then
    return
  fi

  local step=1
  if [ "$total" -gt "$max_edges" ]; then
    step=$(( (total + max_edges - 1) / max_edges ))
    echo "  // [info] sampling $file: total=$total, step=$step, max=$max_edges" >&2
  else
    echo "  // [info] using all $total edges from $file" >&2
  fi

  awk -v step="$step" -v color="$color" -v pen="$penwidth" '
    !/^[[:space:]]*#/ && NF>=2 {
      idx++
      if (idx % step == 0) {
        printf "%s -- %s [color=\"%s\", penwidth=%s];\n", $1, $2, color, pen
      }
    }' "$file"
}

# Generate a DOT for a tree from S_edges/T_edges with optional sampling
# Args: in_file out_dot color
gen_tree_dot() {
  local in_file="$1"
  local out_dot="$2"
  local color="$3"

  if [ ! -f "$in_file" ]; then
    echo "[warn] $in_file not found. Skipping." >&2
    return 1
  fi

  local total
  total=$(count_edges "$in_file")
  if [ "$total" -eq 0 ]; then
    echo "[warn] $in_file has no edges. Skipping." >&2
    return 1
  fi

  local step=1
  if [ "$total" -gt "$MAX_TREE_EDGES" ]; then
    step=$(( (total + MAX_TREE_EDGES - 1) / MAX_TREE_EDGES ))
    echo "[info] Tree $in_file is large: total=$total, sampling step=$step (max=$MAX_TREE_EDGES)" >&2
  fi

  awk -v c="$color" -v r="$ROOT" -v step="$step" '
    BEGIN {
      print "graph T {layout=twopi; root=" r "; ranksep=0.5; overlap=false; splines=true;";
      print "node [shape=circle, width=0.2, fontsize=8, style=filled, fillcolor=white];";
      print "edge [color=" c ", penwidth=1.5];";
    }
    !/^[[:space:]]*#/ && NF>=2 {
      idx++
      if (idx % step == 0) {
        print $1 " -- " $2 ";";
      }
    }
    END {
      print "}";
    }
  ' "$in_file" > "$out_dot"
}

# ----------------------------------------------------------
# 4. Setup Output Directory
# ----------------------------------------------------------
cd "$ABS_OUT"

echo "[info] Processing graph..."
INPUT_GRAPH="../input.txt"

if [ ! -f "$INPUT_GRAPH" ]; then
  echo "[warn] input.txt not found in parent directory — background will be empty in overlays."
else
  echo "[info] Found input.txt for background overlay."
fi

# ==========================================================
# (a) G.svg — overlay of BiCC (Graph.txt) over input.txt
# ==========================================================
echo "[step] Generating BiCC overlay (G.svg using input.txt + Graph.txt)"

{
  echo "graph G {"
  echo "  layout=sfdp;"
  echo "  overlap=prism;"
  echo "  overlap_scaling=2;"
  echo "  splines=false;"
  echo "  node [shape=point, width=0.05, color=\"#555555\"];"

  # 1️⃣ Background: full input graph (light grey, sampled)
  if [ -f "$INPUT_GRAPH" ]; then
    emit_sampled_edges "$INPUT_GRAPH" "$MAX_BG_EDGES" "#dddddd" "0.4"
  fi

  # 2️⃣ Foreground: BiCC edges (dark grey/black, sampled)
  if [ -f "$GRAPH" ]; then
    emit_sampled_edges "$GRAPH" "$MAX_BICC_EDGES" "#333333" "0.8"
  else
    echo "  // [warn] BiCC graph file not found: $GRAPH" >&2
  fi

  echo "}"
} > G.dot

sfdp -x -Gmaxiter="$LAYOUT_MAXITER" -Tsvg G.dot -o G.svg

# ==========================================================
# (b) Tree S and T — radial layout (twopi), with sampling
# ==========================================================
echo "[step] Generating individual trees (S.svg / T.svg)"

# Tree S
if gen_tree_dot "S_edges.txt" "S.dot" "red"; then
  twopi -Tsvg S.dot -o S.svg || echo "[warn] twopi failed on S.dot" >&2
else
  echo "[warn] Skipping S.svg" >&2
fi

# Tree T
if gen_tree_dot "T_edges.txt" "T.dot" "blue"; then
  twopi -Tsvg T.dot -o T.svg || echo "[warn] twopi failed on T.dot" >&2
else
  echo "[warn] Skipping T.svg" >&2
fi

# ==========================================================
# (c) overlay.svg — trees over input graph
# ==========================================================
echo "[step] Generating overlay (overlay.svg using input.txt + S/T trees)"

{
  echo "graph Overlay {"
  echo "  layout=sfdp;"
  echo "  overlap=prism;"
  echo "  overlap_scaling=2;"
  echo "  splines=false;"
  echo "  node [shape=point, width=0.08, color=\"#555555\"];"

  # 1️⃣ Background — original graph (sampled)
  if [ -f "$INPUT_GRAPH" ]; then
    emit_sampled_edges "$INPUT_GRAPH" "$MAX_BG_EDGES" "#eeeeee" "0.5"
  fi

  # 2️⃣ Tree S (red) — no sampling here, we already did for S.dot;
  #    but for overlay, we can re-sample lightly for safety.
  if [ -f "S_edges.txt" ]; then
    emit_sampled_edges "S_edges.txt" "$MAX_TREE_EDGES" "red" "1.2"
  fi

  # 3️⃣ Tree T (blue)
  if [ -f "T_edges.txt" ]; then
    emit_sampled_edges "T_edges.txt" "$MAX_TREE_EDGES" "blue" "1.2"
  fi

  # 4️⃣ Root node highlight
  echo "  $ROOT [shape=circle, width=0.3, style=filled, fillcolor=\"gold\", label=\"\"];"
  echo "}"
} > overlay.dot

sfdp -x -Gmaxiter="$LAYOUT_MAXITER" -Tsvg overlay.dot -o overlay.svg

# ==========================================================
# (d) Summary
# ==========================================================
echo
echo "[done] SVG files generated in $ABS_OUT/:"
ls -1 "$ABS_OUT" | grep -E '\.svg$' || true
echo
echo "Tip: open overlay.svg in a browser or image viewer."
echo "      macOS → open \"$ABS_OUT/overlay.svg\""
echo "      Linux → xdg-open \"$ABS_OUT/overlay.svg\""
