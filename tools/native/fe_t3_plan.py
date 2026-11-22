#!/usr/bin/env python3
"""Writes tools/native/fe_t3_plan.json: the front-end register-level translations in
game/frontend/fe_t3_gen.c (by ROM address), the native C implementation of each address
elsewhere in game/ (PPPortInfo registration, game/runtime/manifest.tsv row, ROM: header),
the callers of each translation, and the lane split of the functions with no native
implementation. Run from the repo root: python3 tools/native/fe_t3_plan.py"""
import collections, json, os, re, subprocess

GEN = 'game/frontend/test/mirror/fe_t3_gen.c'
OUT = 'tools/native/fe_t3_plan.json'

def is_test(root):
    return '/test' in root + '/' or root.endswith('/tests')

lines = open(GEN).read().split('\n')
defs = []
for i, l in enumerate(lines):
    m = re.match(r'^void (fe_t3_([0-9A-F]{8}))\(FeCpu \*c\)$', l)
    if m: defs.append([i, m.group(2), m.group(1)])
tbl = [i for i, l in enumerate(lines) if l.startswith('const struct { u32 addr')][0]
table_addrs = re.findall(r'^    \{0x([0-9A-F]{8})u, fe_t3_', '\n'.join(lines), re.M)
funcs = {}
firsts = []
for i, a, name in [(d[0], d[1], d[2]) for d in defs]:
    s = i
    while s > 0 and (lines[s - 1].startswith(' *') or lines[s - 1].startswith('/*')): s -= 1
    firsts.append(s)
for k, (i, a, name) in enumerate(defs):
    end = firsts[k + 1] if k + 1 < len(defs) else tbl
    funcs[a] = dict(name=name, first_line=firsts[k] + 1, last_line=end, lines=end - firsts[k])
assert sorted(funcs) == sorted(table_addrs), 'table and definitions differ'

# translated callers: fe_t3_call(c, 0xADDR) inside another translation
tcallers = collections.defaultdict(set)
for k, (i, a, name) in enumerate(defs):
    end = defs[k + 1][0] if k + 1 < len(defs) else tbl
    for l in lines[i:end]:
        for m in re.finditer(r'fe_t3_call\(c, 0x([0-9A-F]{8})u\)', l):
            tcallers[m.group(1)].add(a)

# native implementations
ports = collections.defaultdict(list)
prx = re.compile(r'PPPortInfo\s+(\w+)\s*=\s*\{\s*"(\w+)"\s*,\s*0x([0-9A-Fa-f]{8})u?\s*,[^}]*?\'(\w)\'\s*\}')
manifest = {}
for l in open('game/runtime/manifest.tsv').read().split('\n')[1:]:
    p = l.split('\t')
    if len(p) >= 7: manifest[p[0][2:].upper()] = dict(file=p[6], function=p[1], origin=p[4])
hdr = collections.defaultdict(list)
hrx = re.compile(r'^\s*\*?\s*ROM:\s*(.*)$')
ncallers = collections.defaultdict(set)
files_src = {}
for root, ds, fs in os.walk('game'):
    if is_test(root): continue
    for f in fs:
        if not f.endswith(('.c', '.h', '.inc')): continue
        p = os.path.join(root, f)
        if p == GEN: continue
        t = open(p, errors='replace').read()
        files_src[p] = t
        for m in prx.finditer(t):
            a = m.group(3).upper()
            if a in funcs: ports[a].append(dict(file=p, function=m.group(2), origin=m.group(4)))
        for l in t.split('\n'):
            m = hrx.match(l)
            if m:
                for a in re.findall(r'0x(8[0-9A-Fa-f]{7})', m.group(1)):
                    if a.upper() in funcs and p.endswith('.c'): hdr[a.upper()].append(dict(file=p, line=l.strip()))
            elif not l.lstrip().startswith(('*', '/*', '//')):
                for a in re.findall(r'0x(8[0-9A-Fa-f]{7})u', l):
                    if a.upper() in funcs: ncallers[a.upper()].add(p)
fe_reg = {}
rt = open('game/frontend/fe_registry.c').read()
for m in re.finditer(r'\{0x([0-9A-F]{8})u, (\w+), "(\w+)"\}', rt):
    fe_reg[m.group(1)] = dict(file='game/frontend/fe_registry.c', adapter=m.group(2), name=m.group(3))
