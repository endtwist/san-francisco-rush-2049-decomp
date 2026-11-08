"""DMnPATH / DMnPATHBACK (drone route) files. Stored BIG-endian on the DC discs
too: the Aug-2000 DC DMnPATH.LZS decode byte-identical to the N64 ROM's route
resources (0x9E + level) for all 8 arenas, so the N64 code reads them unchanged.
Layout (partial, enough to plot):
  +0  u16 k (0x1D in most arenas, 0x15 in DM10, 0x10 in the shared PATHBACK)
  +2  6 bytes 0
  +8  u16 n_nodes, u16 0
  +12 n_nodes x 0x50 B: float pos[3], float dir[4] (unit xz heading), u32 0x271,
      u16 link fields (+0x20..), 0xFFFF padding, float (cumulative distance?) last
  then further u16/s16 tables (not decoded)."""
import struct, math

def parse(d):
    k, = struct.unpack_from('>H', d, 0)
    n, = struct.unpack_from('>H', d, 8)
    nodes = []
    for i in range(n):
        o = 12 + 0x50 * i
        if o + 0x50 > len(d): break
        x, y, z = struct.unpack_from('>3f', d, o)
        f = struct.unpack_from('>4f', d, o + 12)
        u, = struct.unpack_from('>I', d, o + 28)
        links = struct.unpack_from('>8H', d, o + 32)
        last, = struct.unpack_from('>f', d, o + 0x4C)
        if not all(math.isfinite(v) for v in (x, y, z)): break
        nodes.append(dict(pos=[x, y, z], dir=list(f), w28=u, links=list(links), last=last))
    return dict(k=k, n=n, nodes=nodes, rest_bytes=len(d) - 12 - 0x50 * n)
