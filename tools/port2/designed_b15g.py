#!/usr/bin/env python3
"""tools/port2/designed_b15g.py — designed oracle lines (batch 15 lane G) for four game
functions that no recorded session ever enters (docs/083):

  AdjustSpeed 0x800A2680 (pak delete-file handler)      -> gamecore/wave2/vehicle/test/cases_designed.txt
  drone_set_catchup 0x800A2990 (pak read-file handler)  -> gamecore/wave2/vehicle/test/cases_designed.txt
  stat_race_start 0x800FE080 (session code decoder)     -> gamecore/wave2/vehicle/test/cases_designed.txt
  draw_ui_element 0x800C7110 (save-block validation)    -> gamecore/wave2/world/test/cases_designed.txt

Every line is a REAL dump (repo fixtures, dumps/m64ctl) plus deliberate edits applied
identically to the ROM run and the C run (oracle `poke=`):
  * request / node / save-block structures in the free scratch RDRAM at 0x80400000;
  * hardware-only libultra pak routines patched to `jr ra; addiu v0,zero,K` (the pak file
    delete / read routines 0x8000A700 / 0x8000AEC4 and the free-blocks query 0x8000B240
    talk to the controller over SI): K chooses the outcome the port must react to;
  * the pak error callback pointer 0x80144008 (normally the blocking pak-error dialog)
    pointed at a small MIPS routine (below) that records its arguments, answers retry /
    status from a countdown, and can unlink a request node (to reach the "node vanished
    while the dialog was up" arm);
  * stat_race_start: the code-string decoder 0x800DC248 patched to jump to a routine that
    fills the decoder's bit buffer (0x8012E618) with a designed bit string and returns a
    designed verdict — the bit READER 0x800DC57C stays the ROM's.
Constants (weights, mode table, checksum operator table) are read from each dump at
generation time, never copied into a source. Lines are written between the markers
`# --- begin designed_b15g ---` / `# --- end designed_b15g ---` (rest of the file kept).
usage: python3 -B tools/port2/designed_b15g.py
"""
import gzip, os, random, struct

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
VEH = os.path.join(ROOT, 'gamecore/wave2/vehicle/test/cases_designed.txt')
WLD = os.path.join(ROOT, 'gamecore/wave2/world/test/cases_designed.txt')
BEGIN, END = '# --- begin designed_b15g ---', '# --- end designed_b15g ---'

DUMPS = [  # (case-file spelling, path)
    ('${ROOT}/gamecore/battle/fixtures/race_t1.bin.gz', 'gamecore/battle/fixtures/race_t1.bin.gz'),
    ('${ROOT}/gamecore/battle/fixtures/battle_k1.bin.gz', 'gamecore/battle/fixtures/battle_k1.bin.gz'),
    ('${ROOT}/gamecore/battle/fixtures/battle_k3.bin.gz', 'gamecore/battle/fixtures/battle_k3.bin.gz'),
    ('${M64CTL}/ai_live.bin', 'dumps/m64ctl/ai_live.bin'),
]
_cache = {}


def dump(path):
    if path not in _cache:
        p = os.path.join(ROOT, path)
        d = gzip.open(p).read() if p.endswith('.gz') else open(p, 'rb').read()
        # m64ctl dumps are word-swapped (little-endian words): the pak delete routine starts addiu sp
        if d[0xA700:0xA702] != b'\x27\xbd' and d[0xA702:0xA704] == b'\xbd\x27':
            d = b''.join(d[i:i + 4][::-1] for i in range(0, len(d), 4))
        _cache[path] = d
    return _cache[path]


def rd32(path, a):
    return struct.unpack('>I', dump(path)[a & 0x1FFFFFFF:(a & 0x1FFFFFFF) + 4])[0]


def rd8(path, a):
    return dump(path)[a & 0x1FFFFFFF]


# ---- tiny MIPS assembler (only what the routines use) ----
R = {n: i for i, n in enumerate('zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra'.split())}


