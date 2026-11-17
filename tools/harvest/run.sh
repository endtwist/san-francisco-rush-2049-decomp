#!/bin/sh
# tools/harvest/run.sh — harvest10 pipeline for one shard (docs/080).
#
#   run.sh --shard NAME [--names a,b] [--sessions s1,s2] [--steps capture,feed,eval] [--prune]
#          [--per-session K] [--sessions-per-fn S] [--keep K]
#
# A shard is a function subset (tools/harvest/shards/NAME.tsv, from worklist.py) with its own
# emulator copy /tmp/m64-harvest-NAME, its own dumps dumps/harvest10/NAME/ and its own case
# files game/tests/oracle{,_<b>}/test/cases_gate_harvest_NAME.txt: shards never write the
# same file and can run in parallel. Every heavy job (emulator session, oracle run) takes a
# machine-wide slot (tools/harvest/slot.sh, HARVEST_SLOTS=4 by default).
# Steps: capture (capture.py: scripted sessions + entry captures), feed (feed.py: judge every
# capture ROM vs C, keep agreeing evidence-adding lines, FINDINGs aside), eval (eval.py:
# reclassify the shard's functions). feed/eval need the part oracles built in GC_BUILD_DIR
# (game/tests/oracle/test.sh, game/tests/oracle_<b>/test.sh). Mutation for newly V2 functions:
#   GC_BUILD_DIR=... python3 tools/port/mutgate.py --names a,b   (wave 1)
#   GC_BUILD_DIR=... python3 tools/port/mutgate_w2.py --batch B --names a,b   (wave 2)
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
SHARD=""; NAMES=""; SESSIONS=""; STEPS="capture,feed,eval"; PRUNE=""; PS=""; SPF=""; KEEP=""
while [ $# -gt 0 ]; do
  case "$1" in
    --shard) SHARD=$2; shift 2;;
    --names) NAMES=$2; shift 2;;
    --sessions) SESSIONS=$2; shift 2;;
    --steps) STEPS=$2; shift 2;;
    --prune) PRUNE=--prune; shift;;
    --per-session) PS="--per-session $2"; shift 2;;
    --sessions-per-fn) SPF="--sessions-per-fn $2"; shift 2;;
    --keep) KEEP="--keep $2"; shift 2;;
    *) echo "usage: run.sh --shard NAME [--names ..] [--sessions ..] [--steps capture,feed,eval] [--prune]"; exit 2;;
  esac
done
[ -n "$SHARD" ] || { echo "run.sh: --shard NAME required"; exit 2; }
[ -f "$HERE/shards/$SHARD.tsv" ] || python3 "$HERE/worklist.py"
[ -f "$HERE/shards/$SHARD.tsv" ] || { echo "run.sh: no shard $SHARD (tools/harvest/shards/)"; exit 2; }
N=${NAMES:+--names $NAMES}
S=${SESSIONS:+--sessions $SESSIONS}
echo "== harvest10 shard $SHARD (GC_BUILD_DIR=${GC_BUILD_DIR:-unset}, slots ${HARVEST_SLOTS:-4})"
case ",$STEPS," in *,capture,*)
  python3 "$HERE/capture.py" --shard "$SHARD" $N $S $PS $SPF || { rc=$?; [ $rc = 2 ] && echo "SKIP capture (no ROM / emulator tree)" || exit $rc; };;
esac
case ",$STEPS," in *,feed,*) python3 "$HERE/feed.py" --shard "$SHARD" $N $KEEP $PRUNE;; esac
case ",$STEPS," in *,eval,*) python3 "$HERE/eval.py" --shard "$SHARD" $N;; esac
