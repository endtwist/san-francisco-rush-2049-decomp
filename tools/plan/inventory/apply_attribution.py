#!/usr/bin/env python3
"""apply_attribution.py — apply tools/plan/inventory/attribution.tsv (docs/110) to functions.csv in place.

    python3 -B tools/plan/inventory/apply_attribution.py [--check]

build_inventory.py reads attribution.tsv itself (rule "lane attribution", after every automatic rule except the
neighbour guess), but a full regeneration also refreshes every other column from the current tree, which is a
separate decision. This script changes ONLY the subsystem / subsystem_provenance of the rows listed in
attribution.tsv whose current subsystem is `unknown` or a neighbour / weak guess, with exactly the values
build_inventory.py would give them, and leaves every other row and column byte-identical.
--check: exit 1 if functions.csv would change (nothing written).
"""
import csv
import io
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent


def main():
    check = '--check' in sys.argv
    attr = {}
    for r in csv.DictReader((HERE / 'attribution.tsv').open(), delimiter='\t'):
        attr[(r['image'], int(r['addr'], 16))] = (
            r['subsystem'], f"lane attribution ({r['confidence']}): tools/plan/inventory/attribution.tsv, docs/110")
    src = (HERE / 'functions.csv').read_bytes().decode()
    rows = list(csv.reader(io.StringIO(src)))
    hdr = rows[0]
    ii, ia, isub, iprov = hdr.index('image'), hdr.index('addr'), hdr.index('subsystem'), hdr.index('subsystem_provenance')
    changed = 0
    for r in rows[1:]:
        k = (r[ii], int(r[ia], 16))
        if k not in attr:
            continue
        guess = r[isub] == 'unknown' or r[iprov].startswith(('neighbors', 'weak:', 'lane attribution'))
        if guess and (r[isub], r[iprov]) != attr[k]:
            r[isub], r[iprov] = attr[k]
            changed += 1
    out = io.StringIO()
    csv.writer(out, lineterminator='\r\n').writerows(rows)
    if check:
        print('apply_attribution: %d rows would change' % changed)
        sys.exit(1 if changed else 0)
    if changed:
        (HERE / 'functions.csv').write_bytes(out.getvalue().encode())
    print('apply_attribution: %d rows attributed (%d listed)' % (changed, len(attr)))


if __name__ == '__main__':
    main()
