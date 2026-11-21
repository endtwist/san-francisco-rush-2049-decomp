"""Seeds for playgame_state_change (0x800CA3B4). The 22 sessions call it 220 times but take a state change only once (state 0x4000000, which only sets the fog), so
every branch of the state dispatch, the private copies of display_enable, game_load_overlay, overlay_b_load, res_slot_find, res_request, text_font_set and
text_font_tables_refresh, and the ghost-list and pak-note loops are targeted here. Entry only (seed_cases.py): the words the call reads and the callee log, which this
file derives by walking the same path as the C (a small model of the call sequence; a seed whose log differs from the reference's is dropped by the harness and
seed_cases.py says how many were kept). Nothing in a seed is an expectation: the reference records the result.
No font of a seed has kerning data: the kerning row addresses a refresh writes into the glyph records are words of a heap block that the model has no member for,
so the export could not show them (the glyph record words are not state); that branch is the one of text_font_tables_refresh."""
import struct

TEMPLATE = {'addr': 0x800CA3B4, 'sym': b'', 'ret': 'v'}

GSTATE, NEXT, LATCH, DISPLAY, FLAGA, FLAGB = 0x801174B4, 0x801174B8, 0x801174BC, 0x801174C0, 0x8011ED00, 0x8011ED04
PAK, NOHUD, NUMH, GMODE = 0x80156994, 0x80114650, 0x8014A108, 0x8014A110
OPT_MUSIC, OPT_SFX, OPT_SONG = 0x80146114, 0x80146114, 0x80146114      # bytes +12, +13, +14 of options (+12 is the first byte of the word at 0x80146114)
VOL = {4: 0x80123FB4, 5: 0x80123FB8, 6: 0x80123FBC}
ROMA, ROMB = 0x8002B020, 0x8002B024
FOG = 0x80114690
PLAYERS, DEFAULT_CAR, PROFILES = 0x8014A118, 0x80146150, 0x801391F8
GHEAD = 0x8012E6E0
SLOT_TABLE, SIZES, TEX_FIRST = 0x80156D38, 0x8002E580, 0x80151AE8
TEXT_FONT, TEXT_BANK, UNK_TEXTFLAGS = 0x80149DA0, 0x801497F0, 0x80114740
CMD = 0x80142E50           # the command slot snd_cmd_alloc hands out (a slot of 0x80142DD8, 24 bytes each)
FOGMASK = 2080636926

PREPROC, RACE_SLOTS_RESET, VOICE_START, VOICE_BUFFERS_FREE, INIT_STATE, VI_TICK, FRAME, RECORDS_RESET = 0x800CA300, 0x800A5BB8, 0x800C8B8C, 0x800C885C, 0x800C9BE0, 0x800014F0, 0x800C9AE0, 0x800C9480
PLAYER_CLEAN, SND_ALLOC, RECV, SEND, FRONT_RES, PSTATE, PMODE, PAK_ACTIVE = 0x800C90E0, 0x80091B00, 0x80007270, 0x800075E0, 0x800C937C, 0x800C9158, 0x800C84C0, 0x800A3424
SYNC_ENTRY, NOTE_RELEASE, SCENE_CLEAN, HEAP_ALLOC_AT, USE_ADJUST, INFLATE, BZERO, HEAP_FREE = 0x800C9194, 0x800C7308, 0x800C70BC, 0x800A0FDC, 0x800962D4, 0x800026C0, 0x80008590, 0x80095FD8
VIS_UPDATE, FONT_SIZE, SPACING, ACTIVATE, MIRROR, TYPE_INIT, RES_LOAD = 0x800B55FC, 0x800B42F0, 0x800B41C0, 0x8009638C, 0x800965BC, 0x800972C4, 0x80097164
HEAP_ALLOC, HANDLE_ALLOC, BLOCK_SIZE, NOTE_SCAN, FOG_SET, POOLS_INIT = 0x80097470, 0x800974EC, 0x8009731C, 0x800C813C, 0x800A7480, 0x800C84FC
OVL_BASE, OVL_END = 0x8038A400, 0x803BB380
KF = 102


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


