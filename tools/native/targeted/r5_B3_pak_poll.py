"""Seeds for pak_poll (0x800A377C), the Controller Pak insertion / removal poll. The 22 sessions only ever make the idle call (the pak lock
and the final message send), so every branch here is a seed: a port without controller, pak or with a changed pak (rumble pak, idle,
busy, polling); a newly inserted pak whose set-up fails with status 10 (rumble pak found, motor init failing with the error report
quiet / disabled by the callback / repair requested / ignore requested / neither, repair that succeeds or fails), other set-up
results (0, 2, failure), a poll of the same pak (free blocks refreshed, notes with dirty images found or not, port busy), a pak
found on another port (takeover after a flush, files_active / busy gates), a new pak (16 file entries read, notes made from the free
list), a flush that fails or asks for a new set-up, the lock queue created on first use, the error port gate.

Entry only: arguments, entry words and the callee log the author expects. The log is produced by a small model of the call (written
from the unconverted port); the reference records the real result, and a seed whose log differs from what the reference calls is
dropped by seed_cases.py and reported."""

TEMPLATE = {'addr': 0x800A377C, 'sym': b'game/save/pak_poll.c', 'ret': 'v', 'sp': 0x8081A690}
SP = 0x8081A690
FR = (SP - 0x100) & ~7
PAKS, PADS, LISTS = 0x80144030, 0x80156CF0, 0x80144D60
ACTIVE, EPORT, CBW, SIQ = 0x8011EAE0, 0x8011EAE8, 0x80144008, 0x8011194C
CB = 0x800DE20C
Q, QBUF = 0x801497D0, 0x801527E4
FREE = 0x801460E0
HB, NB = 0x80144C60, 0x80144DC0
SB, IB = 0x80300900, 0x80301000      # a heap handle slot and an image payload
QARG = 0x80035458
PAK_DISABLED = 0x8008A6A4
LOCK, CREATE, SEND, RECV = 0x8008A704, 0x80006A00, 0x800075E0, 0x80007270
MEMCPY, MEMCMP, INIT, MOTOR, REPAIR = 0x80007C68, 0x800A1910, 0x80009C10, 0x8000A194, 0x8000A2F0
FREEBLK, FILESTATE, ERRMAP, FLUSH = 0x8000B240, 0x8000A520, 0x800A1E94, 0x800A21A4
CLOSE, RESET, STRDEC, LINK, LREMOVE = 0x800A3640, 0x800A3724, 0x800A1644, 0x800A2D0C, 0x8009211C


class Sim:
    def __init__(self, D):
        self.D = D
        self.mem = {}
        self.kids = []
        self.init = None
        self.siq = 1
        self.f5 = 0
        self.f6 = 0

    def setb(self, a, v, n=1):
        for i in range(n):
            self.mem[a + i] = (v >> (8 * (n - 1 - i))) & 0xFF

    def getb(self, a, n=1):
        v = 0
        for i in range(n):
            v = (v << 8) | self.mem.get(a + i, 0)
        return v

    def word(self, a):
        return self.getb(a & ~3, 4)

    def put(self, a, v, n=1):
        self.setb(a, v, n)

    def freeze(self):
        self.init = dict(self.mem)

    def entry_words(self):
        out = {}
        for a in self.init:
            wa = a & ~3
            out[wa] = sum(self.init.get(wa + i, 0) << (24 - 8 * i) for i in range(4))
        return {a: v for a, v in out.items() if v}

    def call(self, addr, args, ret=0, sets=()):
        seen = []
        for (a, n, v) in sets:
            self.setb(a, v, n)
            for k in range(n):
                wa = (a + k) & ~3
                if wa not in seen:
                    seen.append(wa)
        self.kids.append(self.D.kid(addr, list(args), ret, [(wa, self.word(wa)) for wa in seen]))

    def copy(self, dst, src, n):
        data = [self.mem.get(src + i, 0) for i in range(n)]
        seen = []
        for i in range(n):
            self.mem[dst + i] = data[i]
            wa = (dst + i) & ~3
            if wa not in seen:
                seen.append(wa)
        return seen

    def kcopy(self, dst, src, n, extra=()):
        seen = self.copy(dst, src, n)
        self.kids.append(self.D.kid(MEMCPY, [dst, src, n] + list(extra), 0, [(wa, self.word(wa)) for wa in seen]))

    def lock_take(self, slot):
        if not self.siq:
            self.siq = 1
            self.put(SIQ, 1)
            self.call(CREATE, [Q, QBUF, 1])
            self.call(SEND, [Q, 0, 0])
        self.call(RECV, [Q, FR + slot, 1])


