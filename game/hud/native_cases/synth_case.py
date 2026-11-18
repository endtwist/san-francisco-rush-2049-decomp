#!/usr/bin/env python3
"""synth_case.py -- hand-made cases for tools/native/diffcheck: the domain edges the 22 sessions never reach, and the
functions the sessions never call.

A case is what tools/native/record_calls writes (harness/dc_main.c, load_file): the call's arguments and return value, every
32-bit word it touched with its value at entry and at exit, and the callee calls it made. This writes such records for
functions that read their state and return (or write words, or call with nothing else), with the expected result given by
hand from the function's documented behaviour, never from the native code under test.

    synth_case.py OUT_DIR            writes OUT_DIR/synth/<ROM addr>.dcc for every function of the tables below

A case file lands in `<cases>/synth/`: diffcheck reads every session directory, so the cases run with the recorded ones.
Nothing derives from the ROM: the words are small made-up values. The directory is regenerated, never committed.
"""
import os
import struct
import sys

MAGIC = 0x31434344


def _args(kinds, vals):
    out = b''
    for k, v in zip(kinds, vals):
        out += struct.pack('<IQ', ord(k), v & 0xFFFFFFFFFFFFFFFF if k != 'i' else v & 0xFFFFFFFF)
    return out


def case(addr, origin, kinds, vals, retk, ret, words, calls=(), seq=1):
    """words: {address: (entry, exit)}; calls: [(callee address, [arg bits], return value, [(address, value after)], [(address, value read)])]"""
    b = struct.pack('<5I', MAGIC, addr, seq, 0x8081A000, len(kinds))
    b += struct.pack('<2I', ord(retk) | (ord(origin) << 8), 0)
    b += _args(kinds, vals)
    b += struct.pack('<3IQ', ret & 0xFFFFFFFF, 0, 0, 0)
    b += struct.pack('<I', len(words))
    for a in sorted(words):
        e, x = words[a]
        b += struct.pack('<3I', a & 0x1FFFFFFF, e & 0xFFFFFFFF, x & 0xFFFFFFFF)
    b += struct.pack('<I', len(calls))
    for ca, cargs, cret, chg, cin in calls:
        b += struct.pack('<2I', ca, len(cargs)) + b''.join(struct.pack('<IQ', ord('i'), x & 0xFFFFFFFF) for x in cargs)
        b += struct.pack('<3IQ', cret & 0xFFFFFFFF, 0, 0, 0)
        b += struct.pack('<I', len(chg)) + b''.join(struct.pack('<2I', a & 0x1FFFFFFF, v & 0xFFFFFFFF) for a, v in chg)
        b += struct.pack('<I', len(cin)) + b''.join(struct.pack('<2I', a & 0x1FFFFFFF, v & 0xFFFFFFFF) for a, v in cin)
    return b


def bytes_to_words(base, data, existing=None):
    """a byte string at an address as words (big-endian), same entry and exit"""
    w = dict(existing or {})
    for i, v in enumerate(data):
        a = (base + i) & ~3
        cur = w.get(a, (0, 0))[0]
        sh = 24 - 8 * ((base + i) & 3)
        cur = (cur & ~(0xFF << sh)) | ((v & 0xFF) << sh)
        w[a] = (cur, cur)
    return w


def word(a, v, w=None):
    w = dict(w or {})
    w[a] = (v & 0xFFFFFFFF, v & 0xFFFFFFFF)
    return w


HUMANS = 0x8014A108     # num_humans, s16 (upper half of the word at 0x8014A108)


def unlock_accessors():
    """unl_*_unlocked(row, col): the flag byte of player `row`, entry `col`; anything outside the table reads as 0 in the native code"""
    out = {}
    for addr, name, base, rows, cols in ((0x800F7620, 'unl_car_unlocked', 0x80150E30, 4, 13), (0x800F75B0, 'unl_frame_unlocked', 0x80150F40, 4, 6),
                                          (0x800F75D0, 'unl_tire_unlocked', 0x80150F00, 4, 5), (0x800F75EC, 'unl_trans_unlocked', 0x80150EB8, 4, 8),
                                          (0x800F7604, 'unl_engine_unlocked', 0x80150ED8, 4, 9)):
        tbl = bytes((1 + (i % 3)) if i % 2 == 0 else 0 for i in range(rows * cols))
        w = bytes_to_words(base, tbl)
        cs = []
        for r in range(rows):
            for c in (0, 1, cols - 1):
                cs.append(case(addr, 'g', 'ii', (r, c), 'i', tbl[r * cols + c], w))
        for r, c in ((rows, 0), (0, cols), (-1, 0), (0, -1), (rows, cols), (0x7FFFFFFF, 0), (0, 0x7FFFFFFF)):
            cs.append(case(addr, 'g', 'ii', (r, c), 'i', 0, w))
        out[addr] = cs
    return out


def unl_any():
    out = {}
    # unl_any_track(idx): any of the first num_humans players has flag idx of 19 set
    base = 0x80150DD8
    cs = []
    for humans in range(0, 5):
        for idx in (0, 7, 18):
            for owner in range(4):
                tbl = bytearray(76)
                tbl[owner * 19 + idx] = 1
                w = bytes_to_words(base, bytes(tbl))
                w = word(HUMANS, humans << 16, w)
                cs.append(case(0x800F7644, 'g', 'i', (idx,), 'i', 1 if owner < humans else 0, w))
        for idx in (19, -1, 0x7FFFFFFF):
            tbl = bytearray(76)
            tbl[19 + 3] = 1
            tbl[0] = 1
            w = word(HUMANS, humans << 16, bytes_to_words(base, bytes(tbl)))
            cs.append(case(0x800F7644, 'g', 'i', (idx,), 'i', 0, w))
    out[0x800F7644] = cs
    # unl_any_circuit(field): any of the first num_humans players has circuit flag `field` of 4 set (0x80150E88, 4 per player)
    base = 0x80150E88
    cs = []
    for humans in range(0, 5):
        for field in range(4):
            for owner in range(4):
                tbl = bytearray(16)
                tbl[owner * 4 + field] = 1
                w = word(HUMANS, humans << 16, bytes_to_words(base, bytes(tbl)))
                cs.append(case(0x800F7564, 'g', 'i', (field,), 'i', 1 if owner < humans else 0, w))
        for field in (4, -1, 0x7FFFFFFF):
            tbl = bytes([1] * 16)
            w = word(HUMANS, humans << 16, bytes_to_words(base, tbl))
            cs.append(case(0x800F7564, 'g', 'i', (field,), 'i', 0, w))
    out[0x800F7564] = cs
    return out


TABLES = [unlock_accessors, unl_any]

if __name__ == '__main__':
    d = os.path.join(sys.argv[1], 'synth')
    os.makedirs(d, exist_ok=True)
    allc = {}
    for t in TABLES:
        for addr, cs in t().items():
            allc.setdefault(addr, []).extend(cs)
    for addr, cs in allc.items():
        with open(os.path.join(d, '%08X.dcc' % addr), 'wb') as f:
            for c in cs:
                f.write(c)
    print('synth_case: %d cases of %d functions in %s' % (sum(len(c) for c in allc.values()), len(allc), d))
