#!/usr/bin/env python3
"""one diffcheck per function. tools/native/dc.py builds and links by itself (the production library of --build, the files that define the
undefined symbols of the link: no --extra / --lib per function); this driver only runs one diffcheck per listed function, in parallel.
usage: dcdrive.py OUTDIR [--perturb K] [--only addr,addr] [-j N] [--cases DIR] [--skipfile F] [--list FILE]"""
import argparse, concurrent.futures as cf, json, os, re, subprocess, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))
ap = argparse.ArgumentParser()
ap.add_argument('out')
ap.add_argument('--perturb', type=int, default=0)
ap.add_argument('--only')
ap.add_argument('-j', type=int, default=3)
ap.add_argument('--cases', default='/tmp/native-r4-int/w/cases')
ap.add_argument('--list', default='/tmp/native-r4-int/w/fnlist.tsv')
ap.add_argument('--lib', default='')          # the production library; default: dc.py's (built once into --build)
ap.add_argument('--build', default='/tmp/native-r4-int/w/dcbuild')
ap.add_argument('--skips', default='')       # file: addr<TAB>hash,hash
ap.add_argument('--refrev', default='')
ap.add_argument('--reftree', default='')      # default: dc.py exports the merge base with main and applies the recorder commits (--refrev)
ap.add_argument('-t', default='20')
ap.add_argument('--mutate', default='')   # dir: --mutate --per 12 --archive into DIR/<addr>
a = ap.parse_args()
os.makedirs(a.out, exist_ok=True)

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
    extras = list(SPECIAL.get(int(addr, 16), []))
    res = os.path.join(a.out, addr[2:])
    cmd = [ROOT + '/tools/native/diffcheck', '--tree', 'game', '--cases', a.cases, '--build', a.build, '-t', a.t, '--json', res + '.json']
    if a.lib:
        cmd += ['--lib', a.lib]
    if a.perturb:
        cmd += ['--perturb', str(a.perturb)] + (['--ref-tree', a.reftree] if a.reftree else (['--ref-rev', a.refrev] if a.refrev else []))
    else:
        cmd += ['--recorded-only']
    if a.mutate:
        cmd += ['--mutate', '--per', '12', '--archive', '--archive-dir', os.path.join(a.mutate, addr[2:]), '--out', os.path.join(a.out, addr[2:] + '.mut.json')]
        os.makedirs(os.path.join(a.mutate, addr[2:]), exist_ok=True)
    if int(addr, 16) in skips:
        cmd += ['--skip', skips[int(addr, 16)]]
    for e in extras:
        cmd += ['--extra', e]
    cmd.append(addr)
    r = subprocess.run(cmd, capture_output=True, text=True, cwd=ROOT)
    out = r.stdout + r.stderr
    open(res + '.log', 'w').write('CMD ' + ' '.join(cmd) + '\n' + out)
    return (name, addr, r.returncode, extras, bool(a.lib), out)


def tail(out):
    ls = [l for l in out.splitlines() if l.strip()]
    return ls[-1][:160] if ls else ''


with cf.ThreadPoolExecutor(a.j) as ex:
    n = 0
    for name, addr, rc, extras, uselib, out in ex.map(run, fns):
        n += 1
        st = 'ok' if rc == 0 else 'RC%d' % rc
        print('%4d %-34s %s %-5s %s%s | %s' % (n, name, addr, st, ('extra=%d ' % len(extras)) if extras else '', 'lib ' if uselib else '', tail(out)), flush=True)
