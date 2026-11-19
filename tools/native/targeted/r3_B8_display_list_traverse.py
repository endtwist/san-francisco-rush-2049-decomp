"""Seeds for display_list_traverse (0x800963E8): no recorded session reaches it. Entry only (made up from the C, no ROM data): a display list of
8-byte commands (big-endian words) with sublists, in a stretch of image words that the native state maps, and the arguments (match, replace,
flags, callback). A mirror of the walk (`walk`) states the callee log: one call of the callback per command that is not 0xDE / 0xE1, with the
command's address, answered with a length in words. The reference port records the result (seed_cases.py); a mirror error shows as fewer
seeds recorded.

Command forms exercised: 0xDF (end); 0xDE call (word0 bit 16 clear) and branch (set), the address word as a full 0x803C.... address, as a
segment form (0x0Fxxxxxx), as a bare offset (top byte 0); 0xE1 followed by opcode 4 (flags 1 recurse, 2 continue, neither skips), 0xE1 not
followed by 4; other opcodes (callback / skipped as two words); the flags 4 (no recursion into calls) and 8 (replace an address equal to match).
"""
import random
import r2_b4_lib as L
import dcc_lib as D

TEMPLATE = {'addr': 0x800963E8, 'sym': b'display_list_traverse', 'ret': 'v'}
BASE = 0x803C1000
CB = 0x80096A00
CBS = (0x80096A00, 0x8008AD6C)


def norm(addr):
    if addr & 0x0F000000:
        return addr & 0xF0FFFFFF
    if not (addr & 0xFF000000):
        return addr + 0x80000000
    return addr


class Mirror:
    def __init__(self, mem, match, replace, flags, cb, rets):
        self.mem, self.match, self.replace, self.flags, self.cb = mem, match, replace, flags, cb
        self.kids = []
        self.rets = rets
        self.steps = 0

    def get(self, a):
        return self.mem.get(a, 0)

    def walk(self, dl):
        mem, flags = self.mem, self.flags
        while self.get(dl) != 0xDF000000:
            self.steps += 1
            if self.steps > 2000:
                raise RuntimeError('loop')
            word = self.get(dl)
            if (word & 0xFF000000) == 0xDE000000:
                addr = norm(self.get(dl + 4))
                if (flags & 8) and addr == self.match:
                    mem[dl + 4] = self.replace
                dl += 8
                if not (word & 0x00FF0000):
                    if not (flags & 4):
                        self.walk(addr)
                else:
                    dl = addr
            elif (word & 0xFF000000) == 0xE1000000:
                addr = norm(self.get(dl + 4))
                dl += 8
                if (self.get(dl) & 0xFF000000) == 0x04000000:
                    dl += 8
                    if flags & 2:
                        dl = addr
                    elif flags & 1:
                        self.walk(addr)
                else:
                    dl += 8
            elif self.cb != 0:
                n = self.rets[len(self.kids) % len(self.rets)]
                k = L.kid_args(D, self.cb, [('i', dl)])
                k['ret'] = (n, 0, 0, 0)
                self.kids.append(k)
                dl += n * 4
            else:
                dl += 8


def build(rnd, with_e1=True):
    """a top list at BASE and up to three sublists at BASE + 0x400 * k, every list ends with 0xDF; calls and branches only go to later lists"""
    mem = {}
    starts = [BASE + 0x400 * k for k in range(4)]
    for li, st in enumerate(starts):
        a = st
        for _ in range(rnd.randrange(1, 9)):
            kind = rnd.choice(['op', 'op', 'call', 'branch', 'e1', 'e1x', 'seg', 'off'] if with_e1 else ['op', 'call'])
            later = starts[li + 1:]
            if kind in ('call', 'branch', 'seg', 'off') and later:
                tgt = rnd.choice(later)
                if kind == 'call':
                    mem[a], mem[a + 4] = 0xDE000000, tgt
                elif kind == 'branch':
                    mem[a], mem[a + 4] = 0xDE010000, tgt
                    a += 8
                    break
                elif kind == 'seg':
                    mem[a], mem[a + 4] = 0xDE000000, tgt | 0x0F000000          # segment form: normalised to the plain address
                else:
                    mem[a], mem[a + 4] = 0xDE000000, tgt & 0x00FFFFFF
            elif kind == 'e1' and later:
                tgt = rnd.choice(later)
                mem[a], mem[a + 4] = 0xE1000000, tgt
                a += 8
                mem[a], mem[a + 4] = 0x04000000, rnd.randrange(1 << 32)
            elif kind == 'e1x':
                mem[a], mem[a + 4] = 0xE1000000, rnd.choice(starts)
                a += 8
                mem[a], mem[a + 4] = 0x06000000 | rnd.randrange(0x10000), rnd.randrange(1 << 32)
            else:
                mem[a], mem[a + 4] = (rnd.choice([0x05, 0x06, 0xE7, 0xFC, 0x01, 0xB1]) << 24) | rnd.randrange(1 << 24), rnd.randrange(1, 1 << 32)
            a += 8
        mem[a], mem[a + 4] = 0xDF000000, 0
    return mem, starts


def seed(rnd):
    mem, starts = build(rnd)
    flags = rnd.randrange(16)
    cb = rnd.choice([0, CBS[0], CBS[1]])
    rets = [2, 2, 3, 1, 4, 2]
    # a match that some DE command carries, or one that none does
    targets = [norm(v) for a, v in mem.items() if (a & 7) == 4 and (mem.get(a - 4, 0) >> 24) in (0xDE, 0xE1)]
    match = rnd.choice(targets + [0x80123456]) if targets else 0x80123456
    replace = rnd.choice([0x803C1400, 0x0F0020, 0xDEADBEEF])
    m = Mirror(dict(mem), match, replace, flags, cb, rets)
    try:
        m.walk(BASE)
    except RuntimeError:
        return None
    # words past the lists must not matter; the entry image holds the lists as built (the mirror's writes are the reference's job)
    return {'args': [BASE, match, replace, flags, cb], 'words': dict(mem), 'kids': m.kids}


def seeds(_):
    rnd = random.Random(2049)
    out = []
    while len(out) < 400:
        s = seed(rnd)
        if s is not None:
            out.append(s)
    return out
