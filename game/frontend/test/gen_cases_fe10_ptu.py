# gen_cases_fe10_ptu.py — cases of game/frontend/fe10_ptu.c (batch 15 lane U); exec'd by gen_cases_fe10.py
# with its globals (case, d, out).
#
# None of the four functions is entered by a recorded session, so there is no entry capture at them. Base states are the
# real emulator entry captures (dumps/b13a/emucap.py, the cov10 sessions from power-on with pad input only) of the screen
# each one belongs to, linked under unique names in dumps/b13a/ptend/caps/ (<session>_f<ADDR>_<k>.bin.gz, references/front-end-screens.md):
#   0x80102980 (battle kills table, 0x80102F30 mode 6): the battle results captures (battle2p f80101904) and the stunt
#              results captures (stunt f80102448), same results screen;
#   0x80103D28 / 0x80104B14 (post-race draw 0x80105480 states 1 / 4): the state-3 captures of the same draw
#              (race1p / ghost / circuit f80104704: high-score entry), with the state's data designed on top;
#   0x800C7EC8 (Controller Pak ghost file entry): the pak manager captures (pakcreate f8000F8D0 3 / 4: entry 0x80144D5C,
#              its file record 0x80146074 loaded, already on the list 0x8012E6D8), list emptied / entry changed on top.
# Designed perturbations on top; scratch structures at 0x807F0000.. (zero in every dump).
import os as _os
import struct as _st
import gzip as _gz
_UC = _os.path.join(_os.path.dirname(_os.path.abspath(__file__)), '../../../dumps/b13a/ptend/caps')


def _ucaps(addr, sess=None):
    if not _os.path.isdir(_UC):
        return []
    return sorted(f[:-7] for f in _os.listdir(_UC) if f.endswith('.bin.gz') and ('_f%08X_' % addr) in f
                  and (sess is None or f.startswith(sess + '_')))


def _pack(cap, pokes):
    """byte pokes merged into aligned word pokes (the dump's own bytes fill the rest of each word), so a line
    stays inside the oracle's 4 KB poke buffer; later pokes win"""
    if not pokes:
        return pokes
    bytes_, rest = {}, []
    for a, n, v in pokes:
        if n == 1:
            bytes_[a] = v & 0xFF
        else:
            for k in range(n):           # wider pokes split into bytes too (keeps the order rule simple)
                bytes_[a + k] = (v >> (8 * (n - 1 - k))) & 0xFF
    words = {}
    for a, v in bytes_.items():
        words.setdefault(a & ~3, {})[a & 3] = v
    for w, m in sorted(words.items()):
        if len(m) == 1:
            (k, v), = m.items()
            rest.append((w + k, 1, v))
            continue
        cur = _rd(cap, w, 4)
        for k, v in m.items():
            sh = 8 * (3 - k)
            cur = (cur & ~(0xFF << sh)) | (v << sh)
        rest.append((w, 4, cur))
    return rest


def uc(fn, cap, args=None, pokes=None, stubs=None, note=''):
    case(fn, 'fx:x', args=args, pokes=_pack(cap, pokes), stubs=stubs, note=note or cap)
    out[-1] = out[-1].replace(d('fx:x'), '${DUMPS}/b13a/ptend/caps/%s.bin.gz' % cap, 1)


_memo = {}


def _rd(cap, addr, n=4):
    if cap not in _memo:
        with _gz.open(_os.path.join(_UC, cap + '.bin.gz')) as f:
            _memo[cap] = f.read()
    b = _memo[cap][addr & 0xFFFFFF:(addr & 0xFFFFFF) + n]
    return int.from_bytes(b, 'big')


NPL_ = 0x8014A108
TEAM = 0x8012E67C
KILL = 0x80149428
SCORE = 0x80152BBB


def _prof(cap, n):
    """player records 1..n-1 get player 0's profile pointer (+0x48, the dumps hold one or two human players)"""
    w = _rd(cap, 0x8014A160)
    return [(0x8014A160 + 0x4C * k, 4, w) for k in range(1, n) if _rd(cap, 0x8014A160 + 0x4C * k) == 0]


# ---- 0x80102980 battle kills table ------------------------------------------------------------------------------
_kc = _ucaps(0x80101904) + _ucaps(0x80102448)
for c in _kc:
    uc('ptu_kills', c, note='as captured ' + c)
