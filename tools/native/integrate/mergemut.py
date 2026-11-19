#!/usr/bin/env python3
"""merge per-function archive dirs (/tmp/native-integrate/mut*/<addr>/<part>.json) into tools/port/data/mutation/<part>.json"""
import glob, json, os, sys
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))
dest = ROOT + '/tools/port/data/mutation/'
n = 0
rows = []
home = {}
for pf in glob.glob(dest + '*.json'):
    for k in json.load(open(pf)):
        home.setdefault(k, os.path.basename(pf))
for d in sys.argv[1:]:
    for f in sorted(glob.glob(d + '/*/*.json')):
        part = os.path.basename(f)
        try:
            new = json.load(open(f))
        except Exception:
            continue
        for k, v in new.items():
            if not isinstance(v, dict):
                continue
            pt = home.get(k, part)
            tgt = dest + pt
            cur = json.load(open(tgt)) if os.path.exists(tgt) else {}
            cur[k] = v
            json.dump(cur, open(tgt, 'w'), indent=1, sort_keys=True)
            open(tgt, 'a').write('\n')
            home[k] = pt
            n += 1
            rows.append((k, v.get('killed'), v.get('mutants'), v.get('equivalent'), v.get('cases'), pt))
print(n, 'entries merged')
for r in rows:
    print('%-36s %s/%s eq %s cases %s %s' % r)