class Seed:
    def __init__(self, D):
        self.D = D
        self.w = {}
        self.kids = []

    # --- words (big-endian fields of the image, as the words the reference reads) ---
    def setw(self, a, v):
        self.w[a & ~3] = v & 0xFFFFFFFF

    def getw(self, a):
        return self.w.get(a & ~3, 0)

    def setb(self, a, v):
        sh = (3 - (a & 3)) * 8
        self.w[a & ~3] = (self.getw(a) & ~(0xFF << sh) & 0xFFFFFFFF) | ((v & 0xFF) << sh)

    def getb(self, a):
        return (self.getw(a) >> ((3 - (a & 3)) * 8)) & 0xFF

    def seth(self, a, v):
        sh = (2 - (a & 2)) * 8
        self.w[a & ~3] = (self.getw(a) & ~(0xFFFF << sh) & 0xFFFFFFFF) | ((v & 0xFFFF) << sh)

    # --- the callee log ---
    def kid(self, addr, args=(), ret=0):
        self.kids.append(self.D.kid(addr, list(args), ret))

    def kidf(self, addr, args):
        k = self.D.kid(addr, [], 0)
        k['args'] = [((KF, fb(v)) if t == 'f' else (self.D.KIND_I, v & 0xFFFFFFFF)) for t, v in args]
        self.kids.append(k)


def sget(sd, name):
    return sd.cfg[name]


def build(D, cfg):
    s = Seed(D)
    s.cfg = cfg
    nxt, cur = cfg['next'], cfg['cur']
    s.setw(GSTATE, cur)
    s.setw(NEXT, nxt)
    s.setw(LATCH, cfg.get('latch', 0))
    s.setw(DISPLAY, cfg.get('display', 0))
    s.setb(FLAGA, cfg.get('flaga', 0))
    s.setb(FLAGB, cfg.get('flagb', 0))
    s.setb(PAK, cfg.get('pak', 0))
    s.setb(NOHUD, cfg.get('nohud', 0))
    nh = cfg.get('humans', 1)
    s.seth(NUMH, nh)
    s.setw(GMODE, cfg.get('gmode', 0))
    s.setb(OPT_MUSIC, cfg.get('music', 7))
    s.setb(OPT_SFX + 1, cfg.get('sfx', 8))
    s.setb(OPT_SONG + 2, cfg.get('song', 3))
    for k in VOL:
        s.setw(VOL[k], fb(cfg.get('vol%d' % k, 0.5)))
    s.setw(ROMA, 0x00BE1000)
    s.setw(ROMB, 0x00BE2000)
    s.setw(FOG, 0x00102030)
    s.setw(UNK_TEXTFLAGS, 0x00112233)
    # the players' pak notes: players[i].handle -> default_car[i] -> profile slot (note at +8)
    for i in range(4):
        h = cfg.get('handles', [None] * 4)[i] if i < len(cfg.get('handles', [])) else None
        if h is None:
            s.setw(PLAYERS + 76 * i + 72, 0)
        else:
            s.setw(PLAYERS + 76 * i + 72, DEFAULT_CAR + 4 * i)
            s.setw(DEFAULT_CAR + 4 * i, PROFILES + 48 * i)
            s.setw(PROFILES + 48 * i + 8, h)
    # the ghost list: node -> object, the object's first word is the next node
    n = cfg.get('ghosts', 0)
    s.setw(GHEAD, 0x80300000 if n else 0)
    for k in range(n):
        s.setw(0x80300000 + 0x40 * k, 0x80300800 + 0x40 * k)
        s.setw(0x80300800 + 0x40 * k, 0x80300000 + 0x40 * (k + 1) if k + 1 < n else 0)
    # the resource slot table and the size table
    slots = [dict(p0C=0, type=0, sub=0, l3=0) for _ in range(64)]
    for i, sl in enumerate(cfg.get('slots', [])):
        slots[i] = dict(sl)
    s.slots = slots
    for i in range(64):
        a = SLOT_TABLE + 20 * i
        sl = slots[i]
        s.setb(a + 3, sl['l3'])
        s.setb(a + 5, sl['sub'])
        s.setb(a + 6, sl['type'])
        s.setw(a + 12, sl['p0C'])
    for kind in (22, 27, 28, 29, 38, 43, 44, 45, 55, 56, 57, 60):
        s.setw(SIZES + 4 * kind, 0x100 + 7 * kind)
    # text font state
    s.setb(TEXT_FONT, cfg.get('font0', 0xFF))
    s.setw(TEXT_BANK, cfg.get('bank0', 0))
    for k in range(8):
        s.setw(0x80500000 + 0x1000 * k, BANK + 0x1000 * (5, 6, 7)[k % 3])     # the data word of a slot made by a request
    for b, spec in cfg.get('banks', {}).items():
        s.setb(b + 1, spec['mode'])
        s.setb(b + 4, spec['gap'])
        s.setb(b + 8, spec['cgap'])
        s.setb(b + 10, spec['kern'])
        s.setb(b + 11, spec['b11'])
        s.setb(b + 12, len(spec['codes']))
        for k, c in enumerate(spec['codes']):
            s.setb(b + 16 + 12 * k + 4, c)
    for p0c, bank in cfg.get('slotdata', {}).items():
        s.setw(p0c, bank)
    for i in range(4):
        s.setw(TEX_FIRST + 8 * i, 0x80600000 + 0x1000 * i)
    # the three words the sound command slot writes
    for off in (0, 4, 8, 12):
        s.setw(CMD + off, 0)
    s.textfont = cfg.get('font0', 0xFF)
    run(s)
    return {'args': [], 'words': s.w, 'kids': s.kids}


