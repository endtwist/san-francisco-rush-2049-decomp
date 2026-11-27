"""tools/native/targeted/dcc_lib.py -- reader and writer of the call records (.dcc) of tools/native/record_calls.py.

The record format is the one harness/dc_main.c reads (load_file): a header (magic 'DCC1', function address, sequence number, entry
shadow-stack pointer, argument count), the return kind, the origin string, the arguments (kind u32, bits u64), the return
(ri, ri2, rf u32, rd u64), the touched words (physical address, entry value, exit value; values as the game reads a u32), and the
calls the function made (address, arguments, return, the words each one changed, the words it read). A targeted case is a
record written by hand for a branch the 22 recorded sessions never reach; whether its expectations are right is decided by the
unconverted port: `diffcheck --cases DIR --tree REFTREE FUNCTION` (no --state) must pass it before the native code is judged.
"""
import struct

MAGIC = 0x31434344
MAGIC_EV = 0x32434344  # 'DCC2': a record with switch events (the other threads' writes at the switch points: game/runtime/pp_registry.c of the recorder)
KIND_I = 105          # 'i': a 32-bit integer argument or return


def read(path):
    d = open(path, 'rb').read()
    p = 0
    out = []

    def u32():
        nonlocal p
        v = struct.unpack_from('<I', d, p)[0]
        p += 4
        return v

    def u64():
        nonlocal p
        v = struct.unpack_from('<Q', d, p)[0]
        p += 8
        return v

    def args(n):
        r = []
        for _ in range(n):
            k = u32()
            b = u64()
            r.append((k, b))
        return r

    while p < len(d):
        magic = u32()
        if magic not in (MAGIC, MAGIC_EV):
            break
        c = {'addr': u32(), 'seq': u32(), 'sp': u32()}
        n = u32()
        c['retk'] = u32()
        sl = u32()
        c['sym'] = d[p:p + sl]
        p += (sl + 3) & ~3
        c['args'] = args(n)
        c['ret'] = (u32(), u32(), u32(), u64())
        nw = u32()
        c['w'] = [list(struct.unpack_from('<III', d, p + 12 * i)) for i in range(nw)]
        p += 12 * nw
        nk = u32()
        kids = []
        for _ in range(nk):
            k = {'addr': u32()}
            na = u32()
            k['args'] = args(na)
            k['ret'] = (u32(), u32(), u32(), u64())
            nc = u32()
            k['chg'] = [tuple(struct.unpack_from('<II', d, p + 8 * i)) for i in range(nc)]
            p += 8 * nc
            ni = u32()
            k['in'] = [tuple(struct.unpack_from('<II', d, p + 8 * i)) for i in range(ni)]
            p += 8 * ni
            kids.append(k)
        c['kids'] = kids
        c['ev'] = []
        if magic == MAGIC_EV:       # { child, ordinal, switch address, [(phys, value), ...] }
            for _ in range(u32()):
                ch, od, sw, n = u32(), u32(), u32(), u32()
                c['ev'].append((ch, od, sw, [tuple(struct.unpack_from('<II', d, p + 8 * i)) for i in range(n)]))
                p += 8 * n
        out.append(c)
    return out


def write(path, cases):
    b = bytearray()

    def u32(v):
        b.extend(struct.pack('<I', v & 0xFFFFFFFF))

    def u64(v):
        b.extend(struct.pack('<Q', v & 0xFFFFFFFFFFFFFFFF))

    def args(a):
        for k, v in a:
            u32(k)
            u64(v)

    for c in cases:
        u32(MAGIC_EV if c.get('ev') else MAGIC)
        u32(c['addr'])
        u32(c['seq'])
        u32(c['sp'])
        u32(len(c['args']))
        u32(c['retk'])
        u32(len(c['sym']))
        b.extend(c['sym'])
        b.extend(b'\0' * (((len(c['sym']) + 3) & ~3) - len(c['sym'])))
        args(c['args'])
        ri, ri2, rf, rd = c['ret']
        u32(ri); u32(ri2); u32(rf); u64(rd)
        u32(len(c['w']))
        for a, e, x in c['w']:
            u32(a); u32(e); u32(x)
        u32(len(c['kids']))
        for k in c['kids']:
            u32(k['addr'])
            u32(len(k['args']))
            args(k['args'])
            ri, ri2, rf, rd = k['ret']
            u32(ri); u32(ri2); u32(rf); u64(rd)
            u32(len(k['chg']))
            for a, v in k['chg']:
                u32(a); u32(v)
            u32(len(k['in']))
            for a, v in k['in']:
                u32(a); u32(v)
        if c.get('ev'):
            u32(len(c['ev']))
            for ch, od, sw, ws in c['ev']:
                u32(ch); u32(od); u32(sw); u32(len(ws))
                for a, v in ws:
                    u32(a); u32(v)
    open(path, 'wb').write(bytes(b))


THREAD_TAIL = 0x8002C3D0     # __osThreadTail: the empty thread queue an OSMesgQueue's mtqueue / fullqueue point at


def queue_created(q, buf, count):
    """the words osCreateMesgQueue(q, buf, count) writes (OSMesgQueue: mtqueue, fullqueue, validCount, first, msgCount, msg). A thread main's seed states
    its own queue as created already: the reference's osCreateMesgQueue is a host shim that writes no word of the image, the original and the native code
    write these, so the seed holds them at the values they get (both sides then leave them unchanged)."""
    return {q: THREAD_TAIL, q + 4: THREAD_TAIL, q + 8: 0, q + 12: 0, q + 16: count, q + 20: buf}


def kid(addr, args=(), ret=0, chg=(), ins=()):
    """a call the function under test makes: integer arguments (a float is ('f', IEEE bits)), the return value, the words (address, value) it changes"""
    return {'addr': addr, 'args': [((102, a[1] & 0xFFFFFFFF) if isinstance(a, tuple) else (KIND_I, a & 0xFFFFFFFF)) for a in args], 'ret': (ret & 0xFFFFFFFF, 0, 0, 0),
            'chg': [(a & 0x1FFFFFFF, v & 0xFFFFFFFF) for a, v in chg], 'in': [(a & 0x1FFFFFFF, v & 0xFFFFFFFF) for a, v in ins]}


def case(template, args, words, kids, seq):
    """a case of the function of `template` (a record read from a recording): new arguments, the touched words as
    {physical word address: (entry, exit)} and the calls made"""
    return {'addr': template['addr'], 'seq': seq, 'sp': template['sp'], 'retk': template['retk'], 'sym': template['sym'],
            'args': [(KIND_I, a & 0xFFFFFFFF) for a in args], 'ret': (0, 0, 0, 0),
            'w': [[a, e, x] for a, (e, x) in words.items()], 'kids': kids}
