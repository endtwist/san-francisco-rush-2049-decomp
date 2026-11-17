#!/bin/sh
# tools/coverage/run_all.sh — cov10 whole-game reach map, end to end.
#   sh tools/coverage/run_all.sh            report only (committed data; works from a clean checkout)
#   sh tools/coverage/run_all.sh --capture  + build the private emulator, run every session, rebuild reach/*.tsv
#   sh tools/coverage/run_all.sh --evidence + refresh data/evidence.tsv from tools/port/report.py ($GC_BUILD_DIR)
# Capture needs the local-only harness/m64core-dbg tree, Homebrew mupen64plus 2.6.0 and the ROM
# (repo root or $RUSH_ROM); without them that step prints SKIP and the report uses the committed reach data.
set -u
D=$(cd "$(dirname "$0")" && pwd)
for a in "$@"; do
  case "$a" in
    --capture)
      sh "$D/emu/build.sh"; rc=$?
      if [ $rc = 0 ]; then
        python3 "$D/run_sessions.py" --jobs "${COV_JOBS:-6}"; rc=$?
        [ $rc = 2 ] || python3 "$D/reachmap.py" build || exit 1
      elif [ $rc != 2 ]; then echo "FAIL: emulator build"; exit 1; fi ;;
    --evidence) python3 "$D/reachmap.py" evidence || exit 1 ;;
  esac
done
python3 "$D/reachmap.py" report || exit 1
python3 - "$D" <<'PY' || exit 1
import json, sys, os
d = sys.argv[1]
r = json.load(open(os.path.join(d, 'data/reachmap.json')))
f = json.load(open(os.path.join(d, 'features.json')))['features']
assert r['entered_total'] > 0 and r['gaps'], 'empty reach map'
ids = {x['id'] for x in f}
assert len(ids) == len(f), 'duplicate feature id'
assert not r.get('dead_but_entered'), 'dead (references/hidden-and-cut-content.md a/b/e) but entered: %s' % r['dead_but_entered']
dead = set(r['dead'])
assert not [g for g in r['gaps'] if '%s:%s' % (g['image'], g['addr']) in dead], 'dead function in gaps'
hw = r.get('hwonly_live', {'v3': 0, 'functions': 0})
print('OK cov10: %d features, %d sessions, %d functions entered (%d blind spots), %d gaps, %d dead, live done %d of %d, V3 %d (%d HWONLY excluded), thin V3 %d, attribution weaker %d' % (
    len(f), len(r['sessions']), r['entered_total'], len(r['entered_blind_spot']), len(r['gaps']), r['dead_total'], r['done_live'],
    r['live_total'], r['inventory_classes'].get('V3', 0), hw['v3'], r['thin_evidence']['total'], len(r['attribution']['weaker'])))
PY
