# gen_cases_fe10_ptpak.py — cases of gamecore/frontend/fe10_ptpak.c (lane b13a, docs/095); exec'd by gen_cases_fe10.py
# Base states: real emulator entry captures (dumps/b13a/emucap.py, sessions race1p ghost circuit stunt battle2p
# pakcreate), linked as dumps/b13a/ptpak/caps/<session>_f<ADDR>_<k>.bin.gz; designed pokes on top.
import os as _os, gzip as _gz, struct as _st
_PDU = _os.environ.get('DUMPS') or _os.path.join(_os.path.dirname(_os.path.abspath(__file__)), '../../../dumps')
_PKC = _os.path.join(_PDU, 'b13a/ptpak/caps')
def _pcaps(addr):
    if not _os.path.isdir(_PKC): return []
    return sorted(f[:-7] for f in _os.listdir(_PKC) if f.endswith('.bin.gz') and ('_f%08X_' % addr) in f)
def ppc(fn, cap, args=None, pokes=None, stubs=None, note=''):
    case(fn, 'fx:x', args=args, pokes=pokes, stubs=stubs, note=note or cap)
    out[-1] = out[-1].replace(d('fx:x'), '${DUMPS}/b13a/ptpak/caps/%s.bin.gz' % cap, 1)
_MEMC = {}
def _mem(cap):
    if cap not in _MEMC: _MEMC[cap] = _gz.open(_os.path.join(_PKC, cap + '.bin.gz')).read()
    return _MEMC[cap]
def _rd(cap, a):
    m = _mem(cap); o = a & 0x7FFFFF
    return _st.unpack('>I', m[o:o + 4])[0] if o + 4 <= len(m) else 0
def _ok(a): return 0x80000000 <= a < 0x80800000

# ---- 0x800D510C ghost_race_setup -----------------------------------------------------------------------
GMODE, GNPL, GPTR = 0x8014A110, 0x8014A108, 0x80152698
_gc = _pcaps(0x800D510C)
for c in _gc:
    ppc('pak_ghost', c)
    for m in (0, 1, 2, 3):
        ppc('pak_ghost', c, pokes=[(GMODE, 4, m)], note='mode %d' % m)
# a ghost record in slot k: rec = **(*ptr + 0x28); its byte +5 picks the path (<0 restart / >0 release / 0 none),
# the player's s8 +0xEF picks keep-the-time vs stop-the-voice
_built = 0
for c in _gc:
    for k in range(4):
        p = _rd(c, GPTR + 4 * k)
        if not _ok(p): continue
        q = _rd(c, p)
        if not _ok(q): continue
        r = _rd(c, q + 0x28)
        if not _ok(r): continue
        s2 = _rd(c, r)
        if not _ok(s2): continue
        _built += 1
        for b5 in (-1, 0, 1, 0x7F, -0x80):
            for ef in (0, 1):
                for npl in (k + 1, 4, 0):
                    ppc('pak_ghost', c, pokes=[(GMODE, 4, 2), (GNPL, 2, npl), (s2 + 5, 1, b5), (0x80152818 + 0x3B8 * k + 0xEF, 1, ef)],
                        note='slot %d rec+5 %d +EF %d players %d' % (k, b5, ef, npl))
        ppc('pak_ghost', c, pokes=[(GMODE, 4, 2), (GPTR + 4 * k, 4, 0)], note='slot %d empty' % k)
# the record moved to slots 1..3 (slot strides 0x808 / 0x3B8 / 4), a record beyond the player count (must stay),
# the cleared s16 +0x71C preset non-zero
for c in _gc:
    p = _rd(c, GPTR)
    if not _ok(p): continue
    for k in (1, 2, 3):
        for b5 in (-1, 1):
            for ef in (0, 1):
                ppc('pak_ghost', c, pokes=[(GMODE, 4, 2), (GNPL, 2, 4), (GPTR, 4, 0), (GPTR + 4 * k, 4, p),
                    (_rd(c, _rd(c, _rd(c, p) + 0x28)) + 5, 1, b5), (0x80152818 + 0x3B8 * k + 0xEF, 1, ef),
                    (0x80152818 + 0xEF, 1, 1 - ef), (0x8014A250 + 0x808 * k + 0x71C, 2, 0x1234)],
                    note='record in slot %d rec+5 %d +EF %d' % (k, b5, ef))
        ppc('pak_ghost', c, pokes=[(GMODE, 4, 2), (GNPL, 2, k), (GPTR + 4 * k, 4, p), (0x8014A250 + 0x808 * k + 0x71C, 2, 0x55)],
            note='record beyond players %d' % k)
    ppc('pak_ghost', c, pokes=[(GMODE, 4, 2), (GNPL, 2, 1), (0x8014A250 + 0x71C, 2, 0x1234)], note='s16 preset')


