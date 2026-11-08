#!/usr/bin/env python3
"""Cut a small race-logic fixture out of a per-frame m64race trace.

usage: make_fixture.py TRACE OUT FULLDUMP [control_step]
(FULLDUMP = word-swapped 8 MB dump of the same race, for static globals)
       [--tracks=dump1,dump2,...] appends per-track road graph blocks
Writes gamecore/race fixture format RACEFIX1 (all payload bytes big-endian,
already de-swapped, at their N64 addresses):
  char magic[8] = "RACEFIX1"
  u32  nstatic;  nstatic x {u32 addr, u32 len, bytes}          (frame-0 copy)
  u32  nranges;  nranges x {u32 addr, u32 len}
  u32  nframes;  nframes x {u32 trace_index, u32 emu_frame, range bytes...}
Frames kept: every pair (k-1, k) where a race-logic output field changes
(checkpoint/lap/side/armed/locked/place/finish), plus every control_step-th
pair as a no-event control."""
import struct, sys
from tracelib import frames
from winlib import car, load_full

CARS = 6
STATIC = []
RANGES = [(0x80151CE8, 0xC + 0x50 * 8),              # checkpoint header + table (per track)
          (0x8002EB90, 8),                             # clock, tick dt
          (0x8010FFC0, 4),                             # sfx enable
          (0x80110668, 0x20),                          # finish clock[6], finished[6]
          (0x8014A108, 0x14)]                          # humans, game mode, local slot
for i in range(CARS):
    RANGES += [(car(i) + 0x214, 0x24), (car(i) + 0x640, 4), (car(i) + 0x734, 0x24), (car(i) + 0x7F4, 4), (car(i) + 0x6C4, 4), (car(i) + 0x7C4, 0x2C)]
RANGES += [(0x80152014, 0x20), (0x80152218, 12 * CARS), (0x80152718, 4), (0x80152800, 4),
           (0x80152734, 4), (0x80152744, 4), (0x801527E8, 4 * CARS)]
for s in range(CARS):
    r = 0x80152818 + 0x3B8 * s
    RANGES += [(r, 0x14), (r + 0xEC, 0x24), (r + 0x308, 0xC), (r + 0x338, 8), (r + 0x354, 8)]
RANGES += [(0x80153E88, 8 * CARS), (0x801543AC, 4), (0x801543C8, 8), (0x80153FD0, 4), (0x801525F0, 4)]
# outside the trace ranges: taken from a full RDRAM dump of the same race
FULL_STATIC = [(0x801174B4, 4),          # debug flags
               (0x8002AFB8, 4),             # race tick length (1/60)
               (0x80124570, 0x18),          # distance-code rodata (1e4, 2500, 1e20, 4e4, 4e4)
               (0x801407F0, 0x10),          # road graph header (node count/ptr, branch count/ptr)
               (0x8034A130, 0x2340)]        # road nodes + branch table + branch node arrays (Track 1)

EVENT = []
for i in range(CARS):
    EVENT += [(car(i) + o, n) for o, n in ((0x7E2, 2), (0x7E4, 2), (0x7E8, 1), (0x7E9, 1), (0x7DC, 1), (0x7EA, 2))]
    r = 0x80152818 + 0x3B8 * i
    EVENT += [(r + 0xEE, 2), (r + 0xF0, 4)]
EVENT += [(0x80110668, 0x20), (0x80152014, 2)]


def road_blocks(fm):
    """Road graph of the loaded track: header + one block spanning the node
    array, branch table and branch node arrays (all in track data)."""
    n, nodes, nb, br = fm.u16(0x801407F0), fm.u32(0x801407F4), fm.u8(0x801407F8), fm.u32(0x801407FC)
    lo, hi = nodes, nodes + 6 * n
    if nb:
        lo, hi = min(lo, br), max(hi, br + 16 * nb)
        for b in range(nb):
            p, c = fm.u32(br + 16 * b + 12), fm.u16(br + 16 * b + 10)
            lo, hi = min(lo, p), max(hi, p + 6 * c)
    lo &= ~3; hi = (hi + 3) & ~3
    return [(0x801407F0, 0x10, fm.raw(0x801407F0, 0x10)), (lo, hi - lo, fm.raw(lo, hi - lo))]


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--tracks=')]
    tracks = [a[9:] for a in sys.argv[1:] if a.startswith('--tracks=')]
    tracks = tracks[0].split(',') if tracks else []
    src, out, full = args[0], args[1], args[2]
    step = int(args[3]) if len(args) > 3 else 40
    fm = load_full(full)
    have_debug = True
    keep = {}
    prev = None
    static = None
    for k, (fr, m) in enumerate(frames(src)):
        if static is None:
            static = [(a, n, m.raw(a, n)) for a, n in STATIC] + [(a, n, fm.raw(a, n)) for a, n in FULL_STATIC]
        try:
            blob = b''.join(m.raw(a, n) for a, n in RANGES)
        except IndexError as e:
            raise SystemExit('range not in trace: %s' % e)
        ev = tuple(m.raw(a, n) for a, n in EVENT)
        if prev is not None and (ev != prev[2] or k % step == 0):
            keep[k - 1] = (prev[0], prev[1])
            keep[k] = (fr, blob)
        prev = (fr, blob, ev)
    with open(out, 'wb') as f:
        f.write(b'RACEFIX1')
        f.write(struct.pack('>I', len(static)))
        for a, n, b in static:
            f.write(struct.pack('>II', a, n)); f.write(b)
        f.write(struct.pack('>I', len(RANGES)))
        for a, n in RANGES:
            f.write(struct.pack('>II', a, n))
        f.write(struct.pack('>I', len(keep)))
        for k in sorted(keep):
            fr, blob = keep[k]
            f.write(struct.pack('>II', k, fr)); f.write(blob)
        # optional trailer: per-track road graph blocks keyed by checkpoint
        # header word 0 (track id), from full dumps taken during each race
        if tracks:
            seen = {}
            for p in tracks:
                tm = load_full(p)
                tid = tm.s16(0x80151CE8)
                if tid not in seen: seen[tid] = road_blocks(tm)
            f.write(b'TRKS'); f.write(struct.pack('>I', len(seen)))
            for tid, blks in seen.items():
                f.write(struct.pack('>iI', tid, len(blks)))
                for a, n, b in blks:
                    f.write(struct.pack('>II', a, n)); f.write(b)
            print('track road blocks:', {t: sum(n for _, n, _ in b) for t, b in seen.items()})
    print('frames kept %d, bytes/frame %d' % (len(keep), sum(n for _, n in RANGES)))


if __name__ == '__main__':
    main()
