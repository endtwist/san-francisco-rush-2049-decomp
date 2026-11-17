#!/usr/bin/env python3
"""Strict F3DEX2 display-list walker for Rush 2049 object streams.

Semantics (validated in references/tracks-and-roads.md, re-validated here by the
regression fixtures in tools/content/test.sh):
  G_VTX  0x01: n = (w0>>12)&0xFF, v0 = ((w0>>1)&0x7F) - n, bank = w1|0x80000000,
               16-byte records s16 x,y,z,flag, s16 u,v, u8 r,g,b,a; 64-slot
               persistent vertex buffer (units 1/16 ft, UV GBI 10.5).
  G_TRI1 0x05: (b1,b2,b3)//2      G_TRI2 0x06: (b1,b2,b3)//2 + (b5,b6,b7)//2
  G_QUAD 0x07: (b1,b2,b3)//2 + (b5,b6,b7)//2 -- gbi.h (F3DEX_GBI_2)
               gSP1Quadrangle(v0,v1,v2,v3,flag) packs tri (v0,v1,v2) into w0
               bits 0-23 and tri (v0,v2,v3) into w1 bits 0-23 with the same
               __gsSP1Triangle_w1 layout as G_TRI2 (byte 4 unused); the
               F3DEX2 ucode handles 0x07 exactly like 0x06. No 0x07 occurs in
               any census so far (synthetic test only).
  G_DL   0xDE: w0 bits 16-23 == 0 (G_DL_PUSH, call) -> in object streams always
               a TEXTURE program at w1 (the game's texture-bind convention);
               == 1 (G_DL_NOPUSH, branch) -> standard F3DEX2 jump. In track
               streams every DE01 jumps a few commands FORWARD inside the same
               stream, skipping a block (T1: 29 blocks / 462 tris, overhead
               trolley wires drawn with render mode C8112230). Doc 039 called
               this a 'UV-scroll' hook (unvalidated). With follow_branch=True
               the walker obeys the hardware semantics and skips the block;
               the skipped tris are still reported (Stream.skipped).
  G_ENDDL 0xDF: end.
All other opcodes that the census found in object streams are pure render
state and are accepted and recorded but have no geometric effect. ANY OTHER
OPCODE RAISES UnknownCommand -- the extractor must fail loudly so a new track
or car can never silently drop geometry (plan 040 B.5).
"""

STATE_OPS = {
    0xD7: 'G_TEXTURE', 0xD9: 'G_GEOMETRYMODE', 0xE0: 'G_SPNOOP',
    0xE2: 'G_SETOTHERMODE_L', 0xE3: 'G_SETOTHERMODE_H', 0xE7: 'G_RDPPIPESYNC',
    0xFC: 'G_SETCOMBINE', 0xFA: 'G_SETPRIMCOLOR', 0xFB: 'G_SETENVCOLOR',
    0xF7: 'G_SETFILLCOLOR', 0xF8: 'G_SETFOGCOLOR', 0xF9: 'G_SETBLENDCOLOR',
    0xE6: 'G_RDPLOADSYNC', 0xE8: 'G_RDPTILESYNC', 0xE9: 'G_RDPFULLSYNC',
    0xFD: 'G_SETTIMG', 0xF5: 'G_SETTILE', 0xF3: 'G_LOADBLOCK',
    0xF4: 'G_LOADTILE', 0xF2: 'G_SETTILESIZE', 0xF0: 'G_LOADTLUT',
    0xDB: 'G_MOVEWORD', 0xDC: 'G_MOVEMEM', 0xDA: 'G_MTX', 0xD8: 'G_POPMTX',
}
GEOM_OPS = {0x01: 'G_VTX', 0x05: 'G_TRI1', 0x06: 'G_TRI2', 0x07: 'G_QUAD',
            0xDE: 'G_DL', 0xDF: 'G_ENDDL'}


class UnknownCommand(Exception):
    pass


class Stream:
    """Result of walking one stream."""
    def __init__(self, start):
        self.start = start
        self.tris = []          # list of ([v,v,v], tex) ; v = (x,y,z,u,v,(r,g,b,a))
        self.untextured = 0     # tris drawn before any texture bind
        self.unresolved = 0     # tris referencing an unloaded slot
        self.census = {}
        self.uv_scroll = []     # (stream offset, w0, w1) of DE01 hooks
        self.vtx_loads = 0
        self.skipped = []       # tris inside branched-over blocks (follow_branch)
        self.end = None


