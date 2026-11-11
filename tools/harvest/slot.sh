#!/bin/sh
# tools/harvest/slot.sh CMD [ARG...] — run CMD in one of HARVEST_SLOTS (default 4) machine-wide
# heavy-job slots (docs/080). A slot is a directory lock /tmp/harvest-slots/<i> (mkdir is atomic)
# holding the owner's pid; a lock whose pid is gone is reclaimed. Every harvest shard takes a slot
# per emulator session and per oracle run, so 4 shards in parallel never run more than
# HARVEST_SLOTS heavy jobs together (the machine is shared with other lanes).
# Waiters are served first come, first served (batch 11): each waiter enqueues a ticket
# /tmp/harvest-slots/queue/<time><pid>.<pid> and only tries the slots while its ticket is among
# the oldest live tickets (as many as there are slots), so a job that has waited long is not
# starved by later arrivals that win the mkdir race. Dead waiters' tickets are dropped.
# EDITING THIS FILE: write a new file and mv it over (new inode). Running shells re-read their
# script by byte offset after each command; rewriting it in place makes them execute garbage.
#   HARVEST_SLOTS=N  HARVEST_SLOT_DIR=/tmp/harvest-slots
# Nested calls: a job that already holds a slot (HARVEST_IN_SLOT=1, exported below) runs its own
# heavy steps without taking another one, so a whole feed / eval / capture batch can run in ONE slot:
#   sh tools/harvest/slot.sh python3 tools/harvest/feed.py --shard S --jobs 1
if [ -n "${HARVEST_IN_SLOT:-}" ]; then "$@"; exit $?; fi
N=${HARVEST_SLOTS:-4}
L=${HARVEST_SLOT_DIR:-/tmp/harvest-slots}
Q="$L/queue"
mkdir -p "$L" "$Q"
T="$Q/$(date +%s)$(printf '%07d' $$).$$"
: > "$T"
got=""
trap 'rm -f "$T"; [ -n "$got" ] && rm -rf "$L/$got"' EXIT
trap 'exit 143' INT TERM
while [ -z "$got" ]; do
  front=""; k=0
  for t in $(ls "$Q" 2>/dev/null | sort); do
    p=${t##*.}
    if ! kill -0 "$p" 2>/dev/null; then rm -f "$Q/$t"; continue; fi
    k=$((k + 1)); [ $k -le "$N" ] && front="$front $t"
  done
  case " $front " in *" ${T##*/} "*)
    i=0
    while [ $i -lt "$N" ]; do
      if mkdir "$L/$i" 2>/dev/null; then echo $$ > "$L/$i/pid"; got=$i; break; fi
      p=$(cat "$L/$i/pid" 2>/dev/null)
      if [ -n "$p" ] && ! kill -0 "$p" 2>/dev/null; then rm -rf "$L/$i"; continue; fi
      i=$((i + 1))
    done ;;
  esac
  [ -n "$got" ] || sleep 2
done
rm -f "$T"
HARVEST_IN_SLOT=1; export HARVEST_IN_SLOT
"$@"
exit $?
