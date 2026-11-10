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


REACH_EXTRA = [(0x8002C5E0, 'func_8002C5E0', 28),   # D-cache line walk (cache 0xD), returns end
               # GSM 06.10 speech decoder assembly islands (docs/034 sec. 4): RPE decoding,
               # long-term synthesis, short-term synthesis
               (0x800277D0, 'func_800277D0', 236), (0x800278C4, 'func_800278C4', 180),
               (0x80027B44, 'func_80027B44', 652),
               # game-side audio start-up, the boot's first audio stub (docs/072 sec. 6)
               (0x800A5D34, 'func_800A5D34', 836),
               # the next boot reach (docs/063 sec. 11): libultra AI rate set-up (engine start)
               # and the game's sound-command thread (thread id 10, the boot's second audio stub)
               (0x8000BF00, 'osAiSetFrequency', 324), (0x800992AC, 'func_800992AC', 2180)]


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
    # reach-order additions (docs/063 sec. 8): engine functions the native audio run hit as
    # loud stubs that the inventory does not list as audio (hand decompiled, overrides/)
    for a, n, sz in REACH_EXTRA:
        lines.append('0x%08X %s %d -' % (a, n, sz))
    hdr = ('# MusyX CPU-engine residue (tools/port2/musyx/engine_batch.py): %d static audio functions the\n'
           '# matching repo has not matched, %d bytes; %d with >= 1 C candidate. Format as batches/musyx.txt.\n'
           % (len(rows), total, nc))
    open(OUTP, 'w').write(hdr + '\n'.join(lines) + '\n')
    print('%s: %d functions, %d with candidates' % (OUTP, len(rows), nc))


if __name__ == '__main__':
    main()
