#!/bin/sh
# Re-capture the doc-055 emulator runs into /tmp/m64-debugmenu/run{1,2}
# (screens .raw -> .png, RDRAM dumps, trace.log). One emulator instance at a time.
set -e
D=$(cd "$(dirname "$0")" && pwd); F=$D/../../gamecore/debugmenu/fixtures
ROM=${GC_ROM:-$D/../../San Francisco Rush 2049 (USA).z64}
"$D/build_emu.sh"
for r in 1 2; do
  O=/tmp/m64-debugmenu/run$r; mkdir -p $O
  /tmp/m64-debugmenu/m64dm "$ROM" "$F/emu_run${r}_script.txt" $O > $O/stdout.log 2>&1
  for f in $O/*.raw; do python3 -I "$D/raw2png.py" "$f" "${f%.raw}.png"; done
done
echo "done: /tmp/m64-debugmenu/run1 run2"
