import json,glob,os,sys
# usage: combine.py DIR... (names under /tmp/native-r4-int/w, later directories override earlier ones)
res={}
for d in (sys.argv[1:] or ('res6','res7','res8','res9','res10')):
    for f in sorted(glob.glob('/tmp/native-r4-int/w/%s/*.json'%d)):
        if f.endswith('.mut.json'): continue
        try: j=json.load(open(f))
        except Exception: continue
        for r in j: res[r['addr']]=r
json.dump(list(res.values()),open('/tmp/native-r4-int/w/dc_final.json','w'))
import collections
print(len(res),collections.Counter(r['status'] for r in res.values()), sum(r['cases'] for r in res.values() if r['status']=='PASS'))