def pk(port):
    return PAKS + port * 0x304


def seeds(D):
    out = []

    def case(args=(0, 0), setup=None, run=None, siq=1, error_port=-1, active=1):
        s = Sim(D)
        s.siq = siq
        s.put(SIQ, siq)
        s.put(ACTIVE, active)
        s.put(EPORT, error_port & 0xFF)
        s.put(CBW, CB, 4)
        if setup:
            setup(s)
        s.freeze()
        s.kids = []
        if active:
            s.call(LOCK, [], 0)
            run(s)
            s.call(SEND, [Q, 0, 0])
        out.append({'args': list(args), 'words': s.entry_words(), 'kids': s.kids})

    def port_set(s, port, connected=1, **f):
        s.put(PADS + port * 16, connected)
        names = dict(enabled=1, inserted=2, changed=3, poll_pending=4, retained_5=5, rumble=6, busy=7, result=8, retained_9=9, files_active=10,
                     active=11)
        for k, v in f.items():
            s.put(pk(port) + names[k], v)

    def lost(s, port):
        p = pk(port)
        s.put(p + 3, 0)
        if s.getb(p + 1):
            s.put(p + 1, 0)
            s.put(p + 9, 0)
            s.put(p + 116, 0, 4)
            if s.getb(p + 6):
                s.put(p + 6, 0)
                s.put(p + 128, 0, 2)
                s.put(p + 126, 0)
                s.put(p + 125, 0)
                s.put(p + 124, 0)
                return
            if not s.getb(p + 10) and not s.getb(p + 11) and not s.getb(p + 7):
                s.call(CLOSE, [port])
                s.call(RESET, [port])
            s.put(p + 5, 0)
        elif s.getb(p + 4) and not s.getb(p + 10) and not s.getb(p + 11) and not s.getb(p + 7):
            s.call(CLOSE, [port])
            s.call(RESET, [port])

    def idle_ports(s, ports):
        for port in ports:
            lost(s, port)

    # --- lost pak: every port state
    def lost_case(**kw):
        def setup(s):
            for port in range(4):
                if port == 1:
                    port_set(s, 1, **kw)
                else:
                    port_set(s, port, connected=0)

        def run(s):
            for port in range(4):
                if port == 1 and kw.get('connected', 1) and kw.get('inserted', 0) and not kw.get('changed', 0):
                    continue
                lost(s, port)

        case(setup=setup, run=run)

    lost_case(connected=0)                                   # no controller, nothing else
    lost_case(connected=0, enabled=1, inserted=1)
    lost_case(connected=0, enabled=1, inserted=1, rumble=1)
    lost_case(connected=0, enabled=1, inserted=1, busy=1)
    lost_case(connected=0, enabled=1, inserted=1, files_active=1)
    lost_case(connected=0, enabled=1, inserted=1, active=1)
    lost_case(connected=1, inserted=0, enabled=1)
    lost_case(connected=1, inserted=1, changed=1, enabled=1)
    lost_case(connected=1, inserted=1, changed=1, enabled=1, retained_5=1, retained_9=1)
    lost_case(connected=1, inserted=0, poll_pending=1)
    lost_case(connected=1, inserted=0, poll_pending=1, busy=1)
    lost_case(connected=1, inserted=0, poll_pending=1, files_active=1)
    lost_case(connected=1, inserted=0, poll_pending=1, active=1)
    lost_case(connected=1, inserted=1, changed=1, poll_pending=1)
    lost_case(connected=1, inserted=1, enabled=1)             # enabled and fine: nothing happens

    # --- an inserted pak
    ID_A = 0x11223344
    ID_B = 0x55667788

    def set_id(s, base, ident):
        for i in range(8):
            s.put(base + 4 * i, (ident + i * 0x01010101) & 0xFFFFFFFF, 4)

    def new_pak(port, quiet=0, siq=1, error_port=-1, others=(), **kw):
        """one inserted pak on `port`; others: {port: state} of other ports with a pak that is set up (connected, inserted, enabled);
        kw: the script of the callees"""
        others = dict(others)

        def setup(s):
            for q in range(4):
                if q == port:
                    port_set(s, q, inserted=1, **kw.get('state', {}))
                elif q in others:
                    st = dict(enabled=1, poll_pending=1)
                    st.update(others[q])
                    port_set(s, q, inserted=1, **st)
                else:
                    port_set(s, q, connected=0)
            for fn in kw.get('setup', []):
                fn(s, port)

        def run(s):
            for q in range(4):
                if error_port >= 0 and q != error_port:
                    continue
                p = pk(q)
                if not s.getb(PADS + q * 16) or not s.getb(p + 2) or s.getb(p + 3):
                    lost(s, q)
                elif s.getb(p + 1) == 0:
                    assert q == port, 'a second new pak is not scripted'
                    poll_new(s, port, quiet, kw)

        case(args=(0, quiet), setup=setup, run=run, siq=siq, error_port=error_port)

    def poll_new(s, port, quiet, kw):
        p = pk(port)
        sc = {k: list(v) if isinstance(v, list) else v for k, v in kw.items() if k not in ('state', 'setup')}
        pfs = FR + 8

        def pop(name):
            v = sc[name]
            return v[0] if len(v) == 1 and name in ('cb', 'flush', 'cmp_self', 'cmp_other', 'repair') else v.pop(0)

        def init_call():
            ret, q, ident = pop('init')
            s.call(INIT, [QARG, pfs, port], ret, [(FR + 12, 4, q)] + [(FR + 20 + 4 * i, 4, (ident + i * 0x01010101) & 0xFFFFFFFF) for i in range(8)])
            return ret, q

        def errmap(x):
            ret = pop('errmap')
            s.call(ERRMAP, [x], ret)
            return ret

        def report(code, last):
            f5, f6, en = pop('cb')
            s.put(EPORT, port)
            s.call(CB, [port, code, 0, 0, FR + 5, FR + 6, last], 0, [(FR + 4, 4, (f5 << 16) | (f6 << 8))])
            s.f5, s.f6 = f5, f6
            if en is not None:
                s.put(p + 1, en)

        s.put(p + 1, 1)
        s.kcopy(pfs, p + 12, 104, [port * 16])
        other_port = -1
        same = False
        while True:
            s.put(FR + 12, 0, 4)
            res, q = init_call()
            if q == 0:
                res = 1
            st = errmap(res)
            s.put(p + 116, st, 4)
            reinit = False
            if st == 10:
                m = pop('motor')
                s.call(MOTOR, [QARG, pfs, port], m)
                if m == 0:
                    if s.getb(p + 6) == 0:
                        s.put(p + 6, 1)
                    return
                if quiet:
                    s.put(p + 1, 0)
                    return
                s.call(SEND, [Q, 0, 0])
                while True:
                    report(10, PAK_DISABLED)
                    s.put(EPORT, 0xFF)
                    if s.getb(p + 1) == 0:
                        s.lock_take(0x70)
                        return
                    if s.f6:
                        s.lock_take(0x74)
                        res, q = init_call()
                        if res == 0:
                            break
                        rr = pop('repair')
                        s.call(REPAIR, [pfs], rr)
                        s.call(SEND, [Q, 0, 0])
                        if rr == 0:
                            report(13, 0)
                            reinit = True
                            break
                        report(12, 0)
                        s.put(EPORT, 0xFF)
                        continue
                    if s.f5:
                        s.lock_take(0x78)
                        s.put(p + 5, 1)
                        s.put(p + 9, 0)
                        return
                    report(11, 0)
                    reinit = True
                    break
                if reinit:
                    s.put(EPORT, 0xFF)
                    s.lock_take(0x7C)
                    continue
            s.put(p + 6, 0)
            s.put(p + 128, 0, 2)
            s.put(p + 126, 0)
            s.put(p + 125, 0)
            s.put(p + 124, 0)
            if res == 2:
                s.put(p + 116, 0, 4)
            elif res != 0:
                s.put(p + 5, 1)
                s.put(p + 9, 0)
                return
            if s.getb(p + 4) == 0:
                s.put(p + 4, 1)
            else:
                c = pop('cmp_self')
                s.call(MEMCMP, [p + 24, FR + 20, 32], c)
                if c == 0:
                    s.kcopy(p + 12, pfs, 104)
                    s.call(FREEBLK, [p + 12, p + 120], 0, [(p + 120, 4, 77)])
                    s.put(p + 9, 1)
                    if s.getb(p + 7):
                        return
                    h = s.word(LISTS + port * 16 + 8)
                    while h:
                        note = s.word(h)
                        img = s.word(note + 72)
                        pt, fl = s.getb(note + 16), s.getb(note + 17)
                        dirty = False
                        if img:
                            cnt = s.getb(pk(pt) + fl * 40 + 136, 2)
                            base = s.word(img) + s.word(note + 64)
                            dirty = any(s.getb(base + i) for i in range(cnt))
                        if dirty:
                            s.put(p + fl * 40 + 133, 1)
                            s.put(p + 11, 1)
                        h = s.word(note)
                    same = True
            if not same:
                for i in range(4):
                    if i == port or s.getb(pk(i) + 4) == 0:
                        continue
                    c = pop('cmp_other')
                    s.call(MEMCMP, [FR + 20, pk(i) + 24, 32], c)
                    if c == 0:
                        other_port = i
                        break
                if other_port < 0 and s.getb(p + 7):
                    return
                if s.getb(p + 10):
                    return
            s.call(SEND, [Q, 0, 0])
            fr, rb = pop('flush')
            s.call(FLUSH, [port, 0], fr, [(p + 8, 1, rb)])
            if fr == 0:
                s.lock_take(0x80)
                return
            s.lock_take(0x84)
            if s.getb(p + 8) != 0 and not same:
                other_port = -1
                continue
            if same:
                return
            s.call(CLOSE, [port])
            if other_port >= 0:
                take_over(s, port, other_port)
            else:
                read_files(s, port, sc)
            return

    def take_over(s, port, frm):
        p, o = pk(port), pk(frm)
        s.kcopy(p + 12, FR + 8, 104)
        s.call(FREEBLK, [p + 12, p + 120], 0, [(p + 120, 4, 55)])
        s.put(p + 9, 1)
        s.kcopy(LISTS + port * 16, LISTS + frm * 16, 16)
        for off in (8, 12, 4):
            s.put(LISTS + frm * 16 + off, 0, 4)
        h = s.word(LISTS + port * 16 + 8)
        while h:
            note = s.word(h)
            s.put(note + 16, port)
            h = s.word(note)
        s.kcopy(p + 132, o + 132, 640)
        s.put(o + 4, 0)
        s.put(o + 9, 0)
        if s.getb(o + 1) and not s.getb(o + 5):
            s.put(o + 3, 1)

    def read_files(s, port, sc):
        p = pk(port)
        s.put(p + 9, 1)
        s.put(p + 10, 0)
        s.put(p + 11, 0)
        s.kcopy(p + 12, FR + 8, 104)
        s.call(FREEBLK, [p + 12, p + 120], 0, [(p + 120, 4, 33)])
        sizes = sc['files']
        for i in range(16):
            ent = p + 140 + 40 * i
            size = sizes[i] if i < len(sizes) else 0
            e = 0 if size else 5
            s.call(FILESTATE, [p + 12, i, ent], e, [(ent, 4, size)] if size else [])
            if e:
                s.put(ent, 0, 4)
            s.put(p + 40 * i + 132, 0)
            s.put(p + 40 * i + 133, 0)
            s.put(p + 40 * i + 134, 0)
            sz = s.getb(ent, 4)
            if sz >= 1 << 31:
                sz -= 1 << 32
            s.put(p + 40 * i + 136, ((((sz + 31) & 0xFFFFFFFF) >> 5) + 7) >> 3, 2)
            em = 0 if e == 0 else 5
            s.call(ERRMAP, [e], em)
            s.put(p + 116, em, 4)
            if sz != 0:
                h = s.word(FREE + 8)
                note = s.word(h)
                nxt = s.word(note)
                s.call(LREMOVE, [FREE, h], 0, [(FREE + 8, 4, nxt)])
                s.put(note + 8, 0, 4)
                s.put(note + 12, 0, 4)
                s.put(note + 16, port)
                s.put(note + 17, i)
                s.put(note + 68, ((sz + 255) & 0xFFFFFFFF) >> 8, 4)
                s.put(note + 64, sz, 4)
                s.call(STRDEC, [note + 18, ent + 14, 16], 0, [(note + 18, 4, 0x41424300)])
                s.call(STRDEC, [note + 53, ent + 10, 4], 0, [(note + 53, 4, sc['ext'][i % len(sc['ext'])])])
                if s.getb(note + 53):
                    s.put(note + 54, 0)
                s.put(note + 72, 0, 4)
                s.call(LINK, [0, h], 0)

    # free list of note handles: handle k at HB + 4k, note at NB + 76k, chained through note +0
    def free_list(s, port):
        s.put(FREE + 8, HB, 4)
        for k in range(64):
            s.put(HB + 4 * k, NB + 76 * k, 4)
            s.put(NB + 76 * k, HB + 4 * (k + 1) if k < 63 else 0, 4)

    def with_list(s, port, count=2, dirty_files=(), bitmaps=None, image=True, start=40, beyond=()):
        """note handles of `port`'s list at the top of the pool (index start..): files 0.. with images; the dirty byte of file f is set when f in dirty_files"""
        s.put(LISTS + port * 16 + 8, HB + 4 * start, 4)
        for k in range(count):
            h = HB + 4 * (start + k)
            note = NB + 76 * (start + k)
            s.put(h, note, 4)
            s.put(note, HB + 4 * (start + k + 1) if k + 1 < count else 0, 4)
            s.put(note + 16, port)
            s.put(note + 17, k)
            s.put(note + 64, 0x40, 4)
            bm = (bitmaps or [4] * count)[k]
            s.put(pk(port) + 40 * k + 136, bm, 2)
            if image:
                slot = SB + 16 * k
                img = IB + 0x400 * k
                s.put(note + 72, slot, 4)
                s.put(slot, img, 4)
                if k in dirty_files:
                    s.put(img + 0x40 + (bm - 1), 1)
                if k in beyond:
                    s.put(img + 0x40 + bm, 1)       # the byte after the bitmap is not looked at


    ID1 = 0x01000000
    ID2 = 0x02000000
    Q1 = 0x80035458
    FILES = [0x100, 0, 0x2000, 0x20, 0x1FF, 0, 0x4000, 0x801, 0, 0, 0x10, 0x300, 0, 0x7FF, 0, 0x40]
    EXT = [0x41000000, 0, 0x42430000, 0x58595A00]
    FL = lambda s, port: free_list(s, port)
    base = dict(files=FILES, ext=EXT, setup=[FL])

    # status 10 (no memory pak)
    new_pak(0, init=[(1, Q1, ID1)], errmap=[10], motor=[0])
    new_pak(2, init=[(1, 0, ID1)], errmap=[10], motor=[0], state={'rumble': 1})
    new_pak(1, quiet=1, init=[(1, 0, ID1)], errmap=[10], motor=[5])
    new_pak(3, init=[(1, 0, ID1)], errmap=[10], motor=[5], cb=[(0, 0, 0)])
    new_pak(3, siq=0, init=[(1, 0, ID1)], errmap=[10], motor=[5], cb=[(0, 0, 0)])
    new_pak(0, init=[(1, 0, ID1)], errmap=[10], motor=[5], cb=[(1, 0, None)])
    new_pak(0, siq=0, init=[(1, 0, ID1)], errmap=[10], motor=[5], cb=[(1, 0, None)])
    new_pak(1, init=[(1, 0, ID1), (0, Q1, ID1)], errmap=[10, 0], motor=[5], cb=[(0, 0, None)], flush=[(1, 0)], **base)
    new_pak(2, siq=0, init=[(1, 0, ID1), (0, Q1, ID1)], errmap=[10, 0], motor=[5], cb=[(0, 0, None)], flush=[(1, 0)], **base)
    new_pak(3, init=[(1, 0, ID1), (0, Q1, ID1)], errmap=[10, 0], motor=[5], cb=[(0, 1, None)], flush=[(1, 0)], **base)
    new_pak(0, siq=0, init=[(1, 0, ID1), (0, Q1, ID1)], errmap=[10, 0], motor=[5], cb=[(0, 1, None)], flush=[(1, 0)], **base)
    new_pak(1, init=[(1, 0, ID1), (3, Q1, ID1), (0, Q1, ID2)], errmap=[10, 0], motor=[5], cb=[(0, 1, None), (0, 0, None)], repair=[0],
            flush=[(1, 0)], **base)
    new_pak(2, init=[(1, 0, ID1), (3, Q1, ID1), (0, Q1, ID2)], errmap=[10, 0], motor=[5], cb=[(0, 1, None), (0, 0, None)], repair=[7],
            flush=[(1, 0)], **base)
    new_pak(2, init=[(1, 0, ID1), (3, Q1, ID1), (0, Q1, ID2)], errmap=[10, 0], motor=[5], cb=[(0, 1, None), (0, 0, None), (0, 0, None), (0, 0, None)],
            repair=[7], flush=[(1, 0)], **base)
    new_pak(3, init=[(1, 0, ID1), (3, Q1, ID1), (0, Q1, ID2)], errmap=[10, 0], motor=[5], cb=[(0, 1, None), (0, 0, None), (0, 0, None), (0, 0, None)],
            repair=[7], flush=[(1, 0)], **base)
    # init results other than status 10
    new_pak(0, init=[(3, Q1, ID1)], errmap=[7])
    new_pak(1, init=[(2, Q1, ID1)], errmap=[0], flush=[(1, 0)], **base)
    new_pak(2, init=[(0, Q1, ID1)], errmap=[0], flush=[(1, 0)], **base)
    new_pak(3, init=[(0, Q1, ID1)], errmap=[0], flush=[(1, 0)], siq=0, **base)
    # a pak seen before whose id differs, no other port holds it
    new_pak(1, state={'poll_pending': 1}, init=[(0, Q1, ID1)], errmap=[0], cmp_self=[1], flush=[(1, 0)], **base)
    new_pak(2, state={'poll_pending': 1, 'busy': 1}, init=[(0, Q1, ID1)], errmap=[0], cmp_self=[1], **base)
    new_pak(2, state={'poll_pending': 1, 'files_active': 1}, init=[(0, Q1, ID1)], errmap=[0], cmp_self=[1], **base)
    new_pak(0, state={'poll_pending': 1}, init=[(0, Q1, ID1)], errmap=[0], cmp_self=[1], flush=[(0, 0)], **base)
    new_pak(0, siq=0, state={'poll_pending': 1}, init=[(0, Q1, ID1)], errmap=[0], cmp_self=[1], flush=[(0, 0)], **base)
    # a restart after a flush that wrote: the second round settles
    new_pak(1, state={'poll_pending': 1}, init=[(0, Q1, ID1), (0, Q1, ID1)], errmap=[0, 0], cmp_self=[1, 1], flush=[(1, 1), (1, 0)], **base)
    # the same pak as last time
    def lst(**kw):
        return base['setup'] + [lambda s, port: with_list(s, port, **kw)]
    same = dict(state={'poll_pending': 1}, init=[(0, Q1, ID1)], errmap=[0], cmp_self=[0], files=FILES, ext=EXT)
    new_pak(1, flush=[(1, 0)], setup=lst(count=3, dirty_files=(1,)), **same)
    new_pak(1, flush=[(1, 1)], setup=lst(count=3, dirty_files=(0, 2)), **same)
    new_pak(2, flush=[(1, 0)], setup=lst(count=2), **same)
    new_pak(2, flush=[(1, 0)], setup=lst(count=2, image=False), **same)
    new_pak(2, flush=[(0, 0)], setup=lst(count=2, dirty_files=(1,)), **same)
    new_pak(3, flush=[(0, 0)], siq=0, setup=lst(count=2, dirty_files=(1,)), **same)
    new_pak(0, flush=[(1, 0)], setup=lst(count=1, bitmaps=[0], dirty_files=(0,)), **same)
    new_pak(0, flush=[(1, 0)], setup=lst(count=2, bitmaps=[1, 8], dirty_files=(1,)), **same)
    new_pak(0, flush=[(1, 0)], setup=lst(count=2, bitmaps=[2, 3], beyond=(0, 1)), **same)
    s2 = dict(same)
    s2['state'] = {'poll_pending': 1, 'busy': 1}
    new_pak(1, flush=[(1, 0)], setup=lst(count=2), **s2)
    s3 = dict(same)
    s3['state'] = {'poll_pending': 1, 'files_active': 1}
    new_pak(1, flush=[(1, 0)], setup=lst(count=2, dirty_files=(0,)), **s3)
    # the same pak on another port
    oth = dict(state={'poll_pending': 1}, init=[(0, Q1, ID1)], errmap=[0], cmp_self=[1], files=FILES, ext=EXT)

    def otherlist(oq, **kw):
        return base['setup'] + [lambda s, port: with_list(s, oq, **kw)]
    new_pak(1, others={2: {}}, cmp_other=[0], flush=[(1, 0)], setup=otherlist(2, count=3, start=50), **oth)
    new_pak(1, others={0: {}}, cmp_other=[0], flush=[(1, 0)], setup=otherlist(0, count=2, start=50), **oth)
    new_pak(2, others={0: {'retained_5': 1}, 3: {}}, cmp_other=[0], flush=[(1, 0)], setup=otherlist(0, count=1, start=50), **oth)
    new_pak(0, others={1: {'retained_5': 1}, 3: {}}, cmp_other=[1, 0], flush=[(1, 0)], setup=otherlist(3, count=2, start=50), **oth)
    new_pak(0, others={1: {}, 3: {}}, cmp_other=[1, 0], siq=0, flush=[(1, 0)], setup=otherlist(3, count=2, start=50), **oth)
    new_pak(1, others={2: {}}, cmp_other=[0], flush=[(0, 0)], setup=otherlist(2, count=1, start=50), **oth)
    ob = dict(oth)
    ob['state'] = {'poll_pending': 1, 'busy': 1}
    new_pak(1, others={2: {}}, cmp_other=[0], flush=[(1, 0)], setup=otherlist(2, count=1, start=50), **ob)
    new_pak(1, others={2: {}}, cmp_other=[1], **ob)
    of = dict(oth)
    of['state'] = {'poll_pending': 1, 'files_active': 1}
    new_pak(1, others={2: {}}, cmp_other=[0], setup=otherlist(2, count=1, start=50), **of)
    # error port gate, inactive
    new_pak(0, error_port=0, init=[(0, Q1, ID1)], errmap=[0], flush=[(1, 0)], **base)
    new_pak(2, error_port=2, init=[(0, Q1, ID1)], errmap=[0], flush=[(1, 0)], **base)
    new_pak(3, error_port=1, init=[], errmap=[])
    case(args=(0, 0), active=0, setup=lambda s: [port_set(s, q) for q in range(4)], run=None)
    return out