if _kc:
    b = _kc[0]
    for n in (-3, -2, -1, 0, 1, 2, 3, 4):
        q = [(NPL_, 2, n)] + _prof(b, max(n, 1))
        q += [(TEAM + i, 1, i) for i in range(4)]
        q += [(KILL + 4 * k + v, 1, (k * 7 + v * 3 - 5) & 0xFF) for k in range(4) for v in range(4)]
        uc('ptu_kills', b, pokes=q, note='players %d, teams 0..3, kill matrix' % n)
    # teams outside 0..3 (no tint), the diagonal in each team, negative kill counts, distinct per-car scores
    for t in (4, 6, 2):
        # teams outside 0..3 take no tint; their text colour words 0x801146AC [team] are given a valid colour (1)
        q = [(NPL_, 2, 4)] + _prof(b, 4) + [(TEAM + i, 1, (t + i) & 0xFF) for i in range(4)]
        q += [(0x801146AC + 4 * ((t + i) & 0x7F), 4, 1) for i in range(4) if (t + i) > 3]
        q += [(KILL + 4 * k + v, 1, 0x80 + 16 * k + v) for k in range(4) for v in range(4)]
        q += [(0x8014A118 + 0x4C * k, 1, k) for k in range(4)] + [(SCORE + 0x3B8 * k, 1, (0x41 + k * 0x33) & 0xFF) for k in range(4)]
        uc('ptu_kills', b, pokes=q, note='4 players, teams %d.., negative kills, per-car scores' % t)
    for c in _kc[1:]:
        uc('ptu_kills', c, pokes=[(NPL_, 2, 3)] + _prof(c, 3) + [(TEAM + i, 1, 3 - i) for i in range(4)], note='3 players ' + c)

# ---- 0x80103D28 post-race unlocks message -----------------------------------------------------------------------
FLAGS = 0x80142694
GROUPS = [(0x80150DD8, 0x801426A0, 19), (0x80150E30, 0x801426F0, 13), (0x80150E88, 0x80142750, 4), (0x80150EB8, 0x80142780, 8),
          (0x80150ED8, 0x80142AD8, 9), (0x80150F00, 0x80142D78, 5), (0x80150F40, 0x80142DC0, 6)]


def _unl(p, pat):
    """player p: per group item i: new / old flag by pat(g, i) -> (new, old)"""
    q = []
    for g, (nw, old, cnt) in enumerate(GROUPS):
        for i in range(cnt):
            a, o = pat(g, i)
            q += [(nw + cnt * p + i, 1, a), (old + cnt * p + i, 1, o)]
    return q


_uc_ = _ucaps(0x80104704)
for c in _uc_[:3]:
    uc('ptu_unlocks', c, note='as captured (no player flagged) ' + c)
if _uc_:
    b = _uc_[0]
    # every new / old combination across the groups, player 0
    uc('ptu_unlocks', b, pokes=[(FLAGS, 1, 1)] + _unl(0, lambda g, i: ((i + g) % 3 != 0 and 1 or 0, (i % 4 == 1) and 0xFF or 0)),
       note='player 0: mixed new / old items in every group')
    uc('ptu_unlocks', b, pokes=[(FLAGS, 1, 0xFF)] + _unl(0, lambda g, i: (1, 0)), note='player 0: every item new')
    uc('ptu_unlocks', b, pokes=[(FLAGS, 1, 1)] + _unl(0, lambda g, i: (0, 0)), note='player 0 flagged, nothing new (3 lines)')
    uc('ptu_unlocks', b, pokes=[(FLAGS, 1, 1)] + _unl(0, lambda g, i: (1, 1)), note='player 0: everything already old')
    uc('ptu_unlocks', b, pokes=[(FLAGS, 1, 1), (0x80149418, 4, 0)] + _unl(0, lambda g, i: (i == g, 0)), note='no box: not moved')
    # 2..4 players, flags per player, layouts
    for n in (2, 3, 4):
        for lay in (0, 1, 2):
            q = [(NPL_, 2, n), (0x80151AD0, 2, lay)] + [(FLAGS + p, 1, (p + n) % 2) for p in range(4)]
            q += [(0x80149418 + 4 * p, 4, 0x80116DE4 if p % 2 == 0 else 0) for p in range(4)]
            for p in range(4):
                q += _unl(p, lambda g, i, p=p: ((i + p) % 2, (g + p) % 3 == 0 and i % 2 or 0))
            uc('ptu_unlocks', b, pokes=q, note='%d players, layout %d, flags alternate' % (n, lay))
    uc('ptu_unlocks', b, pokes=[(NPL_, 2, 0), (FLAGS, 1, 1)], note='0 players')
    uc('ptu_unlocks', b, pokes=[(NPL_, 2, 0xFFFF), (FLAGS, 1, 1)], note='-1 players')
    # line height stubbed (both sides) to odd / negative: h*k / 2 rounding
    for hv in ('7', 'FFFFFFF3', '0'):
        uc('ptu_unlocks', b, pokes=[(FLAGS, 1, 1)] + _unl(0, lambda g, i: (i < 2, 0)), stubs=['800B3F50:%s' % hv], note='line height 0x%s' % hv)
    for c in _uc_[1:]:
        uc('ptu_unlocks', c, pokes=[(FLAGS, 1, 1)] + _unl(0, lambda g, i: (i % 2, 0)), note='player 0 odd items ' + c)

