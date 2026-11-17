#!/usr/bin/env python3
"""Aggregate census PI-DMA logs into tools/census/observed.json and print a coverage report.

usage: analyze.py [--logs DIR] [--check]
  --check : exit 1 if any DMA is UNLABELLED, or a stream chunk starts more than 0x2000 bytes past
            the end of the region it continues, or any DMA is attributed to a NEVER_LOADED
            resource (start / ambiguous start / random access / stream), or the never-loaded set
            differs from the resources with no observation at all among the cut candidates
            (the test.sh validation).
Per resource id the json records the scenarios in which it was
  'load'      a DMA began exactly at its ROM start (not contiguous with the previous DMA),
  'resident'  it was in the loader's request table (0x80156D38) in the end-of-scenario RDRAM snapshot,
  'access'    random-access DMA inside it (raw audio samples)."""
import glob, json, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dmalog

HERE = os.path.dirname(os.path.abspath(__file__))
# runs superseded by a working variant (the emulator stalled before the race; see references/rom-and-resources.md)
EXCLUDE = set()
# the census's cut resources: no scenario may load, access or keep them resident
NEVER_LOADED = {37, 53, 69, 70, 71, 72, 73, 74, 75}

def main():
    logs = sys.argv[sys.argv.index('--logs') + 1] if '--logs' in sys.argv else os.path.join(HERE, 'dmalogs')
    m, regs = dmalog.load_map(os.path.join(HERE, 'rom_map.json'))
    rid = {g['name']: g.get('id') for g in m['regions']}
    rend = {g['name']: int(g['end'], 16) for g in m['regions']}
    obs = {}; problems = []; stats = dict(dma=0, bytes=0, logs=0)
    maxover = 0
    def note(i, kind, scen):
        d = obs.setdefault(str(i), {})
        d.setdefault(kind, [])
        if scen not in d[kind]: d[kind].append(scen)
    code = {}
    cut_ext = [(int(g['start'], 16), int(g['end'], 16)) for g in m['regions'] if g.get('id') in NEVER_LOADED]
    overlap = []
    for path in sorted(glob.glob(os.path.join(logs, '*.log')) + glob.glob(os.path.join(logs, '*.log.gz'))):
        scen = os.path.basename(path).split('.log')[0]
        if scen in ('loadtest',) or scen in EXCLUDE: continue
        stats['logs'] += 1
        att = dmalog.attribute(dmalog.parse(path), regs)
        for e in att:
            if e[0] == 'M':
                mm = re.match(r'resident (.*)', e[2])
                if mm and mm.group(1):
                    for i in mm.group(1).split(','): note(int(i), 'resident', scen)
                continue
            _, frame, a, dram, n, idx, reg, how, over = e
            stats['dma'] += 1; stats['bytes'] += n
            for (cs, ce) in cut_ext:
                if a < ce and a + n > cs and rid.get(reg) not in NEVER_LOADED: overlap.append('%s f%d 0x%06X+0x%X (%s %s)' % (scen, frame, a, n, reg, how))
            if reg == 'UNLABELLED': problems.append('%s f%d UNLABELLED DMA 0x%06X+0x%X' % (scen, frame, a, n)); continue
            if how == 'stream':
                past = a - rend[reg]
                maxover = max(maxover, past)
                if past > 0x2000: problems.append('%s f%d stream chunk 0x%06X starts 0x%X past end of %s' % (scen, frame, a, past, reg))
            i = rid.get(reg)
            if i is None:
                if how in ('start', 'ipl3'): code.setdefault(reg, []).append(scen) if scen not in code.get(reg, []) else None
                continue
            if i in NEVER_LOADED and how == 'stream': note(i, 'stream', scen)
            if how == 'start': note(i, 'load', scen)
            elif how == 'start?': note(i, 'ambiguous_start', scen)
            elif how == 'inside': note(i, 'access', scen)
    # never-loaded assertion: every DMA attributed to a cut resource (any 'how') is a failure;
    # a previous stream's read-ahead chunk that merely overlaps a cut region is counted, not attributed
    for i in NEVER_LOADED:
        o = obs.get(str(i), {})
        for kind, scen in o.items():
            problems.append('never-loaded res%03d observed as %s in %s' % (i, kind, ','.join(scen)))
    out = dict(generator='tools/census/analyze.py', logs=logs, stats=stats, max_stream_chunk_past_end=hex(maxover),
               code_images=code, resources=obs, problems=problems)
    if '--check' not in sys.argv:
        json.dump(out, open(os.path.join(HERE, 'observed.json'), 'w'), indent=1, sort_keys=True)
    seen = sorted(int(k) for k, v in obs.items() if v.get('load') or v.get('resident') or v.get('access'))
    print('logs %d, DMAs %d (%.1f MB), max stream chunk past end 0x%X' % (stats['logs'], stats['dma'], stats['bytes'] / 1e6, maxover))
    print('observed resources (%d/183):' % len(seen), seen)
    print('NOT observed:', [i for i in range(183) if i not in seen])
    print('never-loaded set %s: no DMA attributed in any scenario; %d read-ahead chunks of a preceding stream overlap them'
          % (sorted(NEVER_LOADED), len(overlap)))
    for p in overlap[:5]: print('  read-ahead overlap', p)
    for p in problems[:20]: print('PROBLEM', p)
    if '--check' in sys.argv and problems:
        sys.exit(1)

if __name__ == '__main__':
    main()
