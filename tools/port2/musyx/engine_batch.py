#!/usr/bin/env python3
"""tools/port2/musyx/engine_batch.py — worklist for the MusyX CPU-engine residue:
the static-image audio functions the matching repo has NOT matched (181 in the
inventory: SoundMacro VM func_80023E9C and its handlers, sequencer, voice
allocation, per-frame synth func_80013DEC ...). They were outside wave 2's
batch (tools/port2/batches/musyx.txt, which only took matched/standalone/draft
static functions).

Candidates: every C definition of the function in the read-only
SFRush2049-decomp tree (src/, cloud/matches, cloud/work, work,
decomp_me_scratches), indexed with tools/port2/triage.py (imported as a
library). Excluded: deliberate wrong variants used as controls by the cloud
matching work (paths with /controls/, wrong_, mutant, negative) — they are
mutants of the real body, not candidates. Ranking: per-function nonmatch/
attempts first (closest to the target asm), then contract sources/, then the
rest (shorter path first); host-test models (host_test.c, test_host.c,
host_behavior.c) last. Status: S (slice pass) when the file defines other
functions, else P.

Writes tools/port2/musyx/batch_engine.txt (same line format as batches/*.txt;
read by gen.py's worklist() after batches/musyx.txt). "-" = no C anywhere:
hand decompilation from the disassembly (tools/port2/musyx/mdisasm.py).
usage: engine_batch.py
"""
import csv, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(ROOT, 'tools/port2'))
import triage as T

OUTP = os.path.join(HERE, 'batch_engine.txt')
BAD = re.compile(r'/controls?/|wrong_|mutant|negative|_bad\b|broken', re.I)
MODEL = re.compile(r'host_test|test_host|host_behavior|host_model|verify|_test\.c$', re.I)


def rank(rel, name):
    low = rel.lower()
    if MODEL.search(low):
        tier = 3
    elif '/nonmatch/' in low or os.path.basename(low) == name.lower() + '.c':
        tier = 0
    elif '/sources/' in low or 'best' in low or 'base' in low:
        tier = 1
    else:
        tier = 2
    return (tier, rel.count('/'), rel)


def main():
    rows = [r for r in csv.DictReader(open(os.path.join(ROOT, 'tools/plan/inventory/functions.csv')))
            if r['image'] == 'static' and r['subsystem'] == 'audio'
            and r['match_state'] not in ('matched', 'matched-standalone', 'draft-c')]
    names = set()
    for r in rows:
        names.update(T.names_of(r))
    idx = T.index_sources(names)
    lines, nc, total = [], 0, 0
    for r in sorted(rows, key=lambda r: int(r['addr'], 16)):
        cands = {}
        for n in T.names_of(r):
            for k, rel in idx.get(n, []):
                if k == 'm2c' or BAD.search(rel):
                    continue
                cands.setdefault(rel, (k, n))
        order = sorted(cands, key=lambda rel: rank(rel, r['name']))[:8]
        toks = []
        for rel in order:
            k, n = cands[rel]
            txt = open(os.path.join(T.DECOMP, rel), errors='replace').read()
            ndef = sum(1 for m in T.DEF_RE.finditer(txt) if m.group(1) not in T.KW)
            toks.append('%s=%s:%s[%s]' % (k, rel, n, 'S' if ndef > 1 else 'P'))
        if toks:
            nc += 1
        total += int(r['size'])
        lines.append('0x%s %s %s %s' % (r['addr'][2:].upper(), r['name'], r['size'], ' '.join(toks) if toks else '-'))
    hdr = ('# MusyX CPU-engine residue (tools/port2/musyx/engine_batch.py): %d static audio functions the\n'
           '# matching repo has not matched, %d bytes; %d with >= 1 C candidate. Format as batches/musyx.txt.\n'
           % (len(rows), total, nc))
    open(OUTP, 'w').write(hdr + '\n'.join(lines) + '\n')
    print('%s: %d functions, %d with candidates' % (OUTP, len(rows), nc))


if __name__ == '__main__':
    main()