# ==== batch 14 (docs/104): the Controller Pak manager + misc main-image functions ===========================
# Base states: real emulator entry captures (dumps/b13a/emucap.py; cov10 sessions bootstart / pakhotplug2 (pak
# manager), pakcreate (0x800A2378), attract (0x8010DCFC), resetbtn (0x80001E58)), linked under unique names as
# $DUMPS/b104/ptpak/caps/<session>_f<ADDR>_<k>.bin.gz (+ .regs); designed pokes on top.
_QKC = _os.path.join(_PDU, 'b104/ptpak/caps')
def _qcaps(addr):
    if not _os.path.isdir(_QKC): return []
    return sorted(f[:-7] for f in _os.listdir(_QKC) if f.endswith('.bin.gz') and ('_f%08X_' % addr) in f)
def _qregs(cap):
    r = {}
    for l in open(_os.path.join(_QKC, cap + '.regs')):
        k, v = l.split(); r[k] = int(v, 16) & 0xFFFFFFFF
    return r
def qc(fn, cap, args=None, pokes=None, stubs=None, note=''):
    case(fn, 'fx:x', args=args, pokes=pokes, stubs=stubs, note=note or cap)
    out[-1] = out[-1].replace(d('fx:x'), '${DUMPS}/b104/ptpak/caps/%s.bin.gz' % cap, 1)

QK = dict(pak_screen=0x803990D0, pak_page=0x80398B40, pak_find=0x80398BF0, pak_list=0x80398C3C, pak_ctrl=0x80398E70,
          pak_draw=0x803A7918, pak_notes=0x803A7180, pak_ctrls=0x803A7620, pak_maxp=0x800A2378, pak_mines=0x8010DCFC,
          pak_disp=0x80001E58)
QARGS = dict(pak_page=('r16',), pak_find=('r4',), pak_draw=('r4',), pak_maxp=('r4', 'r5'), pak_mines=('r4',))
for _fn, _a in QK.items():
    for c in _qcaps(_a):
        _r = _qregs(c)
        qc(_fn, c, args=[_r.get(k, 0) for k in QARGS[_fn]] if _fn in QARGS else None)

# ---- designed perturbations ---------------------------------------------------------------------------------
EDGE, HELD, REPT = 0x8015694C, 0x80156944, 0x80149784
PAGE, SLOTS, CONF, CTRL, FREEP, NOTE = 0x803B9BB0, 0x803B9BB4, 0x803B9BB8, 0x803B9BBA, 0x803B9BBC, 0x803B9BC0
NCNT, NCUR, LTOP, LROWS, LCUR = 0x803B9BC4, 0x803B9BC6, 0x803B9E38, 0x803B9E3A, 0x803B9E3C
SETUP, BLIT, DRAWON, MSGBOX = 0x803B46A8, 0x803B46AC, 0x803B46B0, 0x803B46B4
# the Controller Pak queries (SI / pak file system: mipsi cannot run them on these states) answered by stubs, the
# same on both sides, their arguments logged: pad hit 0x800A361C, pak present 0x800A1A3C, pak errors 0x800A35F8 /
# 0x80094FC4, free pages 0x800A35BC, 0x800A3518, note delete 0x800A2680
def pk(hit=0, pres=1, e1=0, e2=0, free=0x7B, q=0, extra=()):
    return ['800A361C:%X/1' % hit, '800A1A3C:%X/1' % pres, '800A35F8:%X/1' % e1, '80094FC4:%X/1' % e2,
            '800A35BC:%X/1' % free, '800A3518:%X/1' % q, '800A2680/1'] + list(extra)
