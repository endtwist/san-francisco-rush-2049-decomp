"""Seeds for car_slots_shuffle_load (0x800BB140): the 22 sessions call it with room for every model. A small model of the original (written from its
control flow) turns a random scenario into the entry words and the callee log it expects: the free bytes each heap_free_bytes call answers, whether
the model's resource is already loaded (res_slot_find), human slots (debug bit 3 or kind 1), computer slots (kind 2), the rest, the search for room
(the following models, any following model, nothing fits and an earlier slot's model is reused), the reuse draw below the human count. Entry only;
the reference (the unconverted port) records the result (seed_cases.py); a scenario whose log differs from the reference's run is dropped."""
import random

TEMPLATE = {'addr': 0x800BB140, 'sym': b'game/cars/car_slots_shuffle_load.c', 'ret': 'v', 'sp': 0x8081A000}
SEED = 0x8011735C
GSTATE = 0x801174B4
KINDS = 0x8014A250
KS = 0x808
NHUM = 0x8014A108
SLOTS = 0x80153E88
ARCH = 0x8002E580
MTYPE = 0x80111604
TUNE = 0x80111648
VAR = 0x8011168C
OUT = 0x80142B08
RESET = 0x8039156C
FREE, FIND, REQ, INIT = 0x800BAF98, 0x80097694, 0x80097798, 0x800BB02C