def I(op, rs, rt, imm): return (op << 26) | (R[rs] << 21) | (R[rt] << 16) | (imm & 0xFFFF)
def lui(rt, imm): return I(0x0F, 'zero', rt, imm)
def addiu(rt, rs, imm): return I(0x09, rs, rt, imm)
def lw(rt, off, rs): return I(0x23, rs, rt, off)
def sw(rt, off, rs): return I(0x2B, rs, rt, off)
def sb(rt, off, rs): return I(0x28, rs, rt, off)
def lbu(rt, off, rs): return I(0x24, rs, rt, off)
def lhu(rt, off, rs): return I(0x25, rs, rt, off)
def sh(rt, off, rs): return I(0x29, rs, rt, off)
def sll(rd, rt, sa): return (R[rt] << 16) | (R[rd] << 11) | (sa << 6)
def addu(rd, rs, rt): return (R[rs] << 21) | (R[rt] << 16) | (R[rd] << 11) | 0x21
def beq(rs, rt, off): return I(0x04, rs, rt, off)
def slt(rd, rs, rt): return (R[rs] << 21) | (R[rt] << 16) | (R[rd] << 11) | 0x2A
def jr(rs): return (R[rs] << 21) | 0x08
def j(target): return (0x02 << 26) | ((target >> 2) & 0x3FFFFFF)
NOP = 0

SCR = 0x80400000
CB = 0x80400800          # pak error callback replacement
DONE = 0x80400900        # request "done" callback
DECODE = 0x80400A00      # code-string decoder replacement (stat_race_start)
# callback data: +0x700 retry countdown, +0x704 status byte, +0x708.. args a0..a3 + arg7, +0x71C calls,
#                +0x720 address of a word to clear (a list head, a request buffer; 0 = none),
#                +0x724 address of a byte to clear (the pak mutex init flag; 0 = none)
CB_CODE = [
    lui('t0', 0x8040),
    lw('t1', 0x700, 't0'), addiu('t1', 't1', -1), sw('t1', 0x700, 't0'),
    slt('t2', 'zero', 't1'),
    lw('t3', 0x10, 'sp'), sb('t2', 0, 't3'),
    lw('t3', 0x14, 'sp'), lbu('t4', 0x704, 't0'), sb('t4', 0, 't3'),
    sw('a0', 0x708, 't0'), sw('a1', 0x70C, 't0'), sw('a2', 0x710, 't0'), sw('a3', 0x714, 't0'),
    lw('t5', 0x18, 'sp'), sw('t5', 0x718, 't0'),
    lw('t6', 0x71C, 't0'), addiu('t6', 't6', 1), sw('t6', 0x71C, 't0'),
    lw('t7', 0x720, 't0'), beq('t7', 'zero', 2), NOP, sw('zero', 0, 't7'),
    lw('t8', 0x724, 't0'), beq('t8', 'zero', 2), NOP, sb('zero', 0, 't8'),
    jr('ra'), NOP,
]
DONE_CODE = [lui('t0', 0x8040), sw('a0', 0x730, 't0'), lw('t1', 0x734, 't0'), addiu('t1', 't1', 1),
             sw('t1', 0x734, 't0'), jr('ra'), NOP]
DECODE_CODE = [lui('t0', 0x8040), lui('t1', 0x8013),
               lw('t2', 0x200, 't0'), sw('t2', -0x19E8, 't1'), lw('t2', 0x204, 't0'), sw('t2', -0x19E4, 't1'),
               lw('t2', 0x208, 't0'), sw('t2', -0x19E0, 't1'), lw('t2', 0x20C, 't0'), sw('t2', -0x19DC, 't1'),
               sw('a0', 0x214, 't0'),
               lui('t5', 0x8011), lhu('t3', 0x218, 't0'), sh('t3', 0x70EC, 't5'),   # designed bit limit
               jr('ra'), lw('v0', 0x210, 't0')]


def words(addr, ws):
    return ['0x%08X:4:0x%08X' % (addr + 4 * i, w) for i, w in enumerate(ws)]