# ---- the path, as the C takes it -------------------------------------------------------------------------------------------------------------------------
def load_overlay(s, dst, dst_end, cs, ce, flag, rom):
    if s.getb(flag) == 0:
        s.kid(HEAP_ALLOC_AT, [dst, dst_end - dst], dst)
        s.kid(USE_ADJUST, [dst, 0])
        s.kid(INFLATE, [s.getw(rom), dst, 1])
        s.kid(BZERO, [cs, ce - cs])


def release(s):
    s.kid(RECV, [0x80152770, 0, 1])
    s.kid(HEAP_FREE, [OVL_BASE, 0])
    s.kid(SEND, [0x80152770, 0, 0])


def display_enable(s, on):
    enabled = s.getw(DISPLAY)
    if on:
        if enabled == 0:
            if s.getb(FLAGB):
                release(s)
            load_overlay(s, OVL_BASE, OVL_END, 0x803B9A50, 0x803BAE20, FLAGA, ROMA)
            s.enabled_now = 1
    elif enabled:
        if s.getb(FLAGA):
            release(s)
        s.enabled_now = 0


def overlay_b(s):
    load_overlay(s, OVL_BASE, OVL_END, 0x80394F70, 0x8039B440, FLAGB, ROMB)


def voice_full(s):
    s.kidf(VOICE_START, [('i', 32), ('i', 16), ('i', 16), ('i', 5), ('i', 64), ('f', 1.0), ('f', 200.0), ('i', 0)])
    s.kid(VOICE_BUFFERS_FREE)


def queue(s, kind_vol):
    s.kid(RECV, [0x80142728, 0, 1])
    s.kid(SND_ALLOC, [], CMD)
    s.kid(SEND, [0x80142728, 0, 0])
    s.kid(SEND, [0x801427A8, CMD, 0])


def find(s, kind, sub):
    for i, sl in enumerate(s.slots):
        if sl['p0C'] != 0 and kind == sl['type'] and (sub < 0 or sub == sl['sub']):
            return i
    return -1


def res_request(s, kind, flag, buf):
    f = find(s, kind, flag)
    if f >= 0:
        if s.slots[f]['l3']:
            s.kid(MIRROR, [f])
        return f
    slot = f
    for i, sl in enumerate(s.slots):
        if sl['p0C'] == 0:
            size = (s.getw(SIZES + 4 * kind) + 31) & ~31
            h = 0x80500000 + 0x1000 * i
            if flag:
                s.kid(HANDLE_ALLOC, [buf, size], h)
            else:
                s.kid(HEAP_ALLOC, [buf, size], h)
            s.kid(BLOCK_SIZE, [h], 0x2000)
            s.kid(TYPE_INIT, [i])
            s.slots[i] = dict(p0C=h, type=kind, sub=flag, l3=0)
            slot = i
            break
    s.kid(RES_LOAD, [slot])
    return slot


def text_font_set(s, sel):
    old = s.textfont
    s.textfont = sel & 0xFF
    if sel != -1:
        fs = find(s, sel + 38, -1)
        if fs < 0:
            fs = res_request(s, sel + 38, 1, 0)
            s.kid(ACTIVATE, [fs])
        ts = find(s, sel + 22, -1)
        if ts < 0:
            ts = res_request(s, sel + 22, 0, s.getw(UNK_TEXTFLAGS))
            s.kid(ACTIVATE, [ts])
    if sel == 0:
        s.kid(SPACING, [1])


