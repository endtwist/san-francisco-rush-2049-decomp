#!/usr/bin/env python3
"""one diffcheck per function; undefined symbols are resolved to the game file that defines them (--extra), else the reference library (--lib).
usage: dcdrive.py OUTDIR [--perturb K] [--only addr,addr] [-j N] [--cases DIR] [--skipfile F] [--list FILE]"""
import argparse, concurrent.futures as cf, json, os, re, subprocess, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))
ap = argparse.ArgumentParser()
ap.add_argument('out')
ap.add_argument('--perturb', type=int, default=0)
ap.add_argument('--only')
ap.add_argument('-j', type=int, default=3)
ap.add_argument('--cases', default='/tmp/native-integrate/cases')
ap.add_argument('--list', default='/tmp/native-integrate/fnlist.tsv')
ap.add_argument('--lib', default='/tmp/native-integrate/reflib/ported/libgamecore_ported.a')
ap.add_argument('--build', default='/tmp/native-integrate/dcbuild')
ap.add_argument('--skips', default='')       # file: addr<TAB>hash,hash
ap.add_argument('--refrev', default='')
ap.add_argument('--reftree', default='/tmp/native-integrate/ref/game')
ap.add_argument('-t', default='20')
ap.add_argument('--mutate', default='')   # dir: --mutate --per 12 --archive into DIR/<addr>
a = ap.parse_args()
os.makedirs(a.out, exist_ok=True)

DEF = re.compile(r'^(?!static|typedef|extern|return|#|\s)[A-Za-z_][\w \t\*]*?[ \t\*](\w+)\s*\(.*')
index = {}
for dp, dn, fn in os.walk(os.path.join(ROOT, 'game')):
    if '/tests/' in dp or '/fixtures' in dp:
        continue
    for f in fn:
        if not f.endswith('.c'):
            continue
        p = os.path.join(dp, f)
        try:
            for l in open(p, errors='replace'):
                m = DEF.match(l)
                if m and (not l.rstrip().endswith(';') or '{' in l):
                    index.setdefault(m.group(1), set()).add(p)
        except OSError:
            pass

skips = {}
if a.skips:
    for l in open(a.skips):
        p = l.strip().split('\t')
        if len(p) == 2:
            skips[int(p[0], 16)] = p[1]

fns = [l.rstrip('\n').split('\t') for l in open(a.list) if l.strip()]
if a.only:
    want = set(int(x, 16) for x in a.only.split(','))
    fns = [f for f in fns if int(f[1], 16) in want]
seen = set()
fns = [f for f in fns if not (f[1] in seen or seen.add(f[1]))]


SPECIAL = {0x800A557C: [ROOT + '/tools/native/targeted/b9_modff_replay.c'],
           0x800CCCCC: [ROOT + '/game/save/profile_car_parts_default_set.c']}      # profile_init calls it directly; the symbol index picks another file


def run(f):
    name, addr, src = f
    extras, uselib = list(SPECIAL.get(int(addr, 16), [])), False
    res = os.path.join(a.out, addr[2:])
    for attempt in range(8):
        cmd = [ROOT + '/tools/native/diffcheck', '--tree', 'game', '--cases', a.cases, '--state', 'game/native/native_layout.c',
               '--state', 'game/native/native_ser.c', '--state', 'tools/native/harness/state_native.c', '--build', a.build,
               '-t', a.t, '--json', res + '.json']
        if a.perturb:
            cmd += ['--perturb', str(a.perturb), '--ref-tree', a.reftree]
        else:
            cmd += ['--recorded-only']
        if a.mutate:
            cmd += ['--mutate', '--per', '12', '--archive', '--archive-dir', os.path.join(a.mutate, addr[2:]), '--out', os.path.join(a.out, addr[2:] + '.mut.json')]
            os.makedirs(os.path.join(a.mutate, addr[2:]), exist_ok=True)
        if int(addr, 16) in skips:
            cmd += ['--skip', skips[int(addr, 16)]]
        for e in extras:
            cmd += ['--extra', e]
        if uselib:
            cmd += ['--lib', a.lib]
        cmd.append(addr)
        r = subprocess.run(cmd, capture_output=True, text=True, cwd=ROOT)
        out = r.stdout + r.stderr
        m = re.search(r'undefined symbols: (.*)', out)
        if m and 'link failed' in out:
            syms = [s.strip().lstrip('_') for s in m.group(1).split(',')]
            add = []
            miss = False
            for s in syms:
                c = [p for p in index.get(s, ()) if '/native/native_layout.c' not in p]
                c = [p for p in c if os.path.realpath(p) != os.path.realpath(os.path.join(ROOT, src))]
                if c:
                    # prefer a file named like the symbol
                    c.sort(key=lambda p: (os.path.basename(p) != s + '.c', len(p)))
                    add.append(c[0])
                else:
                    miss = True
            add = [x for x in dict.fromkeys(add) if x not in extras]
            if add:
                extras += add
                continue
            if miss and not uselib and os.path.exists(a.lib):
                uselib = True
                continue
        open(res + '.log', 'w').write('CMD ' + ' '.join(cmd) + '\n' + out)
        return (name, addr, r.returncode, extras, uselib, out)
    open(res + '.log', 'w').write('CMD ' + ' '.join(cmd) + '\n' + out)
    return (name, addr, r.returncode, extras, uselib, out)


def tail(out):
    ls = [l for l in out.splitlines() if l.strip()]
    return ls[-1][:160] if ls else ''


with cf.ThreadPoolExecutor(a.j) as ex:
    n = 0
    for name, addr, rc, extras, uselib, out in ex.map(run, fns):
        n += 1
        st = 'ok' if rc == 0 else 'RC%d' % rc
        print('%4d %-34s %s %-5s %s%s | %s' % (n, name, addr, st, ('extra=%d ' % len(extras)) if extras else '', 'lib ' if uselib else '', tail(out)), flush=True)
