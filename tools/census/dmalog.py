"""Parse census PI-DMA logs ('D cart dram len' / 'F frame idx' / 'M frame text') and attribute
every cartridge->RDRAM DMA to a labelled rom_map region.

Attribution rules (checked by test.sh):
  * a DMA that starts inside region R (and ends inside R, or inside R's last 4 KB chunk of
    read-ahead for streamed decoders) belongs to R;
  * a DMA that continues the previous DMA contiguously (start == previous end) belongs to the
    previous DMA's region (decoder read-ahead of a 0x1000 chunk past a stream's end);
  * IPL3's fixed 1 MB boot copy (ROM 0x1000, len 0x100000) is attributed to 'boot'.
Anything else is UNLABELLED (test failure)."""
import bisect, gzip, json, sys

def load_map(path):
    m = json.load(open(path))
    regs = sorted((int(r['start'], 16), int(r['end'], 16), r['name']) for r in m['regions'])
    return m, regs

def parse(path):
    ev = []; frame = 0; idx = None
    for line in (gzip.open(path, 'rt') if path.endswith('.gz') else open(path)):
        p = line.split()
        if not p: continue
        if p[0] == 'F': frame = int(p[1]); idx = int(p[2], 16)
        elif p[0] == 'M': ev.append(('M', frame, ' '.join(p[2:])))
        elif p[0] == 'D' and len(p) == 4:
            ev.append(('D', frame, int(p[1], 16) & 0x0FFFFFFF, int(p[2], 16), int(p[3], 16), idx))
    return ev

def attribute(ev, regs):
    """Each DMA -> (region, how): 'ipl3' | 'start' (begins at a region start = a load) |
    'stream' (contiguous continuation of the previous DMA: decoder chunk / double-buffer prefetch) |
    'inside' (random access inside a region, e.g. raw audio samples) | 'none' (UNLABELLED).
    'overrun' = bytes past the attributed region's end (prefetch beyond the stream)."""
    starts = [r[0] for r in regs]
    byname = {r[2]: r for r in regs}
    out = []; prev_end = None; prev_reg = None
    for e in ev:
        if e[0] != 'D': out.append(e); continue
        _, frame, a, dram, n, idx = e
        i = bisect.bisect_right(starts, a) - 1
        here = regs[i] if i >= 0 and regs[i][0] <= a < regs[i][1] else None
        if a == 0x1000 and n == 0x100000: reg, how = 'boot', 'ipl3'
        elif here and a == here[0]:
            # a DMA that both begins a region and continues the previous DMA may be the previous
            # stream's prefetch chunk landing exactly on the next resource: 'start?' (ambiguous)
            reg, how = here[2], ('start?' if prev_end == a else 'start')
        elif prev_end == a and prev_reg not in (None, 'UNLABELLED'): reg, how = prev_reg, 'stream'
        elif here: reg, how = here[2], 'inside'
        else: reg, how = 'UNLABELLED', 'none'
        R = byname.get(reg)
        over = max(0, a + n - R[1]) if R else n
        out.append(('D', frame, a, dram, n, idx, reg, how, over))
        prev_end = a + n; prev_reg = reg
    return out

def loads(att):
    """Resource-level loads: a DMA that begins exactly at a resource's ROM start."""
    return [(e[1], e[6]) for e in att if e[0] == 'D' and e[7] == 'start']

if __name__ == '__main__':
    m, regs = load_map(sys.argv[1])
    for path in [x for x in sys.argv[2:] if x != '-v']:
        att = attribute(parse(path), regs)
        for e in att:
            if e[0] == 'M': print('MARK f%d %s' % (e[1], e[2])); continue
            if e[7] not in ('start', 'start?', 'ipl3', 'none') and '-v' not in sys.argv: continue
            print('  f%-6d %-40s %-6s 0x%06X+0x%X' % (e[1], e[6], e[7], e[2], e[4]))
