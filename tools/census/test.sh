#!/bin/bash
# ROM census validation. ROM-only + the persisted PI-DMA logs in dmalogs/.
#  1. rom_map.json is exactly what build_rom_map.py regenerates from the ROM (+ observed.json)
#  2. the map tiles the 12 MB ROM with no gap/overlap; every resource / code image re-decodes to
#     its recorded size + sha1; padding is uniform; all request-API call sites are documented and
#     none sets up a constant id 0x45-0x4B (check_map.py)
#  3. negative control: a map with one region shifted by 1 byte must FAIL check_map.py
#  4. every PI DMA observed in the emulator (all scenarios in dmalogs/) lands inside a labelled
#     region; stream read-ahead never runs more than 0x2000 past the region it continues
#  5. the cut-content extraction is reproducible (assets/cut/manifest.json regenerates identically)
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT
cd "$HERE"
echo "== 1. regenerate rom_map.json"
python3 build_rom_map.py --out "$TMP/rom_map.json" >/dev/null
cmp -s "$TMP/rom_map.json" rom_map.json || { echo "FAIL: rom_map.json is stale (rerun build_rom_map.py)"; exit 1; }
echo "ok: identical"
echo "== 2. coverage / content / static load sites"
python3 check_map.py rom_map.json
echo "== 3. negative control"
python3 - "$TMP/rom_map.json" "$TMP/bad.json" <<'EOF'
import json, sys
m = json.load(open(sys.argv[1]))
g = [x for x in m['regions'] if x['kind'] == 'resource'][100]
g['start'] = '0x%06X' % (int(g['start'], 16) + 1); g['size'] -= 1
json.dump(m, open(sys.argv[2], 'w'))
EOF
if python3 check_map.py "$TMP/bad.json" >/dev/null 2>&1; then echo "FAIL: corrupted map passed"; exit 1; fi
echo "ok: corrupted map rejected"
echo "== 4. emulator PI-DMA attribution"
python3 analyze.py --check
echo "== 5. cut-content extraction reproducible"
python3 extract_cut.py --out "$TMP/cut" >/dev/null
if [ -f "$ROOT/assets/cut/manifest.json" ]; then
python3 - "$TMP/cut/manifest.json" "$ROOT/assets/cut/manifest.json" <<'EOF'
import json, sys
a, b = (json.load(open(p)) for p in sys.argv[1:])
assert a == b, 'assets/cut/manifest.json differs from a fresh extraction'
print('ok: %d cut items, manifest identical' % len(a['items']))
EOF
else
echo "SKIP: assets/cut not extracted (./extract.sh writes it)"
fi
echo "ALL CENSUS TESTS PASSED"