def walk(ram, start, *, allow=None, keep_untextured=False, max_cmds=200000,
         truncate_banks_at=None, initial_tex=None, mtx_cb=None, follow_branch=False,
         _stop=None, _buf=None):
    """Walk an F3DEX2 object stream starting at `start` (RDRAM address).

    keep_untextured: emit tris before any DE bind with tex=None (cars use this
    for the shadow/untextured clusters); tracks drop them (legacy behaviour,
    counted in .untextured).
    """
    st = Stream(start)
    buf = _buf if _buf is not None else [None] * 64
    tex = initial_tex
    a = start
    for _ in range(max_cmds + (1 if _stop else 0)):
        if _stop is not None and a >= _stop:
            st.end = a
            return st
        w0 = ram.u32(a)
        w1 = ram.u32(a + 4)
        op = w0 >> 24
        st.census[op] = st.census.get(op, 0) + 1
        if op == 0x01:
            n = (w0 >> 12) & 0xFF
            v0 = ((w0 >> 1) & 0x7F) - n
            if n == 0 or v0 < 0 or v0 + n > 64:
                raise UnknownCommand('G_VTX out of range at %08x: %08x %08x' % (a, w0, w1))
            bank = w1 | 0x80000000
            st.vtx_loads += 1
            for i in range(n):
                o = bank + i * 16
                b = ram.rd(o, 16)
                x = int.from_bytes(b[0:2], 'big', signed=True)
                y = int.from_bytes(b[2:4], 'big', signed=True)
                z = int.from_bytes(b[4:6], 'big', signed=True)
                u = int.from_bytes(b[8:10], 'big', signed=True)
                v = int.from_bytes(b[10:12], 'big', signed=True)
                buf[v0 + i] = (x, y, z, u, v, (b[12], b[13], b[14], b[15]))
        elif op in (0x05, 0x06, 0x07):
            b = ram.rd(a, 8)
            if op == 0x05:
                idxs = ((b[1] // 2, b[2] // 2, b[3] // 2),)
            else:   # 0x06 G_TRI2 and 0x07 G_QUAD share the encoding
                idxs = ((b[1] // 2, b[2] // 2, b[3] // 2), (b[5] // 2, b[6] // 2, b[7] // 2))
            for t in idxs:
                if any(i >= 64 or buf[i] is None for i in t):
                    st.unresolved += 1
                    continue
                if tex is None and not keep_untextured:
                    st.untextured += 1
                    continue
                st.tris.append(([buf[i] for i in t], tex))
        elif op == 0xDE:
            kind = (w0 >> 16) & 0xFF
            if kind == 0:
                tex = '%08X' % (w1 | 0x80000000)
            elif kind == 1:
                st.uv_scroll.append((a - start, w0, w1))
                if follow_branch:          # G_DL_NOPUSH: jump, no return
                    tgt = w1 | 0x80000000
                    if not (a < tgt <= a + 0x10000):
                        raise UnknownCommand('G_DL branch at %08x leaves the stream (-> %08x)' % (a, tgt))
                    # collect what the hardware skips (geometry only, for the report)
                    sub = walk(ram, a + 8, allow=allow, keep_untextured=keep_untextured,
                               initial_tex=tex, max_cmds=(tgt - a) // 8 - 1, _stop=tgt, _buf=list(buf))
                    st.skipped.extend(sub.tris)
                    a = tgt
                    continue
            else:
                raise UnknownCommand('G_DL variant %02x at %08x: %08x %08x' % (kind, a, w0, w1))
        elif op == 0xDF:
            st.end = a
            return st
        elif op in STATE_OPS:
            if allow is not None and op not in allow:
                raise UnknownCommand('%s (0x%02X) not allowed in this stream at %08x: %08x %08x'
                                     % (STATE_OPS[op], op, a, w0, w1))
            if op == 0xDA and mtx_cb:
                mtx_cb(w0, w1)
        else:
            raise UnknownCommand('unknown F3DEX2 opcode 0x%02X at %08x (stream %08x): %08x %08x'
                                 % (op, a, start, w0, w1))
        a += 8
    raise UnknownCommand('stream %08x did not terminate within %d commands' % (start, max_cmds))


# Tracks: every pure-state opcode is accepted (and counted in the census the
# extractor reports), but matrix/movemem ops are NOT: a G_MTX/G_POPMTX/
# G_MOVEWORD/G_MOVEMEM inside an object stream would change the vertex
# transform, which the static extractor does not model -> fail loudly.
# History: doc-018 census (T1) = D7 D9 E0 E2 E3 E7 FC; T4 added F9 (stream
# 803194C8) and FA (8031A990) -- both colour registers, no geometric effect.
TRACK_ALLOW = set(STATE_OPS) - {0xDA, 0xD8, 0xDB, 0xDC}
