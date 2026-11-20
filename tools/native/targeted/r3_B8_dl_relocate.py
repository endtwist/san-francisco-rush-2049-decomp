"""Seeds for dl_relocate (0x80096734): the recorded sessions take few segment / mask / opcode combinations. A 0xE1 followed by opcode 4 (the branch to
the address the 0xE1 carried) cannot be seeded: the relocated address never has the 0x80 prefix and the original faults on it ("bad address"), so the
mirror rejects every such list (`run`). Entry only (made up from the C,
no ROM data): a display list of 8-byte commands in a stretch of image words that the native state maps, the arguments (base, segment or -1, flag, mask),
and a mirror of the walk (`run`) that states the callee log (dl_vtx_records_mark on the first vertex load). The reference port records the result
(seed_cases.py); a mirror error shows as fewer seeds recorded. Jumps only go forward inside the stated list (the thunk hands the function the list up to
its first end command plus two commands).
"""
import random
import r2_b4_lib as L
import dcc_lib as D

TEMPLATE = {'addr': 0x80096734, 'sym': b'dl_relocate', 'ret': 'v'}
BASE = 0x803C5000
VTX_MARK = 0x800966D8


def relocated(word, base, seg):
    if seg < 0:
        return (word & 0x0F000000) | ((word + base) & 0x00FFFFFF)
    return ((word + base) & 0x00FFFFFF) | ((seg & 15) << 24)


def run(mem, base, seg, flag, mask):
    kids = []
    cmd = BASE
    saved = 0
    target = 0
    first = True
    steps = 0
    get = lambda a: mem.get(a, 0)
    while True:
        steps += 1
        if steps > 200:
            return None
        w0, w1 = get(cmd), get(cmd + 4)
        op = w0 >> 24
        next_op = get(cmd + 8) >> 24
        if op in (1, 221, 222, 218, 220) or (op == 225 and next_op in (4, 221)) or op >= 253:
            target = relocated(w1, base, seg)
            mem[cmd + 4] = target
        if op < 5:
            if op == 1:
                if first:
                    first = False
                    kids.append(L.kid_args(D, VTX_MARK, [('i', target), ('i', flag)]))
            elif op == 4:
                if saved == 0:
                    return kids
                phys = 0x80000000 | (saved & 0x1FFFFFFF)
                if not (BASE <= phys < BASE + 0x400) or phys & 3:
                    return None
                cmd = phys
        else:
            if op == 223:
                return kids
            if op == 224:
                fw = w0
                if ((fw & 0x00FF0000) >> 16) == 1 and not ((1 << ((fw & 0xFFFF) & 31)) & mask):
                    target = relocated(w1, base, seg)
                    mem[cmd] = 0xDE010000
                    mem[cmd + 4] = target
            elif op == 225:
                saved = get(cmd + 4)
        cmd += 8


def build(rnd):
    mem = {}
    n = rnd.randrange(3, 12)
    a = BASE
    cmds = []
    for k in range(n):
        kind = rnd.choice(['vtx', 'de', 'dc', 'e1x', 'e1b', 'e0', 'img', 'other', 'e1e'])
        if kind == 'vtx':
            cmds.append((0x01000000 | rnd.randrange(0x10000), 0x00000100 + 8 * rnd.randrange(64)))
        elif kind == 'de':
            cmds.append((rnd.choice([0xDE, 0xDC, 0xDD, 0xDA]) << 24 | rnd.randrange(0x10000), 0x01000000 | (0x200 * rnd.randrange(32))))
        elif kind == 'dc':
            cmds.append((0xDC000000, rnd.randrange(1, 1 << 32)))
        elif kind == 'e1x':      # not followed by 4 or 221: skipped like any other
            cmds.append((0xE1000000, rnd.randrange(1 << 32)))
            cmds.append((0x06000000 | 0, 0))     # opcode 6: nothing to do
        elif kind == 'e1b':      # the branch: the saved address is the 24-bit offset of a command later in the list
            cmds.append((0xE1000000, BASE + 8 * rnd.randrange(n + 2, n + 5) - 0x80000000 if False else 0))
            cmds.append((0x04000000, 0))
        elif kind == 'e1e':
            cmds.append((0xE1000000, rnd.randrange(1 << 32)))
            cmds.append((0xDD000000, rnd.randrange(1 << 32)))
        elif kind == 'e0':
            cmds.append((0xE0000000 | (rnd.choice([0, 1, 1]) << 16) | rnd.randrange(0, 40), rnd.randrange(1 << 24)))
        elif kind == 'img':
            cmds.append((rnd.choice([0xFD, 0xFE, 0xFF, 0xFC]) << 24, rnd.randrange(1 << 24)))
        else:
            cmds.append((rnd.choice([0x02, 0x03, 0x05, 0x07, 0xE7, 0xB6]) << 24 | rnd.randrange(1 << 16), rnd.randrange(1 << 32)))
    cmds.append((0xDF000000, 0))
    cmds.append((0, 0))
    cmds.append((0, 0))
    # the branch targets: point each E1-before-4 at a command later in the list (offset form or full address)
    for i, (w0, w1) in enumerate(cmds):
        if w0 == 0xE1000000 and i + 1 < len(cmds) and cmds[i + 1][0] >> 24 == 4:
            later = rnd.randrange(i + 2, len(cmds) - 2) if i + 2 < len(cmds) - 2 else len(cmds) - 3
            off = (BASE + 8 * later) & 0x00FFFFFF
            cmds[i] = (w0, off)
    for i, (w0, w1) in enumerate(cmds):
        mem[BASE + 8 * i] = w0
        mem[BASE + 8 * i + 4] = w1
    return mem


def seed(rnd):
    mem = build(rnd)
    # the relocation: base 0 keeps a saved address pointing back into the list (offset form, segment 0 or kept)
    base = rnd.choice([0, 0, 0x100, 0x10000])
    seg = rnd.choice([-1, 0, 3, 17])
    flag = rnd.randrange(4)
    mask = rnd.choice([0, 0xFFFFFFFF, 0x2, 0x5])
    m = dict(mem)
    kids = run(m, base, seg, flag, mask)
    if kids is None:
        return None
    return {'args': [BASE, base, seg, flag, mask], 'words': dict(mem), 'kids': kids}


def seeds(_):
    rnd = random.Random(2049)
    out = []
    tries = 0
    while len(out) < 400 and tries < 100000:
        tries += 1
        s = seed(rnd)
        if s is not None:
            out.append(s)
    return out
