#!/bin/sh
# coverage/2/tools/oracle2/build.sh — RETIRED oracle2 build (docs/059 sec. 10).
# Every oracle2 feature (patch=/pre=/regs=/stopat=/inject=/ignore=, direct
# args=, -K caller-stack comparison (default on), -R read/write sets, -S output
# signatures, -D diffs) now lives in the stock gamecore/ported/rt/oracle.c, so
# "oracle2" is the stock oracle: this builds it (`make oracle`, optionally with
# extra cc flags, e.g. -fprofile-instr-generate -fcoverage-mapping for COV=1)
# and installs it as PORTED_BUILD_DIR/cov2/oracle2/oracle2 for run.sh, pert.py,
# run_oracle2.py --o2 and linecov.py --o2. The old mk_oracle2.py text patcher
# (whose anchors no longer exist) is gone; held-back ports are not registered
# (tools/port/data/holdback.txt keeps them out of every oracle).
#   build.sh [PORTED_BUILD_DIR] [extra cc flags...]  -> PORTED_BUILD_DIR/cov2/oracle2/oracle2
GC_TREE=$(cd "$(dirname "$0")/../../../../../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
set -eu
H=$(cd "$(dirname "$0")" && pwd)
P=$(cd "$H/../../../.." && pwd)            # gamecore/ported
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}
B=${1:-$GCB/ported}; [ $# -gt 0 ] && shift
O="$B/cov2/oracle2"; mkdir -p "$O"
if [ $# -gt 0 ]; then
  make -s -C "$P" -j8 BUILD="$B" "CC=cc $*" oracle >/dev/null
else
  make -s -C "$P" -j8 BUILD="$B" oracle >/dev/null
fi
cp "$B/oracle" "$O/oracle2"
echo "$O/oracle2"