# hardware pak routines -> recorder stubs: store the arguments the caller passed (so the oracle
# compares them through RDRAM) and return the next designed result (4-entry table, by call count)
# (stub, data offset, register args, stack args): only the words the caller really passes are recorded
PATCH = {0x8000A700: (0x80400B00, 0x740, 4, 1),     # pak file delete: (pfs, company, game, name, ext)
         0x8000AEC4: (0x80400B80, 0x780, 4, 2),     # pak file read/write: (pfs, file, flag, offset, size, buf)
         0x8000B240: (0x80400C00, 0x7C0, 2, 0)}     # free blocks: (pfs, &bytes)


def recorder(b, nreg, nstack):
    c = [lui('t0', 0x8040)] + [sw('a%d' % k, b + 4 * k, 't0') for k in range(nreg)]
    for k in range(nstack):
        c += [lw('t1', 0x10 + 4 * k, 'sp'), sw('t1', b + 0x10 + 4 * k, 't0')]
    c += [lw('t3', b + 0x18, 't0'), sll('t4', 't3', 2), addu('t4', 't4', 't0'), lw('v0', b + 0x20, 't4'),
          addiu('t3', 't3', 1), jr('ra'), sw('t3', b + 0x18, 't0')]
    return c


def ret_patch(addr, k):
    stub, b, nreg, nstack = PATCH[addr]
    ks = list(k) if isinstance(k, (list, tuple)) else [k]
    ks = (ks + [ks[-1]] * 4)[:4]
    return (words(stub, recorder(b, nreg, nstack)) + words(addr, [j(stub), NOP]) +
            ['0x%08X:4:0x%08X' % (0x80400000 + b + 0x18, 0)] +
            ['0x%08X:4:0x%08X' % (0x80400000 + b + 0x20 + 4 * i, x & 0xFFFFFFFF) for i, x in enumerate(ks)])


class Line:
    def __init__(self, kind, name, dump, args, comment, extra=''):
        self.kind, self.name, self.dump, self.args, self.comment, self.extra = kind, name, dump, args, comment, extra
        self.pokes = []

    def text(self):
        # the oracle reads at most 2047 characters per option and 64 ops per patch= / pre=: overflow
        # word pokes (single 4-byte stores) move to `w:ADDR:VAL` ops — patch= for direct lines
        # (applied after load), pre= for captures (applied before the parent runs; a capture's
        # patch= would only be applied at the target's entry)
        poke, patch, n = [], [], 0
        for x in self.pokes:
            f = x.split(':')
            if n + len(x) + 1 > 2000 and len(f) == 3 and f[1] == '4' and len(patch) < 64:
                patch.append('w:%X:%X' % (int(f[0], 0), int(f[2], 0)))
                continue
            poke.append(x)
            n += len(x) + 1
        p = (' poke=' + ','.join(poke)) if poke else ''
        q = ((' pre=' if self.kind in ('capture', 'capos') else ' patch=') + ','.join(patch)) if patch else ''
        assert len(p) < 2047 and len(q) < 2047, (self.name, len(p), len(q))
        return '%s %s %s %s%s%s%s  # designed b15g: %s' % (self.kind, self.name, self.dump, self.args, p, q, self.extra,
                                                          self.comment)


# ---- pak request handlers ----
NODE, REQ, NODE2, REQ2 = SCR + 0x000, SCR + 0x040, SCR + 0x020, SCR + 0x100


