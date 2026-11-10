#!/bin/sh
# tools/audio/boot/oracle1.sh CASEFILE FUNC[,FUNC..] [oracle opts] — build the musyx batch oracle and
# the shared evidence oracle (same objects as gamecore/wave2/musyx/test.sh + tools/port/w2_evidence.sh)
# and run CASEFILE for the named functions through BOTH (docs/063 sec. 11; development helper).
set -e
ROOT=$(cd "$(dirname "$0")/../../.." && pwd)
D=$ROOT/gamecore/wave2/musyx
GCB=${GC_BUILD_DIR:-/tmp/audio-build6}
B=$GCB/wave2-musyx/test
E=$B/evidence
mkdir -p "$E"
CF=$1; F=$2; shift 2
make -s -C "$D" -j8 BUILD="$B" oracle >/dev/null
LINK=$(make -n -B -C "$D" BUILD="$B" oracle 2>/dev/null | grep -E -- "-o +$B/oracle([ \"]|\$)" | tail -1)
OBJS=$(echo "$LINK" | tr ' "' '\n\n' | grep -E '\.o$' | grep -vE '/(w2_oracle|oracle_w2|oracle)\.o$')
PRT=$ROOT/gamecore/ported/rt
[ "$E/oracle.o" -nt "$PRT/oracle.c" ] || cc -O2 -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w -I$PRT -I$ROOT/gamecore/core -I$ROOT/gamecore -c "$PRT/oracle.c" -o "$E/oracle.o"
cc -o "$E/oracle1" $OBJS "$E/oracle.o" -lz -lm
export ROOT M64CTL=${M64CTL:-$ROOT/dumps/m64ctl} W2CAP=${W2CAP:-$ROOT/dumps/m64-w2-musyx/cap}
echo "== batch oracle =="
"$B/oracle" "$CF" -k "$D/known_failures.txt" -a "$D/ipa_maps.txt" -f "$F" "$@" | grep -vE '^UNTESTED' | grep -v '^$' | tail -n +1
echo "== evidence oracle =="
"$E/oracle1" "$CF" -k "$D/known_failures.txt" -a "$D/ipa_maps.txt" -z "$ROOT/tools/port/data/fninfo.tsv" -f "$F" "$@" | grep -vE '^UNTESTED' | grep -v '^$'