# ---- 0x80104B14 ghost save screen -------------------------------------------------------------------------------
REC, RECP, PSTAT, PORT, CUR = 0x801461A8, 0x80146198, 0x801461C0, 0x801460C0, 0x80144DA0
F0, FC, F48, YES = 0x801460F0, 0x801460FC, 0x80146148, 0x80146131
GREC = 0x807F0000            # designed ghost record: name at +0xA, time f32 at +0x20


def _f(x):
    return _st.unpack('>I', _st.pack('>f', x))[0]


def _ghost(t=83.456, port=0, stat=0, cur=0, name=b'ACE\0'):
    q = [(REC, 4, 0x807F0040), (0x807F0040, 4, GREC), (GREC + 0x20, 4, _f(t)), (PORT, 1, port), (CUR, 4, cur)]
    q += [(GREC + 0xA + i, 1, name[i]) for i in range(len(name))]
    for k in range(4):
        q += [(RECP + 4 * k, 4, 0x807F0040), (PSTAT + 4 * k, 4, stat)]
    return q


_gc = _ucaps(0x80104704, 'ghost') + _ucaps(0x80104704, 'race1p')
if _gc:
    b = _gc[0]
    for c in _gc[:4]:
        uc('ptu_ghost', c, pokes=_ghost(), note='menu, pak ok ' + c)
    for cur in (-1, 0, 1, 2, 3, 4):
        for stat in (-6, -5, -4, -3, -2, -1, 0, 1, 2, 3):
            uc('ptu_ghost', b, pokes=_ghost(cur=cur, stat=stat), note='menu cursor %d pak status %d' % (cur, stat))
    for port in (1, 3):
        uc('ptu_ghost', b, pokes=_ghost(port=port, stat=1), note='port %d' % port)
    for t in (0.0, 59.999, 60.0, 3599.5, -12.25, 0.0005, 1e6):
        uc('ptu_ghost', b, pokes=_ghost(t=t, stat=2), note='time %g' % t)
    # the three message states (first set flag wins), each flag value 1 / other
    uc('ptu_ghost', b, pokes=_ghost() + [(F0, 1, 1)], note='0x801460F0: saving message')
    uc('ptu_ghost', b, pokes=_ghost() + [(F0, 1, 2), (FC, 1, 1), (YES, 1, 0)], note='0x801460FC: YES / NO, no')
    uc('ptu_ghost', b, pokes=_ghost() + [(FC, 1, 1), (YES, 1, 1)], note='0x801460FC: YES / NO, yes')
    uc('ptu_ghost', b, pokes=_ghost() + [(FC, 1, 1), (YES, 1, 0xFF)], note='0x801460FC: choice -1')
    uc('ptu_ghost', b, pokes=_ghost() + [(FC, 1, 0xFF), (F48, 1, 1)], note='0x80146148: pak message')
    uc('ptu_ghost', b, pokes=_ghost(port=2) + [(F48, 1, 1)], note='0x80146148: pak message port 2')
    uc('ptu_ghost', b, pokes=_ghost(port=1) + [(F0, 1, 1), (FC, 1, 1), (F48, 1, 1)], note='all three flags: 0x801460F0 wins')
    uc('ptu_ghost', b, pokes=_ghost() + [(F48, 1, 2)], note='0x80146148 = 2: menu')
    for c in _gc[1:3]:
        uc('ptu_ghost', c, pokes=_ghost(stat=1, cur=1, t=12.5) + [(FC, 1, 1), (YES, 1, 1)], note='YES / NO ' + c)
        uc('ptu_ghost', c, pokes=_ghost(stat=2, cur=2, t=72.0), note='menu cursor 2 status 2 ' + c)

# ---- 0x800C7EC8 Controller Pak ghost file entry -----------------------------------------------------------------
LIST = 0x8012E6D8
ENT = 0x80144D5C
_pc = [c for c in _ucaps(0x8000F8D0, 'pakcreate') if _rd(c, LIST + 8) != 0]
for c in _pc:
    uc('ptu_pakadd', c, args=[ENT], note='entry already on the list ' + c)
    uc('ptu_pakadd', c, args=[ENT], pokes=[(LIST + 8, 4, 0)], note='list emptied: added ' + c)