# a fake note list for controller c at 0x807F0000..: node n_k (+0 -> record r_k), record r_k (+0 next node,
# +0x10 controller, +0x11 index, +0x12 name, +0x35 extension, +0x44 pages)
def notes(c, idx, base=0x807F0000):
    q = [(0x80144D68 + 16 * c, 4, base if idx else 0)]
    for k, ix in enumerate(idx):
        n = base + 0x40 * k; r = n + 0x20
        q += [(n, 4, r), (r, 4, base + 0x40 * (k + 1) if k + 1 < len(idx) else 0), (r + 0x10, 1, c), (r + 0x11, 1, ix),
              (r + 0x12, 4, 0x41424300), (r + 0x44, 4, 3 + k)]
    return q

_sc = _qcaps(0x803990D0)
for b in _sc[:1] + [c for c in _sc if c.startswith('pakhot')][:1]:
    for setup in (0, 1):
        for st in (0x40000000, 0x4000000, 0x2, 0x1, 0x80000000, 0x40000):
            qc('pak_screen', b, pokes=[(SETUP, 1, setup), (0x801174B4, 4, st), (MSGBOX, 4, 0), (PAGE, 4, 0), (EDGE, 4, 0)],
               stubs=pk() + ['800B37E8:1234/4', '800C9158/2', '800B8374/0'], note='setup %d state %X' % (setup, st))
    for hit in (0, 1):
        for pg in (0, 1, 2, 3, 4, 5, 0xFFFFFFFF):
            for e in (0, 2, 4, 1, 0x1000, 0x2000, 0x1002, 7):
                qc('pak_screen', b, pokes=[(SETUP, 1, 1), (MSGBOX, 4, 0), (PAGE, 4, pg), (EDGE, 4, e), (REPT, 4, 0), (HELD, 4, 0)],
                   stubs=pk(hit=hit) + ['800B5F88/1', '800B5FC4/1', '80092360/4', '800DDFAC/6', '800B5570/1', '800B358C/1', '800B557C/0'],
                   note='hit %d page %d edge %X' % (hit, pg, e))
    for conf in (0, 1, -1):
        for e in (2, 0x1002, 0x3002):
            qc('pak_screen', b, pokes=[(SETUP, 1, 1), (MSGBOX, 4, 0), (PAGE, 4, 2), (EDGE, 4, e), (CONF, 1, conf), (CTRL, 2, 1), (NCUR, 2, 1), (FREEP, 2, 0), (NOTE, 4, 0)] + notes(1, [0, 1, 2]),
               stubs=pk() + ['800B5F88/1', '80092360/4'], note='delete confirm %d edge %X' % (conf, e))
    for mb in (1, 2):
        qc('pak_screen', b, pokes=[(SETUP, 1, 1), (MSGBOX, 4, mb), (CTRL, 2, 1), (DRAWON, 1, 1)], stubs=pk() + ['800DD4AC/5'], note='message box %d (stubbed)' % mb)
        qc('pak_screen', b, pokes=[(SETUP, 1, 1), (MSGBOX, 4, mb), (CTRL, 2, 1), (DRAWON, 1, 1)], stubs=pk(), note='message box %d' % mb)

# fe_pak_set_page (implicit s0)
for b in _qcaps(0x80398B40)[:2]:
    for pg in (0, 1, 2, 3, 4, 7):
        for ns in (8, 16, 3):
            qc('pak_page', b, args=[pg], pokes=[(CTRL, 2, 2), (SLOTS, 4, ns), (NCNT, 2, 5), (CONF, 1, 1)], stubs=pk(free=0x55), note='page %d' % pg)
# fe_pak_note_find
for b in _qcaps(0x80398BF0)[:2]:
    for c in (0, 1, 3):
        for ix in (0, 1, 2, 5):
            qc('pak_find', b, args=[ix], pokes=[(CTRL, 2, c)] + notes(c, [2, 0, 1]), note='ctrl %d find %d' % (c, ix))
    qc('pak_find', b, args=[0], pokes=[(CTRL, 2, 2)] + notes(2, []), note='empty list')
