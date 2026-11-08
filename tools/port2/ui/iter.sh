#!/bin/sh
# tools/port2/ui/iter.sh NAME[,NAME] [-v] — regenerate variants for NAME(s), refresh
# cases (argmaps), run the variant oracle on them. Inner loop of hand decompilation.
set -e
H=$(cd "$(dirname "$0")" && pwd)
N=$1; shift
python3 -B "$H/gen.py" $(echo "$N" | tr ',' ' ') >/dev/null
python3 -B "$H/discover.py" >/dev/null
python3 -B "$H/vtest.py" -f "$N" "$@" | grep -v ' -$'
