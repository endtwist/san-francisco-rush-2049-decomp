#!/bin/sh
# tools/plan/port_proto/run.sh — reproduce the porting-feasibility numbers.
#   ./run.sh            selection (25 functions): port + oracle + coverage
#   ./run.sh all        + every matched function with a real capture context
#   ./run.sh full       + transform census of all 929 + mutation testing
# Needs: python3, clang, xcrun llvm-cov/llvm-profdata (coverage), zlib.
# READ-ONLY on SFRush2049-decomp. Scratch output goes to $PP_SCRATCH.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
export PP_SCRATCH=${PP_SCRATCH:-${TMPDIR:-/tmp}/port_proto}
mkdir -p "$PP_SCRATCH"
cd "$HERE"
python3 tools/functable.py
if [ "${1:-}" = "full" ]; then python3 tools/port_all.py; fi
if [ "${1:-}" = "all" ] || [ "${1:-}" = "full" ]; then python3 tools/run_oracle.py ALL --cov | tail -3; fi
python3 tools/run_oracle.py --cov
if [ "${1:-}" = "full" ]; then python3 tools/mutate.py --per 8 | tail -1; fi
python3 tools/summarize.py