def pak_state(L, path, port, index, gsync, list_cfg, retries, status, done, buf, clear_list, osmode, clear_word=None, clear_init=0):
    """common pak-request state: node at NODE -> request REQ; the port's pending list."""
    L.pokes += words(CB, CB_CODE) + words(DONE, DONE_CODE)
    L.pokes += ['0x80144008:4:0x%08X' % CB, '0x80400700:4:%d' % retries, '0x80400704:1:0x%02X' % status,
                '0x8040071C:4:0', '0x80400734:4:0']
    L.pokes += ['0x%08X:4:0x%08X' % (NODE, REQ), '0x%08X:4:0x%08X' % (NODE2, REQ2)]
    L.pokes += ['0x%08X:4:0x%08X' % (REQ + 8, done), '0x%08X:1:%d' % (REQ + 0x10, port),
                '0x%08X:1:%d' % (REQ + 0x11, index), '0x%08X:4:0x%08X' % (REQ + 0x48, buf)]
    # the port's pending list 0x80144D60 + 16 * port (0x80091FBC / 0x8009211C format: +0 indirect,
    # +1 doubly linked, +4 count, +8 head, +0xC tail; an element is a node whose *node record holds
    # +0 next node, +4 previous node)
    head = 0x80144D68 + 16 * port
    chain = {'self': [NODE], 'second': [NODE2, NODE], 'other': [NODE2], 'none': []}[list_cfg]
    rec = {NODE: REQ, NODE2: REQ2}
    for nd in (NODE, NODE2):
        nx = chain[chain.index(nd) + 1] if nd in chain and chain.index(nd) + 1 < len(chain) else 0
        pv = chain[chain.index(nd) - 1] if nd in chain and chain.index(nd) > 0 else 0
        L.pokes += ['0x%08X:4:0x%08X' % (rec[nd], nx), '0x%08X:4:0x%08X' % (rec[nd] + 4, pv)]
    L.pokes += ['0x%08X:4:%d' % (head - 4, len(chain)), '0x%08X:4:0x%08X' % (head, chain[0] if chain else 0),
                '0x%08X:4:0x%08X' % (head + 4, chain[-1] if chain else 0)]
    L.pokes.append('0x80400720:4:0x%08X' % (clear_word if clear_word else head if clear_list else 0))
    L.pokes.append('0x80400724:4:0x%08X' % (0x8011194C if clear_init else 0))
    L.pokes.append('0x8011194C:1:%d' % gsync)
    if not osmode:
        # mutex 0x801497D0 free (one message), heap lock 0x80152770 free: the ROM's real queue code runs
        L.pokes += ['0x801497D8:4:%d' % (1 if gsync else 0), '0x80152778:4:1']
    # poison the controller / file words the handlers write
    ctl = 0x80144030 + port * 0x304
    fil = ctl + index * 0x28
    L.pokes += ['0x%08X:4:0x5A5A5A5A' % (ctl + 0x74), '0x%08X:4:0x5A5A5A5A' % (ctl + 0x78),
                '0x%08X:4:0x5A5A5A5A' % (fil + 0x8C), '0x%08X:1:0xA5' % (fil + 0x86)]
    L.pokes += ['0x%08X:2:0x%04X' % (fil + 0x88, (index * 37 + 8) & 0x1F8),
                '0x%08X:4:0x%08X' % (fil + 0x90, 0x4E523244 + index),     # game code
                '0x%08X:2:0x%04X' % (fil + 0x94, 0x3550 + port)]           # company code
    L.pokes.append('0x8011EAE8:1:0x77')