def seeds(D):
    out = []
    rnd = random.Random(20261120)

    def build(force, gstate, kinds, nhum, seed, models, arch, free_seq, find_seq, outs):
        w = {0x8011ED00: 0x00000000}
        b = {}

        def setb(a, v):
            b[a] = v & 0xFF

        def seth(a, v):
            setb(a, v >> 8); setb(a + 1, v)

        def setw(a, v):
            for k in range(4):
                setb(a + k, v >> (24 - 8 * k))
        setw(SEED, seed)
        setw(GSTATE, gstate)
        for i in range(6):
            setb(KINDS + i * KS + 0x7CC, kinds[i])
        seth(NHUM, nhum)
        for i in range(13):
            setb(SLOTS + 8 * i + 1, models[i])
            setw(ARCH + 352 + 4 * i, arch[i])
            setb(MTYPE + i, (i * 7 + 3) & 0x7F)
            setb(TUNE + i, (i * 5 + 1) & 0x7F)
            setb(VAR + i, (i * 3 + 2) & 0x7F)
            seth(OUT + 2 * i, 0x100 + i)
        for a, v in b.items():
            wa = a & ~3
            w[wa] = w.get(wa, 0) | (v << (24 - 8 * (a & 3)))
        kids = []
        if force:
            kids.append(D.kid(RESET, [force]))
            return {'args': [force], 'words': w, 'kids': kids}
        fi = iter(free_seq)
        si = iter(find_seq)
        s = {'seed': seed & 0xFFFFFFFF}
        mod = list(models)
        loaded = [0]
        reqn = [0]

        def rand():
            s['seed'] = (s['seed'] * 1103515245 + 12345) & 0xFFFFFFFF
            return (s['seed'] >> 16) & 32767

        def free():
            v = next(fi)
            kids.append(D.kid(FREE, [0], v))
            return v & 0xFFFFFFFF

        def need(m):
            return (arch[m] + 512) & 0xFFFFFFFF

        def req(m):
            reqn[0] += 1
            kids.append(D.kid(REQ, [m + 88, 1, 0, 0, 0], 0x200 + reqn[0]))

        def init(i, m):
            kids.append(D.kid(INIT, [i, m, 0]))
        try:
            for i in range(13):
                if i < 6 and ((gstate & 8) or kinds[i] == 1):
                    while True:
                        mod[i] = int(rand() * 13.0 / 32768.0)
                        sc = 0
                        while sc < i:
                            if mod[i] == mod[sc]:
                                break
                            sc += 1
                        if sc == i:
                            break
                    avail = free()
                    sc = 0
                    fits = not (avail < need(mod[i]))
                    if not fits:
                        while True:
                            r = next(si)
                            kids.append(D.kid(FIND, [mod[i] + 88, 0xFFFFFFFF], r))
                            if r < 0:
                                avail = free()
                                if avail >= need(mod[i]):
                                    fits = True
                                    break
                            sc += 1
                            mod[i] = (mod[i] + 1) % 13
                            if not sc < 13:
                                break
                        if not fits:
                            sc = 0
                            while True:
                                avail = free()
                                sc += 1
                                if avail >= need(mod[i]):
                                    fits = True
                                    break
                                mod[i] = (mod[i] + 1) % 13
                                if sc == 13:
                                    break
                        if not fits:
                            rng = float(loaded[0])
                            while True:
                                ch = int(rand() * rng / 32768.0)
                                if not (nhum < loaded[0] and mod[ch] >= 13):
                                    break
                            mod[i] = mod[ch]
                            init(i, mod[i])
                            continue
                    req(mod[i])
                    loaded[0] += 1
                    init(i, mod[i])
                    continue
                if i < 6 and kinds[i] == 2:
                    avail = free()
                    if avail < need(mod[i]):
                        mod[i] = 0
                        fit = False
                        while mod[i] < 13:
                            avail = free()
                            if avail >= need(mod[i]):
                                fit = True
                                break
                            mod[i] += 1
                        if not fit:
                            mod[i] = mod[0]
                            init(i, mod[i])
                            continue
                    req(mod[i])
                    loaded[0] += 1
                    init(i, mod[i])
                else:
                    mod[i] = mod[0]
        except StopIteration:
            return None
        return {'args': [force], 'words': w, 'kids': kids}

    def add(sd):
        if sd is not None:
            out.append(sd)

    add(build(1, 0, [1] * 6, 4, 1, [0] * 13, [1000] * 13, [], [], []))
    add(build(7, 8, [0] * 6, 4, 1, [0] * 13, [1000] * 13, [], [], []))
    for n in range(700):
        gs = rnd.choice([0, 8, 0x08000000, 8 | 0x02000000])
        kinds = [rnd.choice([0, 1, 1, 2, 2]) for _ in range(6)]
        nhum = rnd.randint(1, 4)
        models = [rnd.randint(0, 12) for _ in range(13)]
        arch = [rnd.choice([100, 5000, 40000]) for _ in range(13)]
        big = 0x7FFFFFF
        pool = [big, 20000, 600, 100, 0, 6000, 45000, 612, 5512, 40512, 611, 5511, 40511, 613]
        free_seq = [rnd.choice(pool) for _ in range(120)]
        find_seq = [rnd.choice([-1, 5, -1, 7]) for _ in range(60)]
        add(build(0, gs, kinds, nhum, rnd.getrandbits(32), models, arch, free_seq, find_seq, []))
    # the thresholds exactly: free bytes at, below and above the model's need, for every slot kind, constant over the whole run; all models fit / none fits
    for kinds in ([1] * 6, [2] * 6, [1, 2, 1, 2, 0, 1], [0] * 6):
        for gs in (0, 8):
            for v in (0, 1511, 1512, 1513, 100000):
                for fnd in (-1, 5):
                    add(build(0, gs, kinds, rnd.choice([1, 2, 4]), rnd.getrandbits(32), [rnd.randint(0, 12) for _ in range(13)], [1000] * 13, [v] * 200, [fnd] * 100, []))
    # a mixed run: room for the first models only (the following-model search and the reuse draw below the human count)
    for n in range(60):
        kinds = [rnd.choice([1, 1, 2]) for _ in range(6)]
        add(build(0, rnd.choice([0, 8]), kinds, rnd.randint(1, 3), rnd.getrandbits(32), [rnd.randint(0, 12) for _ in range(13)], [1000] * 13,
                  [rnd.choice([1512, 1511, 0, 100000]) for _ in range(200)], [rnd.choice([-1, 5]) for _ in range(100)], []))
    return out
