"""Seeds for voices_update (0x80097CA0), round 5 U4-venue-objects. The sessions call it with few voices and requests; these seeds state only the entry
(the voice table, the request queue, the counters and the callee log a model of the original's flow expects) and the reference records the result
(seed_cases.py): a seed whose callee calls differ from the declared log is dropped, nothing in a seed is an expectation.

Run: seed_cases.py --cases DIR --ref-tree REFTREE --fn voices_update --spec this.py --dc-tree game
"""
import random
import struct

TEMPLATE = {'addr': 0x80097CA0, 'sym': b'voices_update', 'ret': 'v'}

RUNNING = 0x80110284      # snd_manager.voices_running (byte at +0x48, the high byte of the word)
STOP_PENDING = 0x8011028C  # snd_voices.stop_pending
TABLE_PTR = 0x80144C48
COUNT = 0x801460F4
TOTAL = 0x80144DB8
HIST = 0x801460C8         # five words
TAIL = 0x8014616C         # voice_req_active_list.tail
FREE_HEAD = 0x80146140    # voice_req_free_list.head
TABLE = 0x80215B00
NODES = 0x80216000
FREE_NODE = 0x80216800

STOP, START, KEYOFF = 0x80095924, 0x80097AFC, 0x8001FE58
VOL, SURR, DOPP, PAN = 0x8001FEA4, 0x8001FF4C, 0x8001FFA0, 0x8001FFF4
CHECK, MONO, LREMOVE, LINSERT = 0x800201D0, 0x80020518, 0x8009211C, 0x80091FBC

FLOATS = [-2.0, -2.0, -1.0, -0.3, 0.0, 0.25, 0.5, 1.0, 1.5, 3.0, 200.0]


def fbits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def u8conv(x):
    """pp_f2i_u8 / u16: truncate, a negative value gives all ones"""
    w = int(x)
    return 0xFFFFFFFF if w < 0 else w