def state_all(s, nh):
    i = 0
    if nh > 0:
        while True:
            s.kid(PSTATE, [i, 1])
            s.kid(PMODE, [i, 1])
            i += 1
            if not i < nh:
                break
    if i < 4:
        while True:
            s.kid(PSTATE, [i, 0])
            i += 1
            if not i < 4:
                break


def run(s):
    cfg = s.cfg
    st = cfg['next']
    nh = cfg.get('humans', 1)
    pak = cfg.get('pak', 0)
    latch = cfg.get('latch', 0)
    s.kid(PREPROC)
    if st & 1:
        s.kid(RACE_SLOTS_RESET)
        if not pak:
            voice_full(s)
        display_enable(s, 1)
        s.kid(INIT_STATE)
        s.kidf(VI_TICK, [('f', 30.0)])
        for _ in range(3):
            s.kid(FRAME)
        s.kid(RECORDS_RESET)
    elif st & 2:
        s.kid(PLAYER_CLEAN)
        s.kid(RACE_SLOTS_RESET)
        if not pak:
            voice_full(s)
        queue(s, 4)
        display_enable(s, 1)
        s.kid(FRONT_RES)
        s.kid(PSTATE, [0xFFFFFFFF, 0])
        s.kid(PSTATE, [0, 1])
        s.kid(PMODE, [0xFFFFFFFF, 1])
    elif not (st & 1073741824):
        if st & 4:
            s.kid(PLAYER_CLEAN)
            s.kid(RACE_SLOTS_RESET)
            if not pak:
                voice_full(s)
            queue(s, 5)
            display_enable(s, 1)
            s.kid(FRONT_RES)
            if not (latch & 8183744):
                for i in range(nh):
                    h = cfg.get('handles', [None] * 4)[i] if i < len(cfg.get('handles', [])) else None
                    if h is not None:
                        s.kid(PAK_ACTIVE, [h, 0, i])
            s.kid(PSTATE, [0xFFFFFFFF, 0])
            s.kid(PSTATE, [0, 1])
            s.kid(PMODE, [0xFFFFFFFF, 1])
            if pak and not (latch & 8126464) and cfg.get('song', 3) < 13:
                queue(s, 6)
                s.kid(SYNC_ENTRY, [6, 1])
        elif st & 8:
            for k in range(cfg.get('ghosts', 0)):
                s.kid(NOTE_RELEASE, [0x80300000 + 0x40 * k])
            s.kid(SCENE_CLEAN)
            s.kid(PLAYER_CLEAN)
            s.kid(RACE_SLOTS_RESET)
            if not pak:
                s.kidf(VOICE_START, [('i', 8), ('i', 8), ('i', 0), ('i', 0), ('i', 0), ('f', 1.0), ('f', 200.0), ('i', 0)])
            display_enable(s, 0)
            if pak:
                overlay_b(s)
        elif st & 16:
            s.kid(PSTATE, [0xFFFFFFFF, 0])
            s.kid(PSTATE, [0, 1])
            s.kid(PMODE, [0xFFFFFFFF, 1])
        elif st & 32:
            state_all(s, nh)
        elif st & 64:
            s.kid(PSTATE, [0xFFFFFFFF, 0])
            s.kid(PSTATE, [0, 1])
        elif not (st & (512 | 1024 | 2048 | 4096 | 8192 | 134217728)):
            if st & 16384:
                res_request(s, 57, 0, 0)
            elif st & 256:
                res_request(s, 56, 0, 0)
                state_all(s, nh)
            elif st & 128:
                res_request(s, 60, 0, 0)
                s.kid(PSTATE, [0xFFFFFFFF, 0])
                s.kid(PSTATE, [0, 1])
            elif st & 262144:
                nohud = cfg.get('nohud', 0)
                gm = cfg.get('gmode', 0)
                if nohud == 0:
                    s.kid(SCENE_CLEAN)
                    s.kid(PLAYER_CLEAN)
                    s.kid(RACE_SLOTS_RESET)
                display_enable(s, 0)
                if nohud == 0:
                    if not pak and gm not in (6, 4, 5):
                        s.kidf(VOICE_START, [('i', 8), ('i', 8), ('i', 0), ('i', 0), ('i', 0), ('f', 1.0), ('f', 200.0), ('i', 0)])
                    if not pak and gm == 6:
                        s.kid(POOLS_INIT, [5, 64, 1065353216, 1128792064, 0])
                    s.kid(VIS_UPDATE, [1])
                if gm in (6, 4, 5) or pak:
                    overlay_b(s)
                if nohud == 0:
                    for z in (13, 10, 11, 12, 4, 1, 2, 3, 9, 8):
                        s.kid(FONT_SIZE, [z])
                    for sel in (5, 6, 7):
                        s.kid(RECV, [0x801461D0, 0, 1])
                        text_font_set(s, sel)
                        s.kid(SEND, [0x801461D0, 0, 0])
                s.kid(PMODE, [0xFFFFFFFF, 0])
            elif st & 16777216:
                s.kid(PMODE, [0xFFFFFFFF, 1])
            elif st & 8388608:
                s.kid(NOTE_SCAN, [1, 0])
                s.kid(VIS_UPDATE, [1])
            elif st & 536870912:
                s.kid(SCENE_CLEAN)
                s.kid(RACE_SLOTS_RESET)
                res_request(s, 55, 0, 0)
    if st & FOGMASK:
        for last in (0, 1):
            s.kid(FOG_SET, [1000, 999, 0x10, 0x20, 0x30, 255, last])


