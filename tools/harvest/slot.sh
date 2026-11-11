#!/bin/sh
# tools/harvest/slot.sh CMD [ARG...] — run CMD in one of HARVEST_SLOTS (default 4) machine-wide
# heavy-job slots (docs/080). A slot is a directory lock /tmp/harvest-slots/<i> (mkdir is atomic)
# holding the owner's pid; a lock whose pid is gone is reclaimed. Every harvest shard takes a slot
# per emulator session and per oracle run, so 4 shards in parallel never run more than
# HARVEST_SLOTS heavy jobs together (the machine is shared with other lanes).
#   HARVEST_SLOTS=N  HARVEST_SLOT_DIR=/tmp/harvest-slots
N=${HARVEST_SLOTS:-4}
L=${HARVEST_SLOT_DIR:-/tmp/harvest-slots}
mkdir -p "$L"
got=""
while [ -z "$got" ]; do
  i=0
  while [ $i -lt "$N" ]; do
    if mkdir "$L/$i" 2>/dev/null; then echo $$ > "$L/$i/pid"; got=$i; break; fi
    p=$(cat "$L/$i/pid" 2>/dev/null)
    if [ -n "$p" ] && ! kill -0 "$p" 2>/dev/null; then rm -rf "$L/$i"; continue; fi
    i=$((i + 1))
  done
  [ -n "$got" ] || sleep 2
done
trap 'rm -rf "$L/$got"' EXIT INT TERM
"$@"
rc=$?
exit $rc
