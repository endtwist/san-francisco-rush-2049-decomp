# gen_cases_fe10_ptpak.py — cases of gamecore/frontend/fe10_ptpak.c (lane b13a, docs/095); exec'd by gen_cases_fe10.py
# Base states: real emulator entry captures (dumps/b13a/emucap.py, sessions race1p ghost circuit stunt battle2p
# pakcreate), linked as dumps/b13a/ptpak/caps/<session>_f<ADDR>_<k>.bin.gz; designed pokes on top.
import os as _os, gzip as _gz, struct as _st
_PKC = _os.path.join(_os.path.dirname(_os.path.abspath(__file__)), '../../../dumps/b13a/ptpak/caps')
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