def adjust_lines():
    out = []
    rnd = random.Random(1501)
    cfgs = []
    # (patch K or None=real code, retries, list, done, clear, gsync, os)
    for K in (0, None, 1, 2, 3, 4, 6, 8, 11, 12, 0x7FFF):
        for lst in ('self', 'second', 'other', 'none'):
            cfgs.append((K, 1, lst, 0, 0, 1, 1))
    cfgs += [(0, 1, 'self', DONE, 0, 1, 1), (0, 1, 'self', DONE, 0, 0, 1), (0, 1, 'none', 0, 0, 0, 0),
             (0, 1, 'self', DONE, 0, 1, 0), (0, 1, 'second', DONE, 0, 0, 0)]
    for retries in (2, 3):
        cfgs += [(5, retries, 'self', 0, 0, 1, 1), (5, retries, 'second', 0, 0, 0, 1), (5, retries, 'self', 0, 1, 1, 1),
                 (5, retries, 'self', 0, 0, 1, 0), (5, retries, 'second', 0, 1, 0, 0)]
    cfgs += [(5, 2, 'self', 0, 'init', 1, 1), (5, 2, 'second', 0, 'init', 1, 0), (5, 1, 'self', 0, 'init', 0, 0)]
    # error, retry, then success (the delete routine's results by call: 4 entries)
    cfgs += [((5, 0), 2, 'self', DONE, 0, 1, 1), ((1, 0), 3, 'second', 0, 0, 1, 0), ((8, 3, 0), 3, 'self', DONE, 0, 0, 1)]
    # port bytes >= 0x80 (the request's port is an unsigned byte): ROM addressing far above player 3
    cfgs += [(0, 1, 'self', DONE, 0, 1, 1, 0x84), (5, 2, 'self', 0, 0, 1, 1, 0xC1), ((5, 0), 2, 'second', 0, 0, 1, 0, 0x9F)]
    for n, cfg in enumerate(cfgs):
        K, retries, lst, done, clear, gsync, osm = cfg[:7]
        sp, path = DUMPS[n % len(DUMPS)]
        port, index = (cfg[7] if len(cfg) > 7 else n % 4), (n * 5) % 16
        L = Line('direct', 'AdjustSpeed', sp, '0x%08X' % NODE,
                 'port %d file %d, delete %s, retry x%d, list %s, done %s%s, init %d%s' % (
                     port, index, 'real' if K is None else 'K=%s' % (K,), retries - 1, lst, 'cb' if done else '0',
                     {0: '', 1: ', dialog unlinks', 'init': ', dialog clears the mutex init flag'}[clear], gsync,
                     ', os' if osm else ''),
                 ' os=1' if osm else '')
        pak_state(L, path, port, index, gsync, lst, retries, rnd.randrange(256), done, 0, clear == 1, osm,
                  clear_init=clear == 'init')
        if K is not None:
            L.pokes += ret_patch(0x8000A700, K)
        L.pokes += ret_patch(0x8000B240, 0)
        out.append(L.text())
    return out


