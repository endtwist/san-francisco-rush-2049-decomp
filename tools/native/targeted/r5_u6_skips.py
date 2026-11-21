#!/usr/bin/env python3
"""r5_u6_skips.py FUNCTION LOG REGEX REASON -- append one row per failing case of a `diffcheck -v` log to tools/native/evidence/r5-U6-skips.tsv.

Only a failing case whose message matches REGEX is a domain case (a perturbed variant outside the function's domain, the reason says which);
a failing case of any other kind stops the tool. With `--print` the hashes are printed comma-joined (the argument of `diffcheck --skip`) and
nothing is written.
"""
import re
import sys

args = [a for a in sys.argv[1:] if a != '--print']
printing = '--print' in sys.argv
func, log, rx, reason = args[0], args[1], re.compile(args[2]), args[3] if len(args) > 3 else ''
hashes = []
for line in open(log):
    m = re.search(r'hash=([0-9a-f]{16}): (.*)$', line)
    if not m:
        continue
    if not rx.search(m.group(2)):
        sys.exit('not a domain case: ' + line.strip())
    hashes.append(m.group(1))
if printing:
    print(','.join(hashes))
else:
    out = open('tools/native/evidence/r5-U6-skips.tsv', 'a')
    for h in hashes:
        out.write('%s\t%s\t%s\n' % (func, h, reason))
    print(len(hashes), 'rows')
