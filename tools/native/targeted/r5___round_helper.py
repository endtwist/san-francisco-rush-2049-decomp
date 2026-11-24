"""Seeds for __round_helper (0x80004674: value (double), exponent cell or 0, start, end, nextDigit, sign cell): a digit string of 1..11 bytes inside a filler of 'x' (the
carry goes one byte before the start), digits ordinary, all nines, all zeros (a negative sign: the sign cell is cleared), a '.' in the middle, the last byte never '.';
value zero or a fraction of either sign (below, at and above one half through the ulp), nextDigit '0'..'9' and a byte outside the digits, the exponent cell absent
or holding a negative, zero and positive count; sign cell '-', 0 or another byte. The buffer sits in the u8 block lang_data. Entry only; the reference records
the result (seed_cases.py)."""
import random
import r5_u9_lib as L
import r5_u9_fmt_lib as F

TEMPLATE = {'addr': 0x80004674, 'sym': b'__round_helper', 'ret': 'i', 'sp': 0x8081A000}


def seeds(_):
    rnd = random.Random(0x4674)
    out = []
    rod = F.rodata()

    def mk(digits, value, nextdigit, expo, sign, s0):
        base = L.BASE + 0x200 + 4 * rnd.randrange(0, 8)
        m = L.Bytes()
        m.put(base, [ord('x')] * 40)
        m.put(base + s0, digits)
        sa = L.BASE + 0x100
        ea = L.BASE + 0x110
        m.put(sa, [sign])
        words = m.words()
        words.update(rod)
        ea_arg = 0
        if expo is not None:
            ea_arg = ea
            e = expo & 0xFFFFFFFF
            for k in range(4):
                m.put(ea + k, [(e >> (24 - 8 * k)) & 0xFF])
            words = m.words()
            words.update(rod)
        start = base + s0
        end = base + s0 + len(digits) - 1
        out.append({'args': [('d', F.d_bits(value)), ea_arg, start, end, nextdigit, sa], 'words': words, 'kids': []})

    fracs = [0.0, 0.5, -0.5, 0.25, -0.25, 0.75, 0.4999999, 0.5000001, 0.05, 0.95, -0.95, 0.999999, 1e-9, -1e-9, 0.49, 0.51]
    for it in range(1500):
        n = 1 + rnd.randrange(11)
        digs = []
        for _ in range(n):
            r = rnd.randrange(6)
            digs.append(ord('9') if r == 0 else ord('0') if r == 1 else ord('0') + rnd.randrange(10))
        if n > 2 and rnd.randrange(2):
            digs[1 + rnd.randrange(n - 2)] = ord('.')
        mode = rnd.randrange(8)
        if mode == 0:
            digs = [ord('9') if c != ord('.') else c for c in digs]
        elif mode == 1:
            digs = [ord('0') if c != ord('.') else c for c in digs]
        if digs[-1] == ord('.'):
            digs[-1] = ord('5')
        sign = ord('-') if rnd.randrange(2) else rnd.choice((0, 0, 1, ord('+')))
        value = rnd.choice(fracs) if rnd.randrange(3) else F.rd(rnd)
        if value != value or abs(value) > 1e15:
            value = 0.5
        if rnd.randrange(2):
            value = value - int(value)
        nd = rnd.choice((ord('0') + rnd.randrange(10), ord('0') + rnd.randrange(10), ord('5'), ord('4'), ord('9'), ord('0'), 0x20, 0xFF, ord('.')))
        expo = rnd.choice((None, None, 0, 1, 5, -1, -9, 29, rnd.randrange(30) - 10))
        mk(digs, value, nd, expo, sign, 8 + rnd.randrange(4))
    # every digit length with the carry running through the whole string and a '-' sign
    for n in range(1, 12):
        for expo in (None, 0, 3):
            for sign in (ord('-'), 0):
                for nd in (ord('0'), ord('4'), ord('5'), ord('9')):
                    mk([ord('9')] * n, 0.0, nd, expo, sign, 9)
                    mk([ord('0')] * n, 0.0, nd, expo, sign, 9)
                    mk([ord('9')] * (n - 1) + [ord('5')] if n > 1 else [ord('5')], 0.5, nd, expo, sign, 8)
    return out
