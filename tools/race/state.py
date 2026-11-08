"""Print race-state summary from a full (word-swapped) RDRAM dump or a window."""
import sys
from winlib import *
def summary(m):
    print('mode 8014A110=%d ncars=%d laps=%d nplayers=%d' % (m.u32(0x8014A110), m.s8(0x80152744), m.s16(0x80152734), m.s16(0x801543CA)))
    if m.has(0x8002EB90): print('clock %.3f dt %.5f' % (m.f32(0x8002EB90), m.f32(0x8002EB94)))
    h = 0x80151CE8
    print('cphdr', [m.s16(h + 2*k) for k in range(6)])
    for i in range(8):
        c = car(i); r = 0x80152818 + 0x3B8*i
        print(' car%d slot=%d 7C8=%d 7CC=%d cp=%d/%d lap=%d side=%d 7DC=%d fin=%d,%d 6C4=%d | rec t=%.2f d=%.1f od=%.1f place=%d lock=%d 359=%d 358=%d st=%d' % (
            i, m.s16(c+0x7C6), m.s16(c+0x7C8), m.s8(c+0x7CC), m.s16(c+0x7E2), m.s16(c+0x7E4), m.s8(c+0x7E8), m.s8(c+0x7E9), m.s8(c+0x7DC),
            m.s8(c+0x7EA), m.s8(c+0x7EB), m.s16(c+0x6C4), m.f32(r+4), m.f32(r+0x100), m.f32(r+0x108), m.s8(r+0xEE), m.s8(r+0xEF), m.s8(r+0x359), m.s8(r+0x358), m.u8(0x80153E88+8*i+7)))
if __name__ == '__main__':
    p = sys.argv[1]
    m = load_full(p) if os.path.getsize(p) == 0x800000 else load_win(p)
    summary(m)
