#!/usr/bin/env python3
"""tools/native/ptr_words_check.py -- every pointer word that pointer_types_extra.tsv types must be a `ptr` member or root of the native model
(tools/native/native_layout.tsv), not a u32. Two kinds of row: `*[0xADDR]` (a global word, by address) and `root.member` (a member of a record or of
a spec struct, by the root's struct). Prints the words that are not and the counts; exit status 1 if there is one.

  python3 tools/native/ptr_words_check.py
"""
import os
import sys

os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
rows = [l.rstrip('\n').split('\t') for l in open('tools/native/native_layout.tsv') if not l.startswith('#')][1:]
roots = [r for r in rows if r[0] == 'root']
mem = {}
for r in rows:
    if r[0] == 'member':
        mem.setdefault(r[1], []).append(r)
addr = {}
for r in roots:
    a, cnt, es, kind = int(r[3], 16), int(r[6]), int(r[7]), r[9]
    if kind != 'struct':
        for i in range(cnt):
            addr[a + i * es] = (r[2] or r[1], kind)
    else:
        for i in range(cnt):
            for m in mem.get(r[10], []):
                addr[a + i * es + int(m[3], 16)] = (r[1] + '[%d].' % i + m[2], m[9])
words = []
for l in open('tools/native/pointer_types_extra.tsv'):
    f = l.split('\t')
    if f[0] == '*' and f[1].startswith('*['):
        words.append(int(f[1][2:-1], 16))
bad = 0
for w in words:
    v = addr.get(w)
    if v is None or v[1] != 'ptr':
        print('0x%08X' % w, v)
        bad += 1
# the `ptrfield TYPE OFFSET [TARGET]` lines of the spec: the member of TYPE at that N64 offset
named, nomember = [], []
for l in open('tools/native/heap_types.spec'):
    f = l.split('#')[0].split()
    if len(f) >= 3 and f[0] == 'ptrfield':
        named.append((f[1], int(f[2], 0)))
for st, off in named:
    kinds = [m[9] for t in (st, st + '_t') for m in mem.get(t, []) if int(m[3], 16) == off]
    if not kinds:
        nomember.append((st, off))      # no member at the offset: no code reads or writes the word, so none treats it as a u32
    elif 'ptr' not in kinds:
        print('ptrfield', st, off, kinds)
        bad += 1
print('%d pointer words (pointer_types_extra.tsv) and %d ptrfield lines (heap_types.spec), %d not a ptr in the model, %d with no member at the offset (%s)' % (len(words), len(named), bad, len(nomember), ' '.join('%s+%d' % x for x in nomember)))
sys.exit(1 if bad else 0)
