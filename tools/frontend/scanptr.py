import sys,json; sys.path.insert(0,'/Users/joshuagross/Source/rush-2149-rebuild/tools/frontend'); import rdram
syms=json.load(open('/Users/joshuagross/Source/rush-2149-rebuild/SFRush2049-decomp/data/rom_symbols.json'))
fns=set(f['vram'] for s in syms if s['name']=='ovl1' for f in s['functions'])
r=rdram.load(sys.argv[1])
hits={}
for a in range(0x80000000,0x80800000,4):
  v=r.u32(a)
  if v in fns and not (0x8038A400<=a<0x803AF980) and not (0x803B0000<=a<0x803BB380):
    hits.setdefault(v,[]).append(a)
for v in sorted(hits): print(f'{v:08X}', ' '.join(f'{x:08X}' for x in hits[v][:12]))
