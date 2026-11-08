#!/usr/bin/env python3
"""Build the game-image function table from the decomp's blob assembly.

READ-ONLY on SFRush2049-decomp. For each `.section .text.NAME` in
asm/us/blob/blob_XXXXXXXX.s, address = region base + 4 * words before it.
Writes functable.json: {name: {addr, size, words:[...], source, matched}}.
Verifies every function's words against a big-endian RDRAM dump (relocs and
data-patched words are counted, not fatal).
"""
import glob, gzip, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../../..'))
DECOMP = os.path.join(ROOT, 'SFRush2049-decomp')
DUMP = os.path.join(ROOT, 'gamecore/battle/fixtures/race_t1.bin.gz')


def main():
    locks = json.load(open(os.path.join(DECOMP, 'blob_matched.lock.json')))
    table = {}
    for path in sorted(glob.glob(os.path.join(DECOMP, 'asm/us/blob/blob_*.s'))):
        base = int(re.search(r'blob_([0-9a-f]{8})\.s', path).group(1), 16)
        addr = base
        cur = None
        for line in open(path):
            m = re.match(r'\.section \.text\.(\S+),', line)
            if m:
                cur = {'addr': addr, 'words': [], 'source': None}
                table[m.group(1)] = cur
                continue
            m = re.match(r'\s*/\* compiled from (\S+) \*/', line)
            if m and cur is not None:
                cur['source'] = m.group(1)
                continue
            m = re.match(r'\s*\.incbin "[^"]+", (\d+), (\d+)', line)
            if m and cur is not None:
                n = int(m.group(2))
                cur['words'].extend([None] * (n // 4))
                addr += n
                continue
            m = re.match(r'\s*\.word 0x([0-9A-Fa-f]{8})', line)
            if m and cur is not None:
                cur['words'].append(int(m.group(1), 16))
                addr += 4
    dump = gzip.open(DUMP).read()
    bad = 0
    for name, f in table.items():
        f['size'] = 4 * len(f['words'])
        f['matched'] = name in locks
        f['lock'] = locks.get(name)
        p = f['addr'] & 0x1FFFFFFF
        diff = sum(1 for i, w in enumerate(f['words'])
                   if w is not None and int.from_bytes(dump[p + 4 * i:p + 4 * i + 4], 'big') != w)
        f['dump_word_diffs'] = diff
        if diff:
            bad += 1
    out = {k: {kk: vv for kk, vv in v.items() if kk != 'words'} for k, v in table.items()}
    json.dump(out, open(os.path.join(HERE, '..', 'functable.json'), 'w'), indent=1)
    nm = sum(1 for f in table.values() if f['matched'])
    print(f'{len(table)} functions, {nm} matched, {bad} with dump word diffs')


if __name__ == '__main__':
    main()
