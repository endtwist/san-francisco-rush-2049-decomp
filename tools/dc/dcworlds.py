"""Reader for DMnWORLDS (placement) files. Container like OBJS: u32 dir_offset,
u32 n; directory {tag (byte-reversed), offset, count}: WHDR (8 B), WOBJ (instances),
and in Aug: GTLD/GDAT. Feb DM9WORLDS is the N64 big-endian variant.
WOBJ record (100 B Feb/Apr, 104 B Aug): char name[16]; float m[9] (3x3 rotation, row-major);
float pos[3]; u32 size(0x40); s16 a; s16 b; then 7 words (bbox min/max for world
geometry; for WEPICON_* pickups: s16 a = slot/id, b = -1, floats (0,-1,0,-1,1,4,1))."""
import struct

def parse(d):
    be = struct.unpack('<I', d[4:8])[0] > 16
    E = '>' if be else '<'
    off, n = struct.unpack_from(E + 'II', d, 0)
    dirs = {}
    for k in range(n):
        tag, o, c = struct.unpack_from(E + '4sII', d, off + 12 * k)
        dirs[(tag if be else tag[::-1]).decode()] = (o, c)
    recs = []
    level = d[0x10:0x20].split(b'\0')[0].decode()
    wo, wn = dirs['WOBJ']
    later = sorted(o for (o, c) in dirs.values() if o > wo) + [off]
    rs = (later[0] - wo) // wn if wn else 100      # 100 B (Feb/Apr) or 104 B (Aug: extra u32 at +72)
    for k in range(wn):
        p = wo + rs * k
        name = d[p:p + 16].split(b'\0')[0].decode('ascii', 'replace')
        m = struct.unpack_from(E + '9f', d, p + 16)
        pos = struct.unpack_from(E + '3f', d, p + 52)
        sz, a, b = struct.unpack_from(E + 'Ihh', d, p + 64)
        tail = d[p + 72:p + rs]
        f = struct.unpack_from(E + '%df' % ((rs - 76) // 4), d, p + rs - 4 * ((rs - 76) // 4))
        recs.append(dict(name=name, rot=m, pos=pos, size=sz, a=a, b=b, tail_hex=tail.hex(), f=[round(x, 4) for x in f[-6:]]))
    p = wo + rs * wn
    return dict(level=level, big_endian=be, dirs=dirs, header=struct.unpack_from(E + '4I', d, 0), objects=recs, tail_off=p)
