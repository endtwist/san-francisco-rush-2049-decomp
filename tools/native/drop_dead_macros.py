#!/usr/bin/env python3
"""drop_dead_macros.py [--apply]: delete the registry call macros of game/runtime/rom_calls.h that no source uses as a macro.

A macro is dead when every occurrence of its name followed by '(' in a game source (any directory, tests included) is in a file that
#undefs the name first (the file defines the native function itself, its prototype and its direct calls carry the name) or when there
is no occurrence at all. Removing it removes a registry wrapper for a function that is called directly everywhere. With --apply the
macro lines are deleted from rom_calls.h and the matching `#undef NAME` lines are deleted from the sources in LANE_DIRS-independent
fashion (every source that #undefs a dropped name loses only that line)."""
import re, os, sys, collections, json
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
HDR = 'game/runtime/rom_calls.h'
lines = open(HDR).read().split('\n')
names = {}
for i, line in enumerate(lines):
    m = re.match(r'^#define (\w+)\(', line)
    if m and 'pp_call_' in line:
        names[m.group(1)] = i
rx = re.compile(r'(?<![\w.>])(' + '|'.join(sorted(map(re.escape, names), key=len, reverse=True)) + r')\(')
live = collections.Counter(); sources = []
for dp, dn, fn in os.walk('game'):
    for f in fn:
        if not f.endswith(('.c', '.h', '.inc')): continue
        p = os.path.join(dp, f)
        if p == HDR: continue
        s = open(p, errors='replace').read()
        sources.append((p, s))
        und = set(re.findall(r'^\s*#\s*undef\s+(\w+)', s, re.M))
        for line in s.split('\n'):
            for m in rx.finditer(line):
                if m.group(1) not in und: live[m.group(1)] += 1
dead = sorted(n for n in names if live[n] == 0)
print(len(names), 'macros,', len(dead), 'dead')
if '--apply' in sys.argv:
    drop = set(names[n] for n in dead)
    open(HDR, 'w').write('\n'.join(l for i, l in enumerate(lines) if i not in drop))
    dset = set(dead)
    nund = 0
    for p, s in sources:
        out = []; ch = False
        for l in s.split('\n'):
            m = re.match(r'^\s*#\s*undef\s+(\w+)\s*(/\*.*\*/)?\s*$', l)
            if m and m.group(1) in dset:
                ch = True; nund += 1; continue
            out.append(l)
        if ch: open(p, 'w').write('\n'.join(out))
    print('removed', len(drop), 'macros and', nund, '#undef lines')
    json.dump(dead, open('tools/native/dead_macros_dropped.json', 'w'), indent=0)