if _pc:
    b = _pc[0]
    fr = _rd(b, ENT)
    # second / third node on the list that does not match, ordered by name
    for nm in (b'A', b'ZZZZ', b''):
        q = [(LIST + 8, 4, 0x807F0100), (0x807F0100, 4, 0x807F0120), (0x807F0120, 4, 0), (0x807F0128, 4, 0x807F0300),
             (0x807F0120 + 0x14, 4, 0)]
        q += [(0x807F0134 + i, 1, nm[i]) for i in range(len(nm))]
        uc('ptu_pakadd', b, args=[ENT], pokes=q, note='list of one other entry, name %r' % nm)
    uc('ptu_pakadd', b, args=[ENT], pokes=[(LIST + 8, 4, 0), (0x80117428, 1, 0)], note='list empty, 0x80117428 clear: option bytes')
    uc('ptu_pakadd', b, args=[ENT], pokes=[(LIST + 8, 4, 0), (0x80117428, 1, 1)], note='list empty, 0x80117428 set')
    # written words poisoned (the dump already holds the values this call stores): the file record's callbacks
    # +8 / +0xC, s16 0x8013FEC8, the option byte past the 21 (0x8014611D)
    for c in _pc:
        uc('ptu_pakadd', c, args=[ENT], pokes=[(LIST + 8, 4, 0), (0x80117428, 1, 0), (fr + 8, 4, 0x5A5A5A5A), (fr + 0xC, 4, 0x5A5A5A5A),
                                              (0x8013FEC8, 2, 0x5A5A), (0x8014611D, 1, 0xA5)], note='poisoned stores ' + c)
    # file data not loaded: 0x800A2990 (the loader; it reads the pak, which mipsi cannot serve) stubbed both sides
    uc('ptu_pakadd', b, args=[ENT], pokes=[(LIST + 8, 4, 0), (fr + 0x48, 4, 0)], stubs=['800A2990/3'], note='file data not loaded: 0')
    uc('ptu_pakadd', b, args=[ENT], pokes=[(LIST + 8, 4, 0)], stubs=['800A2990/3'], note='loader stubbed, data present')
    # two other entries on the list (walk past the first), names ordered around the new one; 0x80117428 clear
    for n1, n2, f7428 in ((b'A', b'ZZZZ', 0), (b'A', b'B', 0), (b'ZZZZ', b'A', 1), (b'', b'', 0)):
        q = [(LIST + 8, 4, 0x807F0100), (0x807F0100, 4, 0x807F0120), (0x807F0120, 4, 0x807F0180), (0x807F0128, 4, 0x807F0300),
             (0x807F0180, 4, 0x807F01A0), (0x807F01A0, 4, 0), (0x807F01A8, 4, 0x807F0310), (0x80117428, 1, f7428)]
        q += [(0x807F0134 + i, 1, n1[i]) for i in range(len(n1))] + [(0x807F01B4 + i, 1, n2[i]) for i in range(len(n2))]
        uc('ptu_pakadd', b, args=[ENT], pokes=q, note='list of two other entries %r %r, 0x80117428 %d' % (n1, n2, f7428))
        uc('ptu_pakadd', b, args=[0x807F0310], pokes=q, note='entry is the second on the list: 0')
    # the file's header byte +0xC != 0x10: 0x800C7818 answers 1 with flag 0, then (flag 1) deletes the file
    # (0x800A2680, pak access: stubbed both sides) and answers 0 -> 0
    dat = _rd(b, _rd(b, fr + 0x48))
    for hb in (0x11, 0, 0xFF):
        uc('ptu_pakadd', b, args=[ENT], pokes=[(LIST + 8, 4, 0), (dat + 0xC, 1, hb)], stubs=['800A2680/1'], note='header byte 0x%X: 0' % hb)
    for port, slot in ((1, 0), (2, 3), (3, 15)):
        uc('ptu_pakadd', b, args=[ENT], pokes=[(LIST + 8, 4, 0), (fr + 0x10, 1, port), (fr + 0x11, 1, slot)], note='port %d slot %d' % (port, slot))
    # 0x800C7818 (pak file check) answers stubbed both sides: 0 / 1 then 0 / 1 then 1
    for v in ('0', '1', '2'):
        uc('ptu_pakadd', b, args=[ENT], pokes=[(LIST + 8, 4, 0)], stubs=['800C7818:%s/1' % v], note='0x800C7818 -> %s' % v)