# fe_pak_list_input: the repeat word, the window, the pick
for b in _qcaps(0x80398C3C)[:2]:
    for rep in (0x400, 0x800, 0xC00, 0, 1):
        for cur, top, rows, lc, cnt in ((0, 0, 8, 0, 16), (5, 3, 8, 2, 16), (15, 8, 8, 7, 16), (5, 3, 8, 0, 16), (15, 15, 8, 7, 16), (1, 1, 8, 0, 16), (0, 0, 16, 0, 16), (3, 0, 4, 3, 4), (2, 0, 8, 2, 3), (0, 0, 8, 0, 16)):
            qc('pak_list', b, pokes=[(REPT, 4, rep), (NCUR, 2, cur), (LTOP, 2, top), (LROWS, 2, rows), (LCUR, 2, lc), (NCNT, 2, cnt),
                                     (EDGE, 4, 0), (CTRL, 2, 0)] + notes(0, [0, 1, 2, 3]),
               stubs=['80092360/4'], note='rep %X cur %d top %d rows %d lcur %d cnt %d' % (rep, cur, top, rows, lc, cnt))
    for e, h in ((0x100, 0x80), (0x80, 0x100), (0x100, 0), (0x80, 0), (1, 0), (4, 0), (0, 0x180), (0x101, 0), (0x100, 1), (1, 0x80), (1, 0x100), (0x80, 1)):
        for note in (0, 0x807F0000):
            qc('pak_list', b, pokes=[(REPT, 4, 0), (EDGE, 4, e), (HELD, 4, h), (NOTE, 4, note)], stubs=pk() + ['80092360/4'],
               note='edge %X held %X note %X' % (e, h, note))
# fe_pak_ctrl_input
for b in _qcaps(0x80398E70)[:2]:
    for e in (0x400, 0x800, 0xC00, 0):
        for c in (0, 1, 3):
            qc('pak_ctrl', b, pokes=[(EDGE, 4, e), (CTRL, 2, c)], stubs=['80092360/4'], note='edge %X ctrl %d' % (e, c))
    for c in (0, 2):
        for plugged, pres, e1, e2 in ((0, 1, 0, 0), (1, 0, 0, 0), (1, 1, 1, 0), (1, 1, 0, 1), (1, 1, 0, 0)):
            qc('pak_ctrl', b, pokes=[(EDGE, 4, 2), (CTRL, 2, c), (0x80156CF0 + 16 * c, 1, plugged), (NCUR, 2, 3), (LCUR, 2, 2), (LTOP, 2, 1)] + notes(c, [1, 0]),
               stubs=pk(pres=pres, e1=e1, e2=e2) + ['80092360/4', '800DDFAC/6'], note='A ctrl %d plugged %d pak %d err %d/%d' % (c, plugged, pres, e1, e2))
    for e in (1, 4, 5):
        for ext in (0, 1):
            for setup, blit in ((0, 0), (1, 0), (1, 0x8033AA00)):
                qc('pak_ctrl', b, pokes=[(EDGE, 4, e), (0x80149414, 1, ext), (SETUP, 1, setup), (BLIT, 4, blit)],
                   stubs=['800B5FC4/1', '800B5570/1', '800B358C/1', '800B557C/0'], note='leave edge %d ext %d setup %d blit %X' % (e, ext, setup, blit))
# the draws (blit callback + page drawers): text calls run as ROM code; the pak queries stubbed
DRAWST = ["800B42F0/1", "803A6F2C/0"]   # font select (osRecvMesg on these states: eret in mipsi); the delete-confirm page drawer (not under test)
for b in [c for c in _qcaps(0x803A7918) if c.endswith("_1")]:   # the first capture of a session has no font yet (osRecvMesg: eret)
    a0 = _qregs(b).get('r4', 0)
    for on in (0, 1):
        for pg in (0, 1, 2, 3, 4, 5):
            qc('pak_draw', b, args=[a0], pokes=[(DRAWON, 1, on), (PAGE, 4, pg), (CTRL, 2, 1), (NOTE, 4, 0), (LROWS, 2, 2)] + notes(1, [0, 1]),
               stubs=pk() + DRAWST[1:] + (['803A7180/0'] if pg == 1 else []), note='draw on %d page %d' % (on, pg))   # page 1: the note drawer (own target) needs fonts this state lacks
            if pg >= 3:   # the message panel: its string building and box call logged (buffer pointer, box arguments)
                qc('pak_draw', b, args=[a0], pokes=[(DRAWON, 1, on), (PAGE, 4, pg)], stubs=pk() + DRAWST[1:] + ['800BE6A4/2', '800BE4F0/2', '800BE078/6', '800B669C/2'],
                   note='draw on %d page %d, panel logged' % (on, pg))