allow = set(re.findall(r'0x([0-9A-F]{8})u', open('game/frontend/fe_frontend.c').read().split('fe_allow[]')[1].split('};')[0]))

# a native file counts as typed-native, or still on emulated memory, by its call/memory helpers
def emu_marks(p):
    t = files_src[p]
    return len(re.findall(r'\bpp_(?:ld|st)_|\bpp_call_|\bCI\(|\bCV\(|\bfe_r(?:8|16|32)\(|\bfe_w(?:8|16|32)\(', t))
out = []
for a in sorted(funcs):
    pl = ports.get(a, [])
    impl = None
    if pl:
        prim = pl[0]
        impl = dict(file=prim['file'], function=prim['function'], origin=prim['origin'], via='PPPortInfo')
        if len(pl) > 1: impl['also'] = pl[1:]
    elif a in manifest:
        impl = dict(manifest[a], via='manifest')
    elif hdr.get(a):
        impl = dict(file=hdr[a][0]['file'], function=hdr[a][0]['line'].split()[-1], via='ROM header')
    if impl and impl['file'].endswith('_adapters.c'):      # the registration is in an adapter file; the body is where the ROM: header names it
        body = [h for h in hdr.get(a, []) if not h['file'].endswith('_adapters.c')]
        if body: impl['registered_in'] = impl['file']; impl['file'] = body[0]['file']
    if impl: impl['emulated_memory_marks'] = emu_marks(impl['file'])
    other = [h for h in hdr.get(a, []) if not impl or h['file'] != impl['file']]
    out.append(dict(
        address='0x' + a, translated_name=funcs[a]['name'], translation_lines=funcs[a]['lines'],
        native=impl, other_rom_mentions=other,
        t3_layer_native=fe_reg.get(a),
        in_fe_allow=a in allow,
        translated_callers=['0x' + c for c in sorted(tcallers.get(a, []))],
        native_callers=sorted(ncallers.get(a, set()) - ({impl['file']} if impl else set())),
    ))
none = [o for o in out if not o['native']]
# lanes of the functions with no native implementation, roughly equal by line count (F1..F5)
lanes = []
if none:
    none.sort(key=lambda o: -o['translation_lines'])
    n = min(5, len(none))
    lanes = [dict(id='F%d' % (i + 1), functions=[], lines=0) for i in range(n)]
    for o in none:
        l = min(lanes, key=lambda x: x['lines'])
        l['functions'].append(o['address']); l['lines'] += o['translation_lines']
reach = dict(
    callers_of_layer=dict(
        fe_t3_enter=['game/frontend/fe_registry.c:fe_invoke'],
        fe_t3_call=['game/frontend/fe_t3_gen.c (2656 call sites between translations)'],
        fe_frontend_api=['game/frontend/test/fe_diff.c', 'game/frontend/test/fe_nav_demo.c'],
        fe_invoke=['game/frontend/fe_frontend.c (fe_inv0 / fe_inv1)', 'game/frontend/test/fe_diff.c'],
    ),
    reached_by_playable_game=False, reached_by_mac_build=False,
    reached_by_tests=['game/frontend/test.sh (fe_diff, fe_nav_demo; part of the frontend suite of game/run_all.sh)'],
    built_into='libgamecore (game/lib.mk lists fe_t3_gen.c, fe_t3.c, fe_registry.c, fe_frontend.c, fe_ext.c, fe_ram.c); nothing outside game/frontend references its symbols',
)
doc = dict(
    branch='native/rest-fe-plan', base='native/loop 55a31d9b',
    counts=dict(translated=len(out), with_native=len(out) - len(none), without_native=len(none),
                translation_lines=sum(o['translation_lines'] for o in out),
                t3_layer_native_ports=len(fe_reg), in_fe_allow=sum(o['in_fe_allow'] for o in out)),
    reach=reach, lanes=lanes, functions=out)
json.dump(doc, open(OUT, 'w'), indent=1)
print(json.dumps(doc['counts']), [(l['id'], len(l['functions']), l['lines']) for l in lanes])
