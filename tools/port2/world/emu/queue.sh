#!/bin/sh
# tools/port2/world/emu/queue.sh — run capture sessions one after another (one emulator
# instance at a time). Lines of sessions/queue.txt: SESSION FRAMES INPUT STATE|- [TARGETS]
H=$(cd "$(dirname "$0")" && pwd)
Q=${1:-$H/sessions/queue.txt}
while read -r s f inp st tg; do
  case "$s" in ''|'#'*) continue ;; esac
  [ "$st" = "-" ] && st=""
  echo "== $s ($f frames, input $inp, state ${st:-none})"
  W2_INPUT=$inp W2_LOAD_STATE=$st sh "$H/run_session.sh" "$s" "$f" "${tg:-$H/sessions/untested.targets}"
done < "$Q"
echo "queue done"