for b in _qcaps(0x803A7180)[:2]:
    for note in (0, 1):
        for rows, top, cur, cnt in ((2, 0, 0, 16), (8, 14, 15, 16), (0, 0, 0, 16), (3, 0, 1, 2)):
            for free in (1, 5):
                pokes = [(CTRL, 2, 1), (LROWS, 2, rows), (LTOP, 2, top), (NCUR, 2, cur), (NCNT, 2, cnt), (FREEP, 2, free)] + notes(1, [0, 1, 15])
                pokes += [(0x807F0020 + 0x35, 1, 0), (0x807F0060 + 0x35, 1, 0x41)]
                if note:
                    pokes += [(NOTE, 4, 0x807F0000)]
                qc('pak_notes', b, pokes=pokes, stubs=pk() + DRAWST, note='notes note %d rows %d top %d cur %d cnt %d free %d' % (note, rows, top, cur, cnt, free))
for b in _qcaps(0x803A7620)[:2]:
    for c in (0, 3):
        for plugged, pres, e1, e2, q, free in ((0, 1, 0, 0, 0, 0), (1, 0, 0, 0, 0, 0), (1, 1, 1, 0, 0, 0), (1, 1, 0, 1, 0, 0),
                                              (1, 1, 0, 0, 1, 0x7B), (1, 1, 0, 0, 1, 0), (1, 1, 0, 0, 0, 0), (1, 1, 0, 0, 1, 5), (1, 1, 0, 0, 1, 4)):
            qc("pak_ctrls", b, pokes=[(CTRL, 2, c), (0x803BA7EB, 1, 5)] + [(0x80156CF0 + 16 * k, 1, plugged) for k in range(4)] + [(0x8012E6E0, 4, 0), (0x80152028, 4, 0)],
               stubs=pk(pres=pres, e1=e1, e2=e2, q=q, free=free) + DRAWST, note='ctrls cur %d plug %d pak %d err %d/%d q %d free %d' % (c, plugged, pres, e1, e2, q, free))

# the first capture of a session where the font select / pak queries cannot run (osRecvMesg: eret): the same
# capture again with those callees stubbed
_QMEM = {}
def _qrd(cap, a, n=4):
    if cap not in _QMEM: _QMEM[cap] = _gz.open(_os.path.join(_QKC, cap + '.bin.gz')).read()
    m = _QMEM[cap]; o = a & 0x7FFFFF
    return int.from_bytes(m[o:o + n], 'big')
for _fn in ('pak_screen', 'pak_notes', 'pak_ctrls'):
    for c in _qcaps(QK[_fn]):
        if c.endswith('_0') or c == 'pakhotplug2_f803990D0_5':
            qc(_fn, c, stubs=pk() + (DRAWST if _fn != 'pak_screen' else []), note=c + ', pak queries / font stubbed')
# the note drawer: the extension string slot (*0x8017A4F0)[ix + 1] empty, the title string 0x8017A4E4 +0x14C empty
for b in _qcaps(0x803A7180)[:2]:
    ix = _qrd(b, _qrd(b, 0x8017A4EC) + 0x5E, 2)
    for z1, z2 in ((1, 0), (0, 1), (1, 1)):
        pokes = [(CTRL, 2, 1), (LROWS, 2, 3), (LTOP, 2, 0), (NCUR, 2, 1), (NCNT, 2, 16), (FREEP, 2, 1), (NOTE, 4, 0x807F0000)] + notes(1, [0, 1, 2])
        if z1: pokes.append((_qrd(b, 0x8017A4F0) + 4 * ix + 4, 4, 0))
        if z2: pokes.append((_qrd(b, 0x8017A4E4) + 0x14C, 4, 0))
        qc('pak_notes', b, pokes=pokes, stubs=pk() + DRAWST, note='notes, extension slot empty %d, title empty %d' % (z1, z2))
# the controller drawer: the two open-note lists 0x8012E6E0 (node -> v, v+8 -> r, *r +0x10 pad) and 0x80152028 (v+4)
def olist(head, off, pads, base):
    q = [(head, 4, base if pads else 0)]
    for k, p in enumerate(pads):
        n = base + 0x40 * k; v = n + 0x10; r = n + 0x20; s = n + 0x30
        q += [(n, 4, v), (v, 4, base + 0x40 * (k + 1) if k + 1 < len(pads) else 0)]
        if p is None:
            q += [(v + off, 4, 0)]
        else:
            q += [(v + off, 4, r), (r, 4, s), (s + 0x10, 1, p)]
    return q