BANK = 0x80510000


def bank_spec(kern, count=3, b11=2, mode=1):
    return dict(mode=mode, gap=14, cgap=3, kern=kern, b11=b11, codes=[65 + 7 * k for k in range(count)])


def font_slots(present):
    """slots for the three fonts (resources 43, 44, 45 with sub 1, textures 27, 28, 29): present = which are in the table already"""
    sl = []
    data = {}
    for k in present:
        h = 0x80500000 + 0x1000 * len(sl)
        sl.append(dict(p0C=h, type=38 + k, sub=1, l3=0))
        data[h] = BANK + 0x1000 * k
        h = 0x80500000 + 0x1000 * len(sl)
        sl.append(dict(p0C=h, type=22 + k, sub=0, l3=k & 1))
        data[h] = BANK + 0x1000 * k
    return sl, data


def seeds(D):
    out = []

    def add(**cfg):
        cfg.setdefault('cur', 2)
        out.append(build(D, cfg))

    # --- state 1
    for nxt in (1, 1 | 4, 1 | 2):
        for pak in (0, 1):
            for display in (0, 1):
                for flagb in (0, 1):
                    for flaga in (0, 1):
                        add(next=nxt, pak=pak, display=display, flagb=flagb, flaga=flaga)
    # --- state 2
    for nxt in (2, 2 | 4, 2 | 8):
        for pak in (0, 1):
            for display, flagb, flaga in ((0, 0, 0), (0, 1, 0), (1, 0, 1), (0, 1, 1)):
                for sfx, vol in ((0, -1.0), (5, 0.5), (10, 1.5), (12, 0.0), (-3, 0.25), (-128, -0.25)):
                    add(next=nxt, pak=pak, display=display, flagb=flagb, flaga=flaga, sfx=sfx, vol4=vol)
    # --- state 4: pak notes, latch bits, song, music volume
    handle_sets = ([], [0x80700200], [0x80700200, None], [None, 0x80700240], [0x80700200, 0x80700240], [0x80700200, 0x80700240, 0x80700280, 0x807002C0], [None, None, None, None])
    for nxt in (4, 4 | 8, 4 | 16):
        for pak in (0, 1):
            for latch in (0, 8183744, 8126464, 57280, 1):
                for humans in (0, 1, 2, 4):
                    for handles in handle_sets:
                        if nxt != 4 and (latch not in (0, 8183744) or humans not in (1, 2)):
                            continue
                        add(next=nxt, pak=pak, latch=latch, humans=humans, handles=handles, display=0, flagb=pak, flaga=1 - pak)
    for song in (0, 12, 13, 25, 255):
        for music, vol in ((0, 0.25), (10, -0.5), (3, 2.0), (-1, 0.5)):
            add(next=4, pak=1, latch=0, song=song, music=music, vol6=vol, humans=1, handles=[0x80700200])
    for display in (1,):
        add(next=4, pak=0, display=display, flaga=1, flagb=0)
        add(next=4, pak=1, display=display, flaga=0, flagb=1)
    # --- state 8: the ghost list, the voice manager, the display, overlay B
    for ghosts in (0, 1, 2, 3):
        for pak in (0, 1):
            for display, flaga, flagb in ((0, 0, 0), (1, 0, 0), (1, 1, 0), (1, 1, 1), (0, 1, 1)):
                add(next=8, ghosts=ghosts, pak=pak, display=display, flaga=flaga, flagb=flagb)
    add(next=8 | 16, ghosts=2, pak=1, display=1, flaga=1, flagb=0)
    # --- states 16, 32, 64
    add(next=16)
    add(next=16 | 32)
    for humans in (0, 1, 2, 3, 4):
        add(next=32, humans=humans)
        add(next=32 | 64, humans=humans)
    add(next=64)
    add(next=64 | 128)
    # --- states that set nothing up (bits 512..8192, 0x8000000) and the ones behind them
    for bit in (512, 1024, 2048, 4096, 8192, 134217728, 1073741824):
        add(next=bit)
        add(next=bit | 16384)
        add(next=bit | 262144)
    add(next=0)
    add(next=0x4000000)
    add(next=0x80000000)
    add(next=0x80000010)
    add(next=0x20000000 | 4096)
    # --- resource requests: the slot is found (with and without the models flag) or made (the first free slot), the table full
    found_sets = ([], [dict(p0C=0x80500000, type=57, sub=0, l3=0)], [dict(p0C=0x80500000, type=57, sub=0, l3=1)], [dict(p0C=0x80500000, type=57, sub=1, l3=1)],
                  [dict(p0C=0, type=57, sub=0, l3=1), dict(p0C=0x80500020, type=57, sub=0, l3=1)])
    full = [dict(p0C=0x80500000 + 0x40 * k, type=(k + 100) & 0xFF, sub=0, l3=0) for k in range(64)]
    for bit, kind in ((16384, 57), (256, 56), (128, 60), (536870912, 55)):
        for slots in found_sets:
            sl = [dict(x, type=kind) if x['type'] == 57 else x for x in slots]
            add(next=bit, slots=sl, humans=2)
        add(next=bit, slots=full)
        add(next=bit, slots=full[:5])
        add(next=bit, slots=[dict(p0C=0x80500000, type=kind + 1, sub=0, l3=0)])
    for humans in (0, 1, 3, 4):
        add(next=256, humans=humans)
    add(next=16384 | 256)
    add(next=256 | 128)
    add(next=128 | 262144)
    # --- state 0x40000: no_hud, game mode, voice manager, overlay B, fonts
    sl_all, data_all = font_slots([5, 6, 7])
    sl_some, data_some = font_slots([5])
    banks = {BANK + 0x1000 * k: bank_spec(kern, count, b11, mode) for k, kern, count, b11, mode in ((5, 0, 3, 2, 1), (6, 0, 3, 3, 0), (7, 0, 0, 0, 1), (2, 0, 2, 4, 1))}
    for nohud in (0, 1):
        for pak in (0, 1):
            for gmode in (0, 3, 4, 5, 6, 7):
                for display, flaga, flagb in ((0, 0, 0), (1, 1, 0), (1, 0, 1)):
                    add(next=262144, nohud=nohud, pak=pak, gmode=gmode, display=display, flaga=flaga, flagb=flagb, slots=sl_all, slotdata=data_all, banks=banks)
    for slots, data in ((sl_all, data_all), (sl_some, data_some), ([], {})):
        for font0 in (0xFF, 5, 6, 7, 0, 2):
            for bank0 in (0, BANK + 0x5000, BANK + 0x6000, BANK + 0x7000):
                add(next=262144, nohud=0, pak=1, gmode=3, slots=slots, slotdata=data, font0=font0, bank0=bank0, banks=banks)
    full_font = [dict(p0C=0x80500000 + 0x40 * k, type=(k + 100) & 0xFF, sub=0, l3=0) for k in range(64)]
    add(next=262144, nohud=0, pak=1, gmode=3, slots=full_font, banks=banks)
    # --- the last bits
    for bit in (16777216, 8388608):
        add(next=bit)
        add(next=bit | 536870912)
    add(next=16777216 | 8388608)
    add(next=8388608 | 262144)
    add(next=262144 | 16777216, pak=1, nohud=1)
    return out