def catchup_lines():
    out = []
    rnd = random.Random(1502)
    cfgs = []
    # (K for the read routine, retries, list, size, offset, os, request size)
    for K in (0, 1, 2, 3, 4, 6, 7, 8, 9, 11, 12, 0x7FFF):
        cfgs.append((K, 1, 'self', 0x40, 0, 1, 0x40))
    cfgs += [(0, 1, 'self', 0x41, 0x20, 1, 0x60), (0, 1, 'self', 0x1F, 0x80, 1, 0x1F), (0, 1, 'none', 0x58, 0, 1, 0x58),
             (0, 1, 'self', 0x58, 0x40, 0, 0x60), (0, 1, 'other', 0x20, 0x100, 0, 0x20)]
    for retries in (1, 2, 3):
        for lst in ('self', 'second', 'other', 'none'):
            cfgs.append((5, retries, lst, 0x40 + 8 * retries, 0x20 * retries, 1, 0x48 + 8 * retries))
    cfgs += [(5, 2, 'self', 0x40, 0x40, 0, 0x40), (5, 1, 'second', 0x30, 0, 0, 0x38), (6, 1, 'self', 0x40, 0, 0, 0x40)]
    cfgs = [c + (None,) for c in cfgs]
    cfgs += [(5, 1, 'self', 0x40, 0, 1, 0x40, 'buf'), (5, 1, 'second', 0x40, 0x20, 0, 0x40, 'buf'),
             (5, 2, 'self', 0x40, 0, 1, 0x40, 'init'), (5, 1, 'self', 0x20, 0x40, 0, 0x20, 'init')]
    # error, retry, then success; port bytes >= 0x80
    cfgs += [((5, 0), 2, 'self', 0x40, 0x60, 1, 0x40, None), ((1, 2, 0), 3, 'second', 0x3F, 0x20, 0, 0x48, None),
             (0, 1, 'self', 0x40, 0, 1, 0x40, None, 0x84), ((5, 0), 2, 'self', 0x21, 0x40, 0, 0x30, None, 0xC1)]
    for n, cfg in enumerate(cfgs):
        K, retries, lst, size, offset, osm, rsize, clr = cfg[:8]
        sp, path = DUMPS[(n + 1) % len(DUMPS)]
        port, index = (cfg[8] if len(cfg) > 8 else (n + 2) % 4), (n * 3 + 1) % 16
        gsync = 0 if n % 7 == 3 else 1
        L = Line('direct', 'drone_set_catchup', sp, '0x%08X 0x%X 0x%X' % (NODE, offset, size),
                 'port %d file %d, read K=%s size %d (req %d) off %d, retry x%d, list %s, init %d%s%s' % (
                     port, index, (K,), size, rsize, offset, retries - 1, lst, gsync, ', os' if osm else '',
                     {None: '', 'buf': ', dialog drops the buffer', 'init': ', dialog clears the mutex init flag'}[clr]),
                 ' os=1' if osm else '')
        pak_state(L, path, port, index, gsync, lst, retries, rnd.randrange(256), 0, 0, n % 5 == 4 and not clr, osm,
                  clear_word=REQ + 0x48 if clr == 'buf' else None, clear_init=clr == 'init')
        L.pokes.append('0x%08X:4:0x%X' % (REQ + 0x40, rsize))
        L.pokes += ret_patch(0x8000AEC4, K)
        # if 9: the delete handler runs (ROM code in both runs): let it succeed
        L.pokes += ret_patch(0x8000A700, 0) + ret_patch(0x8000B240, 0)
        out.append(L.text())
    # the "buffer already present" early return
    for n in range(2):
        sp, path = DUMPS[n]
        L = Line('direct', 'drone_set_catchup', sp, '0x%08X 0 0x40' % NODE, 'request already owns a buffer: no-op', ' os=1')
        pak_state(L, path, n, 2, 1, 'self', 1, 0, 0, 0x80401000, 0, 1)
        out.append(L.text())
    # AdjustSpeed with a REAL heap buffer: capture its entry from drone_set_catchup (read error 9)
    for n, (sp, path) in enumerate(DUMPS[:3]):
        for osm in (1, 0):
            L = Line('capos' if osm else 'capture', 'AdjustSpeed', sp, '0x800A2990 1',
                     'entry from the read handler (read error 9 -> delete) with its freshly allocated buffer%s' % (', os' if osm else ''),
                     ' pregs=a0:0x%08X,a1:0x40,a2:0x40' % NODE)
            pak_state(L, path, n + 1, 3 + n, 1, 'self', 1, 0, DONE if n & 1 else 0, 0, 0, osm)
            L.pokes.append('0x%08X:4:0x40' % (REQ + 0x40))
            L.pokes += ret_patch(0x8000AEC4, 6) + ret_patch(0x8000A700, 0) + ret_patch(0x8000B240, 0)
            out.append(L.text())
    return out


# ---- stat_race_start ----
def bits(fields):
    v, p = 0, 0
    for val, n in fields:
        v |= (val & ((1 << n) - 1)) << p
        p += n
    return v.to_bytes(16, 'little')