for b in _qcaps(0x803A7620)[:2]:
    for l1, l2 in (([None, 1], []), ([2, 0], []), ([], [None, 3]), ([], [3, 1]), ([None], [None]), ([0, 1, 2, 3], [0])):
        qc('pak_ctrls', b, pokes=[(CTRL, 2, 1)] + [(0x80156CF0 + 16 * k, 1, 1) for k in range(4)] +
           olist(0x8012E6E0, 8, l1, 0x807F1000) + olist(0x80152028, 4, l2, 0x807F2000),
           stubs=pk(q=1, free=0) + DRAWST, note='ctrls open lists %s / %s' % (l1, l2))

# ---- 0x800A2378 MaxPathZeroControls: the lock queue, the pad record, 0x800A1F18 (stubbed: its result logged) ----
MQ = ['80006A00/3', '800075E0/3', '80007270/3']
for b in _qcaps(0x800A2378)[:3]:
    a0 = _qregs(b).get('r4', 0)
    for init in (0, 1):
        for pad in (0, 1, 3):
            for v in (0, 1, 0xFF):
                for a1 in (0, 1, 7):
                    qc('pak_maxp', b, args=[a0, a1], pokes=[(0x8011194C, 1, init), (_qrd(b, a0) + 0x10, 1, pad),
                                                            (0x80144038 + 0x304 * pad, 1, 0x80 | pad)],
                       stubs=MQ + ['800A1F18:%X/3' % v], note='maxp init %d pad %d result %X mode %d' % (init, pad, v, a1))

# ---- 0x8010DCFC the mines cheat object hit -------------------------------------------------------------------
_mc = _qcaps(0x8010DCFC)
_OTH = '${DUMPS}/b13a/ptpak/caps/race1p_f800D510C_0.bin.gz'   # a second real state (race, same main image)
def mc(base, args, pokes, stubs, note):
    if base == 'race':
        case('pak_mines', 'fx:x', args=args, pokes=pokes, stubs=stubs, note='race1p state, ' + note)
        out[-1] = out[-1].replace(d('fx:x'), _OTH, 1)
    else:
        qc('pak_mines', base, args=args, pokes=pokes, stubs=stubs, note=note)
for base in _mc[:1] + ['race']:
    a0 = 0x8014E1D0
    kind = _qrd(_mc[0], a0 + 0x10, 2) if _mc else 0
    tab = 0x80117530 + 48 * kind + 0x14
    OBJ = [(a0 + 0x10, 2, kind), (a0 + 0x5C, 1, 1), (a0 + 0xC, 4, 0x807F3000), (a0 + 0x6C, 4, 0x807F3100), (a0 + 4, 1, 0xFF)]
    for cone in (0, 1):
        for car in (0, 1):
            for t in (0xEC, 0xED):
                for f640 in (0, 1):
                    mc(base, [a0], OBJ + [(0x8013FECD, 1, cone), (0x8013FECC, 1, car), (tab, 2, t), (0x8014A250 + 0x808 + 0x640, 1, f640)],
                       ['8008AE8C/3', '800AF06C/4', '80090284:0/0'], 'cone %d car %d type %X +640 %d' % (cone, car, t, f640))
    for k in (0x153, 0xED, 0x10, 0):
        for p in (0, 2):
            mc(base, [a0], OBJ + [(0x8013FECD, 1, 0), (0x8013FECC, 1, 0), (a0 + 0x50, 2, k), (a0 + 0x5C, 1, p),
                                  (0x807F3200 + 4, 2, 0x55), (0x80152818 + 0x3B8 * p + 0x14, 4, 0x41200000)],
               ['8008B4C4/2', '8008D6B0/2', '800FEA00/4', '80090284:807F3200/0'], 'explosion kind %X player %d' % (k, p))

# ---- 0x80001E58 apply_display_mode: osViSetMode (*0x8002EBFC), stubbed with its argument logged ----------------
for b in _qcaps(0x80001E58) + _qcaps(0x803990D0)[:1]:
    for m in (0x80027AA0, 0x80027B40, 0):
        qc('pak_disp', b, pokes=[(0x8002EBFC, 4, m)], stubs=['80006D40/1'], note='display mode %X' % m)
