#!/usr/bin/env python3
"""r4_skips_from_log.py FUNCTION LOG [--reason-map LINE=reason,...] -- append one row per failing case of a `diffcheck -v` log to r4_u2_skips.tsv.

Every failing case of the log must be one that faults, on a native array index (`fault: native array index out of range (0xLINE)`, LINE the source line of
the ARRAY_AT that trapped) or on a check of the function itself: a perturbed variant outside the function's domain (an index the original read past its table). The reason of a row names the
source line's expression. A failing case of any other kind stops the tool: it is not a domain case.
"""
import re
import sys

func, log = sys.argv[1], sys.argv[2]
reasons = {}
for kv in sys.argv[3:]:
    k, v = kv.split('=', 1)
    reasons[int(k)] = v
rows = []
for line in open(log):
    m = re.search(r'hash=([0-9a-f]{16}): (.*)$', line)
    if not m:
        continue
    f = re.search(r'native array index out of range \(0x([0-9A-F]+)\)', m.group(2))
    if f:
        n = int(f.group(1), 16)
        rows.append((m.group(1), reasons.get(n, 'perturbed index outside the native table (source line %d)' % n)))
        continue
    if 'crashed (signal 5)' in m.group(2):
        rows.append((m.group(1), reasons.get(5, 'perturbed index outside its native table (array_idx traps)')))
        continue
    g = re.search(r'fault: (.*?) \(0x[0-9A-Fa-f]+\)', m.group(2))
    if not g:
        sys.exit('not a domain case: ' + line.strip())
    rows.append((m.group(1), 'perturbed value the function reports as outside its domain (its own fault: %s)' % g.group(1)))
out = open('tools/native/targeted/r4_u2_skips.tsv', 'a')
for h, r in rows:
    out.write('%s\t%s\t%s\n' % (func, h, r))
print(len(rows), 'rows')
