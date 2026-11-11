#!/usr/bin/env python3
"""tools/gate/crash_frames.py — reader for the crash10 frame streams (docs/078). DEVELOPMENT ONLY.

  crash_frames.py info STREAM                     frames, polls, trigger, pads
  crash_frames.py track STREAM [--car I] [--every N]
                                                  per poll: state, crash byte car+0x640, wreck state
                                                  rec+0x358/+0x359, car+0x6C4/+0x71C, position, velocity
  crash_frames.py changes STREAM LO HI [--from P] [--to P]
                                                  every byte of [LO, HI) that changes between consecutive
                                                  polls in the window, with the poll
  crash_frames.py dump STREAM POLL OUT            the full 8 MB RDRAM (big-endian) of one poll

Stream format (tools/gate/crash_m64.c recwin): gzip of frames: 8 x u32 LE header ("CRF1", poll,
state 0x801174B4, pad[4], trigger flag), then 8 MB RDRAM big-endian XOR the previous frame."""
import gzip, struct, sys
RAM = 0x800000
CARS, CSTRIDE = 0x8014A250, 0x808
RECS, RSTRIDE = 0x80152818, 0x3B8

def frames(path):
    f = gzip.open(path, 'rb')
    prev = 0
    while True:
        h = f.read(32)
        if len(h) < 32: return
        magic, poll, state, p0, p1, p2, p3, trig = struct.unpack('<8I', h)
        assert magic == 0x31465243, 'bad frame magic'
        x = f.read(RAM)
        cur = int.from_bytes(x, 'big') ^ prev
        prev = cur
        yield dict(poll=poll, state=state, pad=(p0, p1, p2, p3), trig=trig), cur.to_bytes(RAM, 'big')

def u8(m, a): return m[a & 0x7FFFFF]
def s8(m, a): v = m[a & 0x7FFFFF]; return v - 256 if v & 0x80 else v
def s16(m, a): return struct.unpack('>h', m[(a & 0x7FFFFF):(a & 0x7FFFFF) + 2])[0]
def u32(m, a): return struct.unpack('>I', m[(a & 0x7FFFFF):(a & 0x7FFFFF) + 4])[0]
def f32(m, a): return struct.unpack('>f', m[(a & 0x7FFFFF):(a & 0x7FFFFF) + 4])[0]

def car_line(m, i):
    c = CARS + i * CSTRIDE; r = RECS + i * RSTRIDE
    return ('crash %d w358 %d w359 %d ed %d 6C4 %d 71C %d t714 %.3f r10C %.3f pos %9.2f %8.2f %9.2f v %8.2f %7.2f %8.2f'
            % (s8(m, c + 0x640), s8(m, r + 0x358), s8(m, r + 0x359), s8(m, r + 0xED), s16(m, c + 0x6C4), s16(m, c + 0x71C),
               f32(m, c + 0x714), f32(m, r + 0x10C), f32(m, c + 0x22C), f32(m, c + 0x230), f32(m, c + 0x234),
               f32(m, c + 0x220), f32(m, c + 0x224), f32(m, c + 0x228)))

def main():
    a = sys.argv[1:]
    cmd, path = a[0], a[1]
    opt = {}
    i = 2; pos = []
    while i < len(a):
        if a[i].startswith('--'): opt[a[i][2:]] = a[i + 1]; i += 2
        else: pos.append(a[i]); i += 1
    if cmd == 'info':
        n = 0
        for h, m in frames(path):
            if n == 0 or h['trig']: print('poll %d state %08X pad %s trig %d' % (h['poll'], h['state'], ['%08X' % p for p in h['pad']], h['trig']))
            n += 1; last = h
        print('frames %d last poll %d' % (n, last['poll']))
    elif cmd == 'track':
        car = int(opt.get('car', '0')); every = int(opt.get('every', '1'))
        for k, (h, m) in enumerate(frames(path)):
            if k % every == 0 or h['trig']:
                print('%5d %08X pad %08X %s%s' % (h['poll'], h['state'], h['pad'][0], car_line(m, car), ' TRIGGER' if h['trig'] else ''))
    elif cmd == 'changes':
        lo, hi = int(pos[0], 16), int(pos[1], 16)
        p0 = int(opt.get('from', '0')); p1 = int(opt.get('to', '99999999'))
        prev = None
        for h, m in frames(path):
            seg = m[(lo & 0x7FFFFF):(hi & 0x7FFFFF)]
            if prev is not None and p0 <= h['poll'] <= p1:
                for j in range(len(seg)):
                    if seg[j] != prev[j]: print('%5d %08X %02X -> %02X' % (h['poll'], lo + j, prev[j], seg[j]))
            prev = seg
    elif cmd == 'dump':
        want = int(pos[0])
        for h, m in frames(path):
            if h['poll'] == want: open(pos[1], 'wb').write(m); print('wrote', pos[1]); return
        print('poll not found')

if __name__ == '__main__':
    main()