def make(D, rnd, n, nreq, running, pending):
    words = {}
    kids = []
    voices = []
    for i in range(n):
        v = {'in': rnd.choice([0, 1, 1, 1]), 'hold': rnd.choice([0, 1, 1]), 'stopping': rnd.choice([0, 0, 1]), 'koff': rnd.choice([0, 0, 1]),
             'marked': rnd.choice([0, 1, 1]), 'deferred': rnd.choice([0, 0, 0, 1]), 'handle': rnd.randrange(1, 0xFFFFFF) << 8 | i,
             'fx': rnd.choice([0x11, 0x12, 0x13, 0xFFFFFFFF]), 'addr': TABLE + 24 * i}
        voices.append(v)
        a = v['addr']
        words[a] = v['in'] << 24 | v['hold'] << 16 | v['stopping'] << 8 | v['koff']
        words[a + 4] = v['marked'] << 24 | v['deferred'] << 16
        words[a + 8] = v['handle']
        words[a + 16] = v['fx']
    reqs = []
    for k in range(nreq):
        kind = rnd.choice([0, 0, 1, 2, 2, 3, 3, 3, 4, 5])
        key = 0 if (kind in (0, 1, 4, 5) and rnd.random() < 0.2) else rnd.choice(voices)['addr'] if voices else 0
        r = {'addr': NODES + 32 * k, 'kind': kind, 'busy': rnd.choice([0, 0, 5, 9, 12]), 'key': key,
             'f': [rnd.choice(FLOATS) for _ in range(4)]}
        reqs.append(r)
    for k, r in enumerate(reqs):
        a = r['addr']
        words[a] = 0
        words[a + 4] = reqs[k - 1]['addr'] if k > 0 else 0
        words[a + 8] = r['kind'] << 24 | r['busy'] << 16
        words[a + 12] = r['key']
        for j in range(4):
            words[a + 16 + 4 * j] = fbits(r['f'][j])
    words[TAIL] = reqs[-1]['addr'] if reqs else 0
    words[FREE_HEAD] = FREE_NODE
    total = rnd.choice([0, 1, 2, 5])
    hist = [rnd.choice([0, 1, 2]) for _ in range(5)]
    words[TOTAL] = total
    for j in range(5):
        words[HIST + 4 * j] = hist[j]
    words[RUNNING] = running << 24
    words[STOP_PENDING] = pending
    words[TABLE_PTR] = TABLE
    words[COUNT] = n

    def release(r):
        kids.append(D.kid(LREMOVE, [0x80146160, r['addr']]))
        kids.append(D.kid(LINSERT, [0x80146138, r['addr'], FREE_NODE]))

    if not running:
        return {'args': [], 'words': words, 'kids': kids}
    total += hist[4]
    hist = [0] + hist[:4]
    if pending:
        marked = 0
        i = 0
        while i < n:
            v = voices[i]
            if v['in'] and v['marked'] and not v['stopping']:
                marked += 1
                if marked == int(n / 4):
                    break
                kids.append(D.kid(STOP, [v['handle']]))
            i += 1
        if i == n:
            pending = 0
    for v in voices:
        if v['in'] and v['hold']:
            ret = rnd.choice([0xFFFFFFFF, 0xFFFFFFFF, 0, 1])
            kids.append(D.kid(CHECK, [v['fx']], ret))
            if ret == 0xFFFFFFFF:
                for r in reversed(reqs):
                    if r['key'] == v['addr']:
                        release(r)
                hist[0] += 1
                v['handle'] = 0
                v['in'] = 0
    byaddr = {v['addr']: v for v in voices}
    for r in reversed(reqs):
        v = byaddr.get(r['key'])
        if r['key'] and v is None:
            continue
        done = False
        defer = False
        if v is not None and v['stopping'] and r['kind'] != 2:
            release(r)
            continue
        if v is not None and v['deferred']:
            continue
        kind = r['kind']
        fx = v['fx'] if v else 0
        if kind == 0:
            if total > 0:
                ok = rnd.choice([0, 1])
                kids.append(D.kid(START, [r['key'], ('f', fbits(r['f'][0])), ('f', fbits(r['f'][1]))], ok))
                if ok:
                    total -= 1
                    done = True
                else:
                    defer = True
            else:
                defer = True
        elif kind == 2:
            ok = 1
            if fx == 0xFFFFFFFF:
                v['in'] = 0
                v['handle'] = 0
            else:
                refused = False
                if not v['koff']:
                    kr = rnd.choice([0, 0, 1])
                    kids.append(D.kid(KEYOFF, [fx, fx], kr))
                    refused = kr != 0
                if refused:
                    ok = 0
                else:
                    v['koff'] = 1
                    cr = rnd.choice([0xFFFFFFFF, 0])
                    kids.append(D.kid(CHECK, [fx], cr))
                    if cr != 0xFFFFFFFF:
                        ok = 0
                    else:
                        v['in'] = 0
                        v['handle'] = 0
            if ok:
                hist[0] += 1
                done = True
            else:
                defer = True
        elif kind == 3:
            ok = True
            stages = [(VOL, r['f'][0], lambda f: [fx, u8conv(f * f32(127.0)) & 255, fx]),
                      (PAN, r['f'][1], lambda f: [fx, u8conv(((f + 1.0) * 0.5) * 127.0) & 255]),
                      (SURR, r['f'][2], lambda f: [fx, u8conv(((f + 1.0) * 0.5) * 127.0) & 255]),
                      (DOPP, r['f'][3], lambda f: [fx, u8conv(max(f * 8192.0 - 1.0, 0.0)) & 65535])]
            for addr, f, args in stages:
                if f != -2.0 and fx != 0xFFFFFFFF:
                    rr = rnd.choice([0, 0, 0, 1])
                    kids.append(D.kid(addr, args(f), rr))
                    if rr:
                        ok = False
                        break
            if ok:
                done = True
            else:
                defer = True
        elif kind == 4:
            kids.append(D.kid(MONO, [u8conv(r['f'][0]) & 255]))
            done = True
        else:
            done = True
        if done:
            release(r)
        elif defer:
            r['busy'] += 1
            if v is not None:
                v['deferred'] = 1
            if r['busy'] >= 10 and kind != 0:
                release(r)
    return {'args': [], 'words': words, 'kids': kids}


def seeds(D):
    rnd = random.Random(0x5EED0409)
    out = []
    for n in (1, 2, 3, 4, 5, 8, 16):
        for pending in (0, 1, 1):
            for nreq in (0, 0, 1, 2, 3, 5):
                for rep in range(3):
                    out.append(make(D, rnd, n, nreq, 1, pending))
    for n in (4, 16):
        out.append(make(D, rnd, n, 3, 0, 1))
    return out
