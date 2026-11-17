#!/usr/bin/env python3
"""F3DEX2 display-list interpreter for extraction + frame replay.

One interpreter for both jobs:
  * stream mode (object streams: track/arena objects, car parts): geometry +
    texture state only; G_MTX/G_POPMTX/G_MOVEWORD/G_MOVEMEM raise (the static
    extractor does not model a transform change inside an object), unknown
    opcodes raise (plan 040 B.5: never drop geometry silently).
  * frame mode (the whole frame DL left in RDRAM): matrices, segments,
    every RDP command; object calls can be intercepted by a callback.
Every triangle is emitted with the texture the RDP would sample, from the
emulated TMEM in rdp.RDPState (G_TEXTURE tile/level/on, tiles, loads, TLUT,
combiner). G_DL push (DE00) is a real call (the game's texture programs are
called this way and contain only RDP state); G_DL nopush (DE01) is a
branch (stream mode: only forward within 64 KB, the skipped block is walked
on a state copy and reported, references/tracks-and-roads.md Finding on DE01 blocks).
"""
import rdp

GEOM = {0x01, 0x05, 0x06, 0x07}
STREAM_STATE = {0xD7, 0xD9, 0xE0, 0xE2, 0xE3, 0xE7, 0xFC, 0xFA, 0xFB, 0xF7, 0xF8, 0xF9, 0xE6, 0xE8, 0xE9,
                0xFD, 0xF5, 0xF3, 0xF4, 0xF2, 0xF0}
# frame-mode commands with no texture/geometry effect we model
FRAME_IGNORE = {0xE0, 0xE7, 0xE6, 0xE8, 0xE9, 0xF7, 0xF8, 0xF9, 0xED, 0xEE, 0xFE, 0xFF, 0xF6, 0xE1, 0xF1,
                0xE4, 0xE5, 0x03, 0x00, 0xDD}
SHADE = 'SHADE'


class UnknownCommand(Exception):
    pass


class Tri:
    __slots__ = ('v', 'clip', 'tex', 'uvx', 'flags', 'alpha', 'at', 'obj', 'mips', 'tile', 'prog', 'rs')

    def __init__(self, **kw):
        for k in Tri.__slots__:
            setattr(self, k, kw.get(k))