def race_lines():
    out = []
    rnd = random.Random(1503)
    for n in range(40):
        sp, path = DUMPS[n % 3]          # fixtures: input_rec0[sel] resolves to a session record
        W = [rd32(path, 0x8011176C + 4 * i) for i in range(6)]
        T = [rd32(path, 0x80111784 + 4 * i) for i in range(8)]
        mode = n % 8
        if T[mode] == 0:
            mode = (mode + 1) % 8
        ok = 1
        length = 1 + rnd.randrange(max(1, min(31, 4 * T[mode] - 1)))
        option, seed, level = n & 1, rnd.randrange(1 << 20), rnd.randrange(8)
        vals = [w * length for w in W]
        rnd.shuffle(vals)
        what = 'accept'
        k = n % 10
        if k == 1:
            ok, what = 0, 'code rejected'
        elif k == 2:
            length, what = 0, 'length 0'
        elif k == 3:
            length, what = 4 * T[mode], 'length = 4*T[mode]'
            vals = [w * length for w in W]
        elif k == 4:
            mode = [m for m in range(8) if T[m] == 0][0] if 0 in T else mode
            what = 'mode with T = 0' if T[mode] == 0 else 'accept'
        elif k == 5:           # largest value one above weight0*length, sum kept
            i0 = vals.index(max(vals))
            vals[i0] += 1
            j0 = vals.index(min(vals))
            vals[j0] -= 1
            what = 'max > w0*length'
        elif k == 6:
            vals[rnd.randrange(6)] += 1
            what = 'sum + 1'
        elif k == 7:           # max exactly w0*length (boundary accept), ties in the sort
            vals = sorted(vals)
            what = 'accept (sorted ascending)'
        elif k == 8:
            vals = sorted(vals, reverse=True)
            what = 'accept (sorted descending)'
        vals = [v & 0x1FF for v in vals]
        b = bits([(mode, 3), (option, 1), (length, 5), (seed, 20), (level, 3)] + [(v, 9) for v in vals])
        L = Line('direct', 'stat_race_start', sp, '0x%08X' % (SCR + 0x300),
                 '%s: mode %d opt %d len %d level %d values %s' % (what, mode, option, length, level, vals))
        L.pokes += words(DECODE, DECODE_CODE) + words(0x800DC248, [j(DECODE), NOP])
        L.pokes += ['0x%08X:4:0x%08X' % (SCR + 0x200 + 4 * i, struct.unpack('>I', b[4 * i:4 * i + 4])[0]) for i in range(4)]
        L.pokes.append('0x%08X:4:0x%08X' % (SCR + 0x210, [1, 2, 0x80000000][n % 3] if ok else 0))
        # bit limit left by the decoder (the real one restores 86; some lines leave room for more reads)
        L.pokes.append('0x%08X:2:%d' % (SCR + 0x218, 86 if n % 4 else 100 + n % 13))
        sel = n % 4
        L.pokes.append('0x%08X:1:%d' % (0x8014A118 + 1 + 76 * rd8(path, 0x801543D4), sel))
        # poison the per-player tables (the session record is cleared by 0x800FDF88 itself)
        L.pokes += ['0x80155140:4:0xA5A5A5A5', '0x80155148:4:0xA5A5A5A5:12:4']
        out.append(L.text())
    return out


# ---- draw_ui_element ----
def checksum(path, data):
    tab = [rd32(path, 0x80123C20 + 4 * i) for i in range(6)]
    ops = {}
    for k, a in enumerate(tab):
        ops[k] = {0x800B46A0: 'sub', 0x800B46AC: 'or', 0x800B46B8: 'and', 0x800B46C4: 'xor',
                  0x800B46D0: 'mul', 0x800B46E4: 'div'}[a]
    v = 0
    for b in data:
        op = ops.get(b & 7, 'add')
        if op == 'sub': v = (v - b) & 0xFFFFFFFF
        elif op == 'or': v |= b
        elif op == 'and': v &= b
        elif op == 'xor': v ^= b
        elif op == 'mul': v = (v * b) & 0xFFFFFFFF
        elif op == 'div': v = v // b
        else: v = (v + b) & 0xFFFFFFFF
    return v


