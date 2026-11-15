#!/usr/bin/env python3
"""gen_entry.py OUT CAPDIR... — turn REAL function-entry captures (tools/emu/cov1cap:
CAPDIR/NAME_k.bin.gz = 8 MB RDRAM at the entry, big-endian; NAME_k.regs = the CPU
registers there) into stock-oracle `direct` case lines:
    direct NAME DUMP ARG... # entry <session> frame F
The args are exactly what the game passed: o32 decoding of the captured registers
by the port's signature (rt/oracle.c cpu_from_args, inverted): leading float args
in f12/f14 (double in f12:f13), ints in a0..a3, slots >= 4 = words at entry sp+16..
read from the captured RDRAM. Memory = the real RDRAM at that instant (pointer args
into the caller's stack frame stay valid: the frame is part of the dump).
Functions entered with non-o32 registers (argmaps.txt IPA maps) are skipped: a
`direct` REF is entered o32. DUMP paths are the capture paths (/tmp/m64-cov1/dbg/...);
place_entry.py copies the selected ones into coverage/1/fixtures/."""
import gzip, json, os, re, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__))
P = os.path.abspath(os.path.join(HERE, '../../..'))
ROOT = os.path.abspath(os.path.join(P, '../..'))
man = json.load(open(os.path.join(P, 'gen/manifest.json')))['functions']
ipa = set()
for f in (os.path.join(ROOT, 'tools/port/data/argmaps.txt'), os.path.join(P, 'coverage/1/argmaps.txt')):
    for l in open(f):
        if l.strip() and not l.startswith('#'): ipa.add(l.split()[0])

def sig_of(n):
    r = man[n]
    src = open(os.path.join(P, r['override_file'] if r.get('override') else r['file'])).read()
    m = re.search(r'PPPortInfo pp_info_%s = \{[^}]*\}' % re.escape(n), src)
    return re.findall(r'"([^"]*)"', m.group(0))[1]

def regs(path):
    d = {}
    for l in open(path):
        w = l.split()
        if len(w) == 2: d[w[0]] = int(w[1], 10 if w[0] == 'frame' else 16)
    return d

def main():
    out, caps = sys.argv[1], sys.argv[2:]
    lines, skipped = [], {}
    for cd in caps:
        sess = os.path.basename(os.path.normpath(cd))
        for f in sorted(os.listdir(cd)):
            if not f.endswith('.regs'): continue
            stem = f[:-5]; n = stem.rsplit('_', 1)[0]
            dump = os.path.join(cd, stem + '.bin.gz')
            if n not in man or not os.path.exists(dump): continue
            if n in ipa: skipped[n] = 'IPA register map'; continue
            R = regs(os.path.join(cd, f)); sig = sig_of(n)
            mem = None
            sp = R['r29'] & 0xFFFFFFFF
            toks, slot, nf, fp_ok = [], 0, 0, True
            for k in sig:
                if k in 'dl': slot = (slot + 1) & ~1
                if k in 'fd' and fp_ok and nf < 2:
                    fr = 12 + 2 * nf
                    if k == 'f': toks.append('f:' + struct.unpack('>f', struct.pack('>I', R['f%d' % fr]))[0].hex())
                    else: toks.append('d:' + struct.unpack('>d', struct.pack('>II', R['f%d' % (fr + 1)], R['f%d' % fr]))[0].hex())
                    nf += 1; slot += 2 if k == 'd' else 1; continue
                fp_ok = False
                ws = []
                for j in range(2 if k in 'dl' else 1):
                    if slot < 4: ws.append(R['r%d' % (4 + slot)] & 0xFFFFFFFF)
                    else:
                        if mem is None: mem = gzip.open(dump).read()
                        a = (sp + 4 * slot) & 0x7FFFFF
                        ws.append(struct.unpack('>I', mem[a:a + 4])[0])
                    slot += 1
                if k == 'i': toks.append('0x%X' % ws[0])
                elif k == 'f': toks.append('f:' + struct.unpack('>f', struct.pack('>I', ws[0]))[0].hex())
                elif k == 'd': toks.append('d:' + struct.unpack('>d', struct.pack('>II', ws[0], ws[1]))[0].hex())
                else: skipped[n] = 'long long arg'; toks = None; break
            if toks is None: continue
            fr = R.get('frame', 0)
            lines.append('direct %s %s %s # entry %s frame %d' % (n, dump, ' '.join(toks), sess, fr))
    open(out, 'w').write('\n'.join(lines) + '\n')
    print('%d entry lines from %d dirs; skipped %s' % (len(lines), len(caps), skipped))

if __name__ == '__main__':
    main()
