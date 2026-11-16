#!/bin/sh
# coverage/1/tools/emu/sessions.sh — the checked-in capture sessions, run one at a time:
# batch A targets on 5 sessions, dead-code batches (D1/D2) on two of them.
GC_TREE=$(cd "$(dirname "$0")/../../../../../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
H=$(cd "$(dirname "$0")" && pwd); E=$(cd "$H/../../emu_scripts" && pwd)
run() { "$H/run_dbg.sh" "$1" "$2" "$E/$3.targets" >/dev/null; mv /tmp/m64-cov1/dbg/cap/$1 /tmp/m64-cov1/dbg/cap/$1.$3; echo "done $1 $3"; }
run tracksel_load 1500 cov1_A
run race_state 2400 cov1_A
run stunt 2400 cov1_A
run battle 2400 cov1_A
run menus 3900 cov1_A
run race_state 2400 cov1_D1
run menus 3900 cov1_D1
run race_state 2400 cov1_D2
run menus 3900 cov1_D2