def ui_lines():
    out = []
    rnd = random.Random(1504)
    H, OBJ, P, BLK = SCR + 0x000, SCR + 0x010, SCR + 0x050, SCR + 0x100
    n = 0
    for fmt_ok in (1, 0):
        for c1_ok in (1, 0):
            for both in (0, 1):
                for c2_ok in ((1, 0) if both else (1,)):
                    for dele in (0, 1):
                        for has_node in ((0, 1) if dele else (0,)):
                            for rep in range(2):
                                sp, path = DUMPS[1 + (n % 2)]
                                data = bytearray(rnd.randrange(256) for _ in range(0x100))
                                data[4] = 0x11 if fmt_ok else rnd.choice([0x10, 0x12, 0x00, 0x91])
                                l2 = rnd.randrange(1, 0x90)
                                data[0x3C:0x40] = struct.pack('>I', l2)
                                c1 = checksum(path, bytes(data[4:0x44]))
                                data[0:4] = struct.pack('>I', c1 if c1_ok else (c1 ^ (1 << rnd.randrange(32))))
                                c2 = checksum(path, bytes(data[0x58:0x58 + l2]))
                                data[0x44:0x48] = struct.pack('>I', c2 if c2_ok else (c2 + 1) & 0xFFFFFFFF)
                                # the checksum covers +0x3C..+0x43 (len2, word +0x40), +0x44 is outside block 1
                                assert checksum(path, bytes(data[4:0x44])) == c1
                                node = NODE + 0x400 if has_node else 0
                                L = Line('direct', 'draw_ui_element', sp, '0x%08X %d %d' % (H, dele, both),
                                         'format %s, sum1 %s, %s, delete %d%s' % (
                                             'ok' if fmt_ok else 'bad', 'ok' if c1_ok else 'bad',
                                             ('sum2 ' + ('ok' if c2_ok else 'bad')) if both else 'block 1 only', dele,
                                             ', request node' if has_node else ''),
                                         ' args=t0,t1,t2')
                                L.pokes += ['0x%08X:4:0x%08X' % (H, OBJ), '0x%08X:4:0x%08X' % (OBJ + 4, node),
                                            '0x%08X:4:0x%08X' % (OBJ + 0x28, P), '0x%08X:4:0x%08X' % (P, BLK)]
                                L.pokes += ['0x%08X:4:0x%08X' % (BLK + i, struct.unpack('>I', bytes(data[i:i + 4]))[0])
                                            for i in range(0, 0x100, 4)]
                                if has_node:
                                    # the delete handler (ROM code in both runs): request queued, delete succeeds
                                    nd, rq = NODE + 0x400, NODE + 0x440
                                    L.pokes += ['0x%08X:4:0x%08X' % (nd, rq), '0x%08X:4:0' % rq, '0x%08X:4:0' % (rq + 8),
                                                '0x%08X:1:%d' % (rq + 0x10, n % 4), '0x%08X:1:%d' % (rq + 0x11, n % 16),
                                                '0x%08X:4:0' % (rq + 0x48), '0x%08X:4:0' % (rq + 4),
                                                '0x%08X:4:0x%08X' % (0x80144D68 + 16 * (n % 4), nd),
                                                '0x%08X:4:0x%08X' % (0x80144D6C + 16 * (n % 4), nd),
                                                '0x%08X:4:1' % (0x80144D64 + 16 * (n % 4)),
                                                '0x801497D8:4:1', '0x8011194C:1:1']
                                    L.pokes += ret_patch(0x8000A700, 0) + ret_patch(0x8000B240, 0)
                                out.append(L.text())
                                n += 1
    return out


def splice(path, lines, header):
    old = open(path).read().splitlines() if os.path.exists(path) else header
    if BEGIN in old:
        i, k = old.index(BEGIN), old.index(END)
        old = old[:i] + old[k + 1:]
    new = old + [BEGIN] + lines + [END]
    open(path, 'w').write('\n'.join(new) + '\n')
    print('%s: %d designed_b15g lines' % (os.path.relpath(path, ROOT), len(lines)))


def main():
    splice(VEH, adjust_lines() + catchup_lines() + race_lines(), [])
    splice(WLD, ui_lines(), [
        '# gamecore/wave2/world/test/cases_designed.txt — hand-designed lines (not generated by the',
        '# batch tools), run by test.sh in the shared-driver evidence step (tools/port/w2_evidence.sh).',
        '# Block below: tools/port2/designed_b15g.py (batch 15 lane G).'])


if __name__ == '__main__':
    main()
