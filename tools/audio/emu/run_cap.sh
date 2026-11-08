#!/bin/bash
# run_cap.sh OUTNAME FRAMES [buttonscript]  -- headless run, captures AI output
ROM="/Users/joshuagross/Source/rush-2149/San Francisco Rush 2049 (USA).z64"
D=/tmp/m64-audio/emu; OUT=$1; N=$2; BS=$3
rm -f $D/cmd $D/frameinfo; echo "0 0x00000000" > $D/buttons.txt
export M64AUDIOCAP=$D/$OUT.raw
( while true; do
    f=$(awk '{print $2}' $D/frameinfo 2>/dev/null); f=${f:-0}
    if [ -n "$BS" ]; then bash "$BS" "$f"; fi
    if [ "$f" -ge "$N" ]; then echo "dump $D/$OUT.rdram" > $D/cmd; sleep 1; echo quit > $D/cmd; break; fi
    sleep 0.2; done ) &
$D/m64ctl "$ROM" $D > $D/$OUT.log 2>&1
wait
ls -la $D/$OUT.raw; cat $D/$OUT.raw.rate | head