class Walker:
    def __init__(self, ram, state=None, frame=False):
        self.ram = ram
        self.st = state if state is not None else rdp.RDPState(ram)
        self.frame = frame
        self.buf = [None] * 64          # (raw vtx tuple, clip 4-vector or None)
        self.mv = None
        self.proj = None
        self.mvstack = []
        self.seg = [0] * 16
        self.textures = {}              # key -> decoded dict
        self.cache = {}                 # (gen, tile desc, textlut, need) -> key
        self.tex_errors = {}            # message -> count
        self.census = {}
        self.vtx_loads = 0
        self.unresolved = 0
        self.branches = []              # (offset, w0, w1)
        self.prog = None                # last DE00 target (texture program) called
        self.on_call = None             # frame mode: f(walker, target, at) -> True to skip descent
        self.lights = {}                # frame mode: G_MOVEMEM G_MV_LIGHT offset -> raw bytes (lookat X=0, Y=24)

    # -- addresses
    def addr(self, w1):
        if self.frame:
            s = (w1 >> 24) & 0xF
            if w1 & 0x80000000 or s == 0:
                return w1 | 0x80000000
            return (self.seg[s] + (w1 & 0xFFFFFF)) | 0x80000000
        return w1 | 0x80000000

    # -- texture of the current state
    def _decode(self, ti, need=True):
        s = self.st
        ck = (s.gen, s.tiles[ti].desc(), s.textlut, need)
        k = self.cache.get(ck)
        if k is None:
            d = s.decode_tile(ti, need_loaded=need)
            k = d['key']
            if k not in self.textures:
                self.textures[k] = d
            self.cache[ck] = k
        return k

    def current_texture(self):
        """-> (key or SHADE or None-if-unresolvable, mips, uv transform, flags)."""
        s = self.st
        flags = set()
        if s.texgen:
            flags.add('texgen')
        if s.geom & 0x00020000:
            flags.add('lit')
        try:
            units = rdp.combiner_texels(s.combine, s.cycle) if s.combine else None
        except rdp.RDPError:
            units = None
        if units is None:
            flags.add('no-combiner')
            units = {0}
        if not s.tex_on or not units:
            if s.tex_on == 0 and units:
                flags.add('tex-off-combiner-reads-texel')
            return SHADE, [], None, flags
        if units == {1}:
            flags.add('texel1-only')
        ti = s.tex_tile
        try:
            k = self._decode(ti)
        except rdp.RDPError as e:
            m = str(e)
            self.tex_errors[m] = self.tex_errors.get(m, 0) + 1
            return None, [], None, flags | {'stale'}
        mips = []
        if s.tex_level and (s.textlod or 1 in units):
            for j in range(1, s.tex_level + 1):
                try:
                    mips.append(self._decode((ti + j) & 7))
                except rdp.RDPError as e:
                    mips.append(None)
                    m = 'mip: ' + str(e)
                    self.tex_errors[m] = self.tex_errors.get(m, 0) + 1
        if ti != 0:
            flags.add('tile%d' % ti)
        return k, mips, s.uv_transform(ti), flags

    # -- matrices (frame mode)
    def _mtx(self, w0, w1):
        a = self.addr(w1)
        m = read_mtx(self.ram, a)
        p = (w0 & 0xFF) ^ 1                      # F3DEX2: G_MTX_PUSH is inverted
        if p & 4:
            self.proj = m if (p & 2) else mul(m, self.proj)
        else:
            if p & 1:
                self.mvstack.append(self.mv)
            self.mv = m if (p & 2) else mul(m, self.mv)

    def _clip(self, x, y, z):
        if self.mv is None or self.proj is None:
            return None
        v = [x * self.mv[0][c] + y * self.mv[1][c] + z * self.mv[2][c] + self.mv[3][c] for c in range(4)]
        return [v[0] * self.proj[0][c] + v[1] * self.proj[1][c] + v[2] * self.proj[2][c] + v[3] * self.proj[3][c]
                for c in range(4)]

    # -- main loop
    def run(self, start, emit, max_cmds=400000, stop=None, depth_limit=16):
        """Execute from `start` until the top-level G_ENDDL. emit(Tri) per triangle.
        Returns the address of the terminating G_ENDDL."""
        a = start
        calls = []
        ram = self.ram
        for _ in range(max_cmds):
            if stop is not None and a >= stop and not calls:
                return a
            w0, w1 = ram.u32(a), ram.u32(a + 4)
            op = w0 >> 24
            self.census[op] = self.census.get(op, 0) + 1
            if op == 0x01:
                n = (w0 >> 12) & 0xFF
                v0 = ((w0 >> 1) & 0x7F) - n
                if n == 0 or v0 < 0 or v0 + n > 64:
                    raise UnknownCommand('G_VTX out of range at %08x: %08x %08x' % (a, w0, w1))
                bank = self.addr(w1)
                self.vtx_loads += 1
                for i in range(n):
                    b = ram.rd(bank + i * 16, 16)
                    x = int.from_bytes(b[0:2], 'big', signed=True)
                    y = int.from_bytes(b[2:4], 'big', signed=True)
                    z = int.from_bytes(b[4:6], 'big', signed=True)
                    u = int.from_bytes(b[8:10], 'big', signed=True)
                    v = int.from_bytes(b[10:12], 'big', signed=True)
                    self.buf[v0 + i] = ((x, y, z, u, v, (b[12], b[13], b[14], b[15])),
                                        self._clip(x, y, z) if self.frame else None)
            elif op in (0x05, 0x06, 0x07):
                b = ram.rd(a, 8)
                idxs = ((b[1] // 2, b[2] // 2, b[3] // 2),) if op == 0x05 else \
                    ((b[1] // 2, b[2] // 2, b[3] // 2), (b[5] // 2, b[6] // 2, b[7] // 2))
                tex = None
                for t in idxs:
                    if any(i >= 64 or self.buf[i] is None for i in t):
                        self.unresolved += 1
                        continue
                    if tex is None:
                        tex = self.current_texture()
                        alpha = None
                        if tex[0] == SHADE and self.st.combine:
                            alpha = rdp.combiner_alpha(self.st.combine, self.st.cycle,
                                                       self.st.prim[3] / 255.0, self.st.env[3] / 255.0)
                    k, mips, uvx, flags = tex
                    emit(Tri(v=[self.buf[i][0] for i in t], clip=[self.buf[i][1] for i in t], tex=k,
                             uvx=uvx, flags=flags, mips=mips, at=a, tile=self.st.tex_tile, prog=self.prog,
                             alpha=alpha, rs=self.st.render_state()))
            elif op == 0xDE:
                kind = (w0 >> 16) & 0xFF
                tgt = self.addr(w1)
                if kind == 0:
                    if self.on_call and self.on_call(self, tgt, a):
                        a += 8
                        continue
                    if len(calls) >= depth_limit:
                        raise UnknownCommand('G_DL nesting too deep at %08x' % a)
                    if (ram.u32(tgt) >> 24) == 0xFD:
                        self.prog = '%08X' % tgt
                    calls.append(a + 8)
                    a = tgt
                    continue
                elif kind == 1:
                    if self.frame:
                        a = tgt
                        continue
                    self.branches.append((a - start, w0, w1))
                    if not (a < tgt <= a + 0x10000):
                        raise UnknownCommand('G_DL branch at %08x leaves the stream (-> %08x)' % (a, tgt))
                    self.on_branch(a, tgt)
                    a = tgt
                    continue
                else:
                    raise UnknownCommand('G_DL variant %02x at %08x: %08x %08x' % (kind, a, w0, w1))
            elif op == 0xDF:
                if not calls:
                    return a
                a = calls.pop()
                continue
            elif op == 0xDA:
                if not self.frame:
                    raise UnknownCommand('G_MTX inside an object stream at %08x' % a)
                self._mtx(w0, w1)
            elif op == 0xD8:
                if not self.frame:
                    raise UnknownCommand('G_POPMTX inside an object stream at %08x' % a)
                for _ in range(max(1, w1 // 64)):
                    if self.mvstack:
                        self.mv = self.mvstack.pop()
            elif op == 0xDB:
                if not self.frame:
                    raise UnknownCommand('G_MOVEWORD inside an object stream at %08x' % a)
                if ((w0 >> 16) & 0xFF) == 6:            # G_MW_SEGMENT
                    self.seg[((w0 & 0xFFFF) // 4) & 15] = w1 & 0xFFFFFF
            elif op == 0xDC:
                if not self.frame:
                    raise UnknownCommand('G_MOVEMEM inside an object stream at %08x' % a)
                if (w0 & 0xFF) == 10:                      # G_MV_LIGHT: lookat X/Y at 0/24, lights at (n+2)*24
                    ln = (((w0 >> 19) & 0x1F) + 1) * 8
                    self.lights[((w0 >> 8) & 0xFF) * 8] = bytes(ram.rd(self.addr(w1), min(ln, 24)))
            elif op == 0x04 and self.frame:
                pass                                       # G_BRANCH_Z: not taken (depth unknown)
            elif op == 0x02 and self.frame:
                pass                                       # G_MODIFYVTX
            elif self.st.execute(w0, w1, '%08X' % a):
                if not self.frame and op not in STREAM_STATE:
                    raise UnknownCommand('opcode 0x%02X not allowed in an object stream at %08x' % (op, a))
            elif op in FRAME_IGNORE and (self.frame or op in STREAM_STATE or op == 0xE0):
                pass
            else:
                raise UnknownCommand('unknown F3DEX2 opcode 0x%02X at %08x (from %08x): %08x %08x'
                                     % (op, a, start, w0, w1))
            a += 8
        raise UnknownCommand('display list %08x did not terminate within %d commands' % (start, max_cmds))

    def on_branch(self, a, tgt):
        pass


def read_mtx(ram, a):
    m = [[0.0] * 4 for _ in range(4)]
    for i in range(16):
        hi = ram.s16(a + 2 * i)
        lo = ram.u16(a + 32 + 2 * i)
        m[i // 4][i % 4] = ((hi << 16) | lo) / 65536.0
    return m


def mul(a, b):
    return [[sum(a[i][k] * b[k][j] for k in range(4)) for j in range(4)] for i in range(4)]


def find_frame_starts(ram):
    """True starts of the frame display lists: the 'DA380007' projection load
    (references/tracks-and-roads.md Finding 11) preceded by the frame's RDP/RSP setup (segment
    DB06, init DL calls, color image, cycle type...). Walk back over
    non-zero commands to the zero padding in front of the list."""
    import re
    out = []
    for m in re.finditer(b'\xda\x38\x00\x07', ram.d[:0x200000]):
        if m.start() % 8:
            continue
        root = 0x80000000 + m.start()
        a = root
        for _ in range(256):
            p = a - 8
            if ram.u32(p) == 0 and ram.u32(p + 4) == 0:
                break
            a = p
        out.append((a, root))
    return out


def apply_uv(v, uvx):
    """raw vertex UV (10.5 GBI) -> tile-relative 10.5 coordinate."""
    if uvx is None:
        return [v[3], v[4]]
    su, sv, ou, ov = uvx
    u = v[3] * su - ou
    w = v[4] * sv - ov
    return [int(u) if u == int(u) else u, int(w) if w == int(w) else w]
