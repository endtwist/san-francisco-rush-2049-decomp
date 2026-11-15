# gen_cases_fe10_ptrec.py — cases of gamecore/frontend/fe10_ptrec.c (lane b13a, docs/095); exec'd by gen_cases_fe10.py
# Batch 15 (docs/106 sec. 5): also the cases of the other lane b13a draft groups (fe10_ptpg / ptcir / ptpak drafts).
# Base states: the lane b13a real emulator entry captures (dumps/b13a/emucap.py: cov10 sessions from power-on with
# pad input only; RDRAM + register file at the function's entry), linked under unique names as
# dumps/b15L/caps/<session>_f<ADDR>_<k>.bin.gz (+ .regs) since the oracle caches dumps by basename. Each capture is
# replayed with the entry's arguments from its registers (a0.. as the port's signature says).
import os as _os
_B15 = _os.path.join(_os.path.dirname(_os.path.abspath(__file__)), '../../../dumps/b15L/caps')


def _dcaps(addr):
    if not _os.path.isdir(_B15):
        return []
    return sorted(f[:-7] for f in _os.listdir(_B15) if f.endswith('.bin.gz') and ('_f%08X_' % addr) in f)


def _dregs(cap):
    r = {}
    p = _os.path.join(_B15, cap + '.regs')
    if _os.path.exists(p):
        for l in open(p):
            k, v = l.split()
            r[k] = int(v, 16) & 0xFFFFFFFF
    return r


def dcase(fn, cap, args=None, pokes=None, stubs=None, note=''):
    case(fn, 'fx:x', args=args, pokes=pokes, stubs=stubs, note=note or cap)
    out[-1] = out[-1].replace(d('fx:x'), '${DUMPS}/b15L/caps/%s.bin.gz' % cap, 1)


# (target, address, number of argument words from a0.., or the list of registers holding them: implicit inputs)
DRAFTS = [('rec_screen', 0x80394058, 0), ('rec_setup', 0x80393B3C, 0), ('rec_input', 0x8039338C, 0), ('rec_leave', 0x803932E4, 0),
          ('rec_page', 0x803931C0, 1), ('rec_counts', 0x803930B8, 0), ('rec_rows', 0x80393004, 0), ('rec_kind', 0x80392F28, 0),
          ('rec_draw', 0x803923B0, 0), ('rec_rdraw', 0x803915E8, 0),
          ('pgpage', 0x803AD57C, 1), ('pglist', 0x803AA3D8, 0), ('pgtime', 0x803AC330, ['r4', 'f12']), ('pglaps', 0x803ACF5C, ['r20']),
          ('pgcounts', 0x803ACD5C, 0), ('pgstats', 0x803ACA94, 0), ('pgtotals', 0x803AD0D4, 0),
          ('cir_row', 0x8039A448, 1), ('cir_models', 0x8039A4D4, 0), ('cir_leave', 0x8039B00C, 0), ('cir_build', 0x8039B560, 0),
          ('cir_layout', 0x8039BB80, 0), ('cir_setup', 0x8039BE48, 0), ('cir_screen', 0x8039C140, 0),
          ('pak', 0x803990D0, 0), ('pakpage', 0x80398B40, ['r16']), ('pakfind', 0x80398BF0, 1), ('paklist', 0x80398C3C, 0),
          ('pakctrl', 0x80398E70, 0), ('pakdraw', 0x803A7918, 1), ('paknotes', 0x803A7180, 0), ('pakctrls', 0x803A7620, 0),
          ('maxpath', 0x800A2378, 2), ('mines', 0x8010DCFC, 1), ('dispmode', 0x80001E58, 0)]
# docs/106 sec. 6 left 3 TOTALS captures of fe_records_page out (KFAIL_CAPS): not a port bug. The C port calls
# fe_records_laps 0x803ACF5C, whose page is an implicit input in s4; without the map `803ACF5C s4`
# (ported/test/ipa_maps.txt, batch 15 drafts, docs/104) the ROM copy run for the C side read a stale s4. All in now.
KFAIL_CAPS = set()
for _fn, _a, _n in DRAFTS:
    for _c in _dcaps(_a):
        if (_fn, _c) in KFAIL_CAPS:
            continue
        _r = _dregs(_c)
        _rr = _n if isinstance(_n, list) else ['r%d' % (4 + i) for i in range(_n)]
        dcase(_fn, _c, args=[_r.get(x, 0) for x in _rr] if _rr else None, note='capture ' + _c)

# ---- designed states (batch 15) -------------------------------------------------------------------------------
# 0x80393B3C fe_rec_setup: the row table 0x803B5F28 (24 entries of 0x40 bytes) has word +4 == -1 in every capture;
# an entry with a real value there takes the other arm (0x80393C88)
for _c in _dcaps(0x80393B3C):
    for _k, _v in ((0, 0), (5, 3), (23, 0x7FFFFFFF)):
        dcase('rec_setup', _c, pokes=[(0x803B5F28 + 0x40 * _k + 4, 4, _v)], note='row %d word +4 = %X' % (_k, _v))
# 0x80398BF0 fe_pak_note_find: every note number, an absent one (walks to the list end) and no list
for _c in _dcaps(0x80398BF0):
    for _n in (0, 1, 2, 3, 0x10, 0x7F, 0xFF):
        dcase('pakfind', _c, args=[_n], note='note %d' % _n)
    dcase('pakfind', _c, args=[0], pokes=[(0x803B9BBA, 2, 3)], note='controller 4 (no list)')
# 0x800A2378 MaxPathZeroControls: the pad lock queue not yet created (s8 0x8011194C == 0: create, post its token)
for _c in _dcaps(0x800A2378):
    _r = _dregs(_c)
    dcase('maxpath', _c, args=[_r.get('r4', 0), _r.get('r5', 0)], pokes=[(0x8011194C, 1, 0)], note='lock queue not created')
# a two-note list (node -> record; record word 0 -> next node) on controller 4: find the second / an absent note
_N1, _R1, _N2, _R2 = 0x807F3000, 0x807F3010, 0x807F3040, 0x807F3050
_L2 = [(0x803B9BBA, 2, 3), (0x80144D68 + 0x30, 4, _N1), (_N1, 4, _R1), (_R1, 4, _N2), (_R1 + 0x11, 1, 5), (_N2, 4, _R2),
       (_R2, 4, 0), (_R2 + 0x11, 1, 6)]
for _c in _dcaps(0x80398BF0)[:3]:
    for _n in (5, 6, 7):
        dcase('pakfind', _c, args=[_n], pokes=_L2, note='two-note list, note %d' % _n)
# 0x80398B40 fe_pak_set_page (implicit s0 = page): every page
for _c in _dcaps(0x80398B40):
    for _p in (0, 1, 2, 3, 4):
        dcase('pakpage', _c, args=[_p], note='page %d' % _p)
# 0x803AC330 fe_records_time (a0 = buffer, f12 = seconds): zero, fractions, minute / hour edges, large, negative
import struct as _stt
for _c in _dcaps(0x803AC330)[:3]:
    _r = _dregs(_c)
    for _f in (0.0, 0.001, 1.5, 59.999, 60.0, 61.25, 3599.5, 6000.0, 123456.0, -2.5):
        dcase('pgtime', _c, args=[_r.get('r4', 0), _stt.unpack('>I', _stt.pack('>f', _f))[0]], note='seconds %g' % _f)
# 0x80393004 fe_rec_rows: both row-flag arrays poisoned (every store visible) and the current controller's note count
# 0..9 (each `v1 < count - k` threshold flips), on every controller
_PZ = [(0x803BA7E0 + 4 * i, 4, 0xAAAAAAAA) for i in range(8)]
for _c in _dcaps(0x80393004)[:2]:
    for _ctl in (0, 1, 2, 3):
        for _n in range(10):
            dcase('rec_rows', _c, pokes=_PZ + [(0x803B65A4, 1, _ctl), (0x803BA830 + 4 * _ctl, 4, _n)], note='ctl %d count %d, poisoned' % (_ctl, _n))
for _c in _dcaps(0x80398B40):
    for _p in (1, 2, 3):
        dcase('pakpage', _c, args=[_p], pokes=[(0x803B9BB8, 1, 0x55), (0x803B9BB4, 4, 0x77), (0x803B9BC4, 2, 0x99), (0x803B9E3A, 2, 0x88)],
              note='page %d, outputs poisoned' % _p)

# ---- batch 15 lane G2 (docs/112) -------------------------------------------------------------------------------
# 0x800A2378 MaxPathZeroControls: the pad record is chosen by the handle's controller byte (*(a0) + 0x10, 0 in every
# capture); the pak-file callee 0x800A1F18 stubbed on both sides (its arguments are logged) so its result can be
# designed: the result lands in record byte +8 and comes back as the sign-extended return. The handle's record
# pointer is read from each capture (0x80144D5C -> 0x80146074 in all six).
import gzip as _gz, struct as _st2


def _cap32(cap, a):
    p = _os.path.join(_B15, cap + '.bin.gz')
    if not _os.path.exists(p):
        return None
    dd = _gz.open(p).read()
    return _st2.unpack('>I', dd[(a & 0x1FFFFFFF):(a & 0x1FFFFFFF) + 4])[0]


for _c in _dcaps(0x800A2378)[:3]:
    _r = _dregs(_c)
    _h = _r.get('r4', 0) | 0x80000000
    _p = _cap32(_c, _h)
    if not _p:
        continue
    for _ctl in (0, 1, 2, 3):
        for _v in (0, 1, 0x7F, 0x80, 0xFF, 0x1234):
            dcase('maxpath', _c, args=[_r.get('r4', 0), _ctl ^ 1],
                  pokes=[(_p + 0x10, 1, _ctl), (0x80144030 + 0x304 * _ctl + 7, 2, 0x5A5A)],
                  stubs=['800A1F18:%X' % _v], note='controller %d, pak call result %X, record bytes poisoned' % (_ctl, _v))
    dcase('maxpath', _c, args=[_r.get('r4', 0), 2], pokes=[(_p + 0x10, 1, 2), (0x8011194C, 1, 0)], stubs=['800A1F18:3'],
          note='controller 2, lock queue not created')
    # (stubbing the queue calls 0x80007270 / 0x800075E0 to log their arguments does not work here: the C side's
    #  osRecvMesg does not reach the mipsi stub hook, so the logs differ by harness, not by port; not used)
    dcase('maxpath', _c, args=[_r.get('r4', 0), 1], pokes=[(0x8011194D, 1, 0)], stubs=['800A1F18:2'],
          note='flag+1 = 0 (a1 at the pak call is a leftover register, not an argument: not logged)')
    # 0x800A1F18 replaced (both sides) by a routine that records what it can see at the call: the record's busy /
    # result bytes (+7 / +8 of controller 0 or 1) and the mode word the caller leaves at its sp+4
    for _ctl in (0, 1):
        _o = 0x4037 + 0x304 * _ctl
        _code = [0x3C088014, 0x91090000 | _o, 0x910A0000 | (_o + 1), 0x3C0B807F, 0xA1693200, 0xA16A3201,
                 0x8FAC0004, 0xAD6C3204, 0x03E00008, 0x24020005]
        dcase('maxpath', _c, args=[_r.get('r4', 0), 0x33 + _ctl], pokes=[(_p + 0x10, 1, _ctl), (0x80144030 + 0x304 * _ctl + 7, 2, 0xA5A5)] +
              [(0x800A1F18 + 4 * i, 4, w) for i, w in enumerate(_code)], note='controller %d, callee records busy/result/mode' % _ctl)
# 0x8010DCFC mines_object_hit (the attract capture: object 0x8014E1D0, kind 15 = a cone (type 0xEC), player 3, no
# mines cheat set, object +0x50 = 0xEC): every arm. CONE = s8 0x8013FECD, CAR = s8 0x8013FECC, the kind's type
# halfword 0x80117530 + 48*15 + 0x14, the player record byte 0x8014A250 + 0x808*3 + 0x640, the explosion allocator
# 0x80090284 (stubbed to 0: no free explosion -> return).
_MO, _MT, _MR = 0x8014E1D0, 0x80117530 + 48 * 15 + 0x14, 0x8014A250 + 0x808 * 3 + 0x640
for _c in _dcaps(0x8010DCFC):
    _a = [_MO]
    dcase('mines', _c, args=_a, pokes=[(0x8013FECD, 1, 1)], note='cone mines on a cone')
    dcase('mines', _c, args=_a, pokes=[(0x8013FECD, 1, 1), (0x8013FECC, 1, 1), (_MO + 4, 1, 0xFF)],
          note='both cheats on a cone, flags all set')
    dcase('mines', _c, args=_a, pokes=[(0x8013FECC, 1, 1), (_MR, 1, 0)], note='car mines on a cone, record byte clear')
    dcase('mines', _c, args=_a, pokes=[(0x8013FECC, 1, 1), (_MR, 1, 1)], note='car mines on a cone, record byte set')
    dcase('mines', _c, args=_a, pokes=[(0x8013FECC, 1, 0xFF), (_MR, 1, 0x80), (_MO + 4, 1, 0xFF)],
          note='car mines (-1) on a cone, record byte negative, flags all set')
    dcase('mines', _c, args=_a, pokes=[(0x8013FECD, 1, 1), (_MT, 2, 0xED)], note='cone mines, not a cone: explosion')
    dcase('mines', _c, args=_a, pokes=[(0x8013FECC, 1, 1), (_MT, 2, 0xED)], note='car mines, not a cone: explosion')
    dcase('mines', _c, args=_a, pokes=[(0x8013FECD, 1, 1), (_MT, 2, 0xEB)], note='cone mines, type 0xEB: explosion')
    for _k in (0x153, 0xED, 0xEC, 0x152, 0xEE, 0):
        dcase('mines', _c, args=_a, pokes=[(_MO + 0x50, 2, _k)], note='explosion, object +0x50 = %X' % _k)
    dcase('mines', _c, args=_a, stubs=['80090284:0'], note='no free explosion')
    dcase('mines', _c, args=_a, pokes=[(0x8013FECD, 1, 1), (_MT, 2, 0xED)], stubs=['80090284:0'],
          note='cone mines, not a cone, no free explosion')

# 0x8010DCFC mines_object_hit, batch 15 lane G4 (docs/114): second / third dumps (real race-track cones of type 15 found in m64ctl RAM dumps; player byte +0x5C set to 0)
for _dmp, _o in (('rdram_T4', 0x8014D2F0), ('rdram_true_race', 0x8014D360)):
    for _pk, _st, _n in (([], None, 'explosion'),
                         ([(0x8013FECD, 1, 1)], None, 'cone mines on a cone'),
                         ([(0x8013FECC, 1, 1), (0x8014A890, 1, 0)], None, 'car mines on a cone'),
                         ([(_o + 0x50, 2, 0x153)], None, 'explosion, kind 0x153'),
                         ([], ['80090284:0'], 'no free explosion object')):
        case('mines', _dmp, args=[_o], pokes=[(_o + 0x5C, 1, 0), (0x8010FFC0, 1, 0)] + _pk, stubs=_st, note='%s object 0x%X: %s (sound flag clear)' % (_dmp, _o, _n))

# ---- batch 15 drafts agent (docs/104): designed RECORDS-screen cases on the docs/104 capture links ---------------
# Same lane b13a captures, linked as $DUMPS/b104/ptrec/caps/<session>_f<ADDR>_<k>.bin.gz (+ .regs); helpers rc /
# _rcaps / _rregs are used by the part files. Their capture-as-is lines are the DRAFTS loop above.
import struct as _st
_DU = _os.environ.get('DUMPS') or _os.path.join(_os.path.dirname(_os.path.abspath(__file__)), '../../../dumps')
_RCD = _os.path.join(_DU, 'b104/ptrec/caps')


def _rcaps(addr):
    if not _os.path.isdir(_RCD):
        return []
    return sorted(f[:-7] for f in _os.listdir(_RCD) if f.endswith('.bin.gz') and ('_f%08X_' % addr) in f)


def _rregs(cap):
    r = {}
    for l in open(_os.path.join(_RCD, cap + '.regs')):
        k, v = l.split()
        r[k] = int(v, 16) & 0xFFFFFFFF
    return r


def rc(fn, cap, args=None, pokes=None, stubs=None, note=''):
    case(fn, 'fx:x', args=args, pokes=pokes, stubs=stubs, note=note or cap)
    out[-1] = out[-1].replace(d('fx:x'), '${DUMPS}/b104/ptrec/caps/%s.bin.gz' % cap, 1)


# designed cases, one part file per function group (same helpers / globals):
#   _small: setup / leave / page / counts / rows / kind; _in: records input + screen handler; _dr: the two drawers
for _part in ('small', 'in', 'dr'):
    _pf = _os.path.join(_os.path.dirname(_os.path.abspath(__file__)), 'gen_cases_fe10_ptrec_%s.py' % _part)
    if _os.path.exists(_pf):
        exec(compile(open(_pf).read(), _pf, 'exec'))

# ---- final pass lane H (docs/117): pak dirty-bitmap leaves 0x800A1C6C / 0x800A1DD4 -----------------------------
# Base: the real pak-flush captures of MaxPathZeroControls (dumps/b15L/caps/*_f800A2378_*): handle 0x80144D5C,
# note object 0x80146074 (+0x48 -> {buf}, +0x40 = 0x900 = file size, controller 0 / note 0), bitmap at buf + 0x900,
# 9 bitmap bytes (u16 0x801440B8). Designed: bitmap patterns, the bitmap byte count, a missing image (+0x48 = 0),
# another controller / note slot; outputs (len / offset / pointer) in free RDRAM 0x807F3300.., poisoned first.
_LO, _OO, _PO = 0x807F3300, 0x807F3304, 0x807F3308
_HP = 0x80144D5C
for _c in _dcaps(0x800A2378)[:6:3]:
    _o = _cap32(_c, _HP)
    if not _o:
        continue
    _buf = _cap32(_c, _cap32(_c, _o + 0x48))
    _bm = _buf + 0x900
    _cnt = 0x80144030 + 0x88
    _poz = [(_LO, 4, 0x5A5A5A5A), (_OO, 4, 0xA5A5A5A5), (_PO, 4, 0x3C3C3C3C)]
    _args = [_HP, _LO, _OO, _PO]

    def _bits(bs):
        return [(_bm + i, 1, v) for i, v in enumerate(bs)]
    for _bs in ([0] * 9, [0xFF] * 9, [1] + [0] * 8, [0x80, 0x01] + [0] * 7, [0, 0, 0x0F, 0xF0, 0, 0, 0, 0, 0],
                [0, 0, 0, 0x18, 0, 0, 0, 0, 0], [0x80, 0xFF, 0xFF, 0x7F, 0, 0, 0, 0, 0], [0] * 8 + [0x80],
                [0] * 8 + [0xC0], [0x55] + [0] * 8, [0, 0x80] + [0xFF] * 7, [0x0E, 0, 0x10] + [0] * 6):
        dcase('pakdnext', _c, args=_args, pokes=_poz + _bits(_bs), note='bitmap ' + ''.join('%02X' % b for b in _bs))
    for _n in (0, 1, 3, 12):
        dcase('pakdnext', _c, args=_args, pokes=_poz + _bits([0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0x01]) + [(_cnt, 2, _n)],
              note='bitmap byte count %d' % _n)
    dcase('pakdnext', _c, args=_args, pokes=_poz + [(_o + 0x48, 4, 0)], note='no file image (+0x48 = 0)')
    # controller 2 / note 3: the slot table entry 0x80144030 + 0x304 * 2 + 0x28 * 3 gets the count
    dcase('pakdnext', _c, args=_args, pokes=_poz + _bits([0, 0x06, 0, 0]) + [(_o + 0x10, 1, 2), (_o + 0x11, 1, 3),
          (0x80144030 + 0x304 * 2 + 0x28 * 3 + 0x88, 2, 4)], note='controller 2 note 3, 4 bytes')
    # 0x800A1DD4 (a0 handle, a1 address, a2 length, t3 set): ranges below / inside / past the image, set and clear
    for _a1, _a2 in ((_buf, 1), (_buf + 0x20, 0x20), (_buf + 0x1F, 2), (_buf + 0x40, 0x100), (_buf + 0x8E0, 0x20),
                     (_buf + 0x10, 0x3F1), (_buf - 0x20, 0), (_buf + 0x20, 0), (_buf + 0x900, 0x20), (_buf + 0x900, 0x40),
                     (_buf + 0x123, 0x77)):
        for _set in (1, 0, 0x100):
            dcase('pakdmark', _c, args=[_HP, _a1, _a2, _set], pokes=_bits([0x5A, 0xA5, 0xFF, 0, 0x81, 0x3C, 0xC3, 0, 0xFF, 0x00, 0xFF]),
                  note='mark %X+%X set=%X' % (_a1 - _buf, _a2, _set))
# 0x800A1F18 track_data_decompress (the note flush; a2 = handle, mode at the caller's sp+4): same bases. osPfsReadWriteFile
# 0x8000AEC4 (SI hardware) is jumped to a 7-word routine in free RDRAM 0x807F3440 that returns the word at 0x807F3490 and
# then clears it (an error first, success on the retry) and records its offset / length arguments; the error callback
# *0x80144008 is pointed at a routine 0x807F3400 that copies the byte 0x807F3480 into the retry byte (*(sp+0x10)), clears
# 0x807F3480 and records its a0 / a1. Both routines run on both sides (the C port reaches them through pp_call).
_RW = [0x3C09807F, 0x8D223490, 0xAD203490, 0x8FAA0010, 0xAD2A3494, 0xAD2734A8, 0x03E00008, 0x00000000]
_CB = [0x3C09807F, 0x812A3480, 0x8FA80010, 0xA10A0000, 0xA1203480, 0xAD243484, 0xAD253488, 0x03E00008, 0x00000000]
_JRW = [(0x8000AEC4, 4, 0x081FCD10), (0x8000AEC8, 4, 0)]
_CODE = [(0x807F3440 + 4 * i, 4, w) for i, w in enumerate(_RW)] + [(0x807F3400 + 4 * i, 4, w) for i, w in enumerate(_CB)] + _JRW
for _c in _dcaps(0x800A2378)[:6:3]:
    _o = _cap32(_c, _HP)
    if not _o:
        continue
    _buf = _cap32(_c, _cap32(_c, _o + 0x48))
    _bm = _buf + 0x900
    _dirty = 0x80144030 + 0x85
    _base = _CODE + [(0x80144008, 4, 0x807F3400), (_dirty, 1, 1)]

    def _bits(bs):
        return [(_bm + i, 1, v) for i, v in enumerate(bs)]
    dcase('paktdd', _c, args=[0, 0], pokes=_base, note='no handle: 1')
    dcase('paktdd', _c, args=[_HP, 0], pokes=_base + [(_dirty, 1, 0)], note='note not dirty: 1')
    dcase('paktdd', _c, args=[_HP, 0], pokes=_base + _bits([0] * 9), note='dirty, bitmap clean: clears, 1')
    for _bs in ([0x01] + [0] * 8, [0x0F, 0, 0x30, 0, 0, 0, 0, 0, 0xC0], [0xFF] * 9):
        for _m in (0, 1):
            dcase('paktdd', _c, args=[_HP, _m], pokes=_base + _bits(_bs) + [(0x807F3490, 4, 0)],
                  note='runs %s written, mode %d' % (''.join('%02X' % b for b in _bs), _m))
    for _e in (1, 2, 5, 11, -1):
        for _m in (0, 1, 0x80):
            for _rt in (0, 1):
                dcase('paktdd', _c, args=[_HP, _m], pokes=_base + _bits([0x03, 0, 0, 0x80] + [0] * 5) + [(0x807F3490, 4, _e), (0x807F3480, 1, _rt)],
                      note='write error %d, mode %X, callback retry %d' % (_e, _m, _rt))
    # the status bytes the error path tests (record +6 no pak, +1 / +9), lock queue not yet created
    for _p6, _p1, _p9 in ((1, 0, 0), (0, 1, 0), (0, 1, 1), (0, 0, 1), (0, 0, 0)):
        dcase('paktdd', _c, args=[_HP, 0], pokes=_base + _bits([0x01] + [0] * 8) + [(0x807F3490, 4, 3), (0x80144036, 1, _p6),
              (0x80144031, 1, _p1), (0x80144039, 1, _p9), (0x80144030 + 0x74, 4, 0xA5A5A5A5)],
              note='write error 3, mode 0, record +6 %d +1 %d +9 %d' % (_p6, _p1, _p9))
    dcase('paktdd', _c, args=[_HP, 0], pokes=_base + _bits([0x01] + [0] * 8) + [(0x807F3490, 4, 4), (0x8011194C, 1, 0)],
          note='write error 4, lock queue not created')
    # controller 2 / note 1
    dcase('paktdd', _c, args=[_HP, 0], pokes=_base + _bits([0x10, 0]) + [(_o + 0x10, 1, 2), (_o + 0x11, 1, 1),
          (0x80144030 + 0x304 * 2 + 0x28 + 0x85, 1, 1), (0x80144030 + 0x304 * 2 + 0x28 + 0x88, 2, 2), (0x807F3490, 4, 0)],
          note='controller 2 note 1')
# 0x800DE20C save_settings (the modal pak message box; the error callback *0x80144008 of 0x800A1F18): the two real entry
# captures (dumps/m64-w2-ui/cap/stunt2|stunt3/save_settings_0, a0 0 / a1 3 from the flush's error path). control_settings
# 0x800DD4AC is jumped to a 15-word routine in free RDRAM 0x807F3500 that counts down the word 0x807F3580, sets the done
# byte (*a3) when it reaches 0 and records a0 / a1 / a2 / its fifth argument; osGetThreadPri 0x8000BE50 (7 or not),
# game_mode_handler 0x800C9AE0 and 0x800C813C (a frame of the game / its render) are stubbed, calls logged.
_W2C = _os.path.join(_os.path.dirname(_os.path.abspath(__file__)), '../../../dumps/m64-w2-ui/cap')
_CS = [0x3C09807F, 0x8D2A3580, 0x254AFFFF, 0xAD2A3580, 0xAD243584, 0xAD253588, 0xAD26358C, 0x8FAB0010, 0xAD2B3590,
       0x1D400003, 0x00000000, 0x240B0001, 0xA0EB0000, 0x03E00008, 0x00000000]
_SSC = [(0x807F3500 + 4 * i, 4, w) for i, w in enumerate(_CS)] + [(0x800DD4AC, 4, 0x081FCD40), (0x800DD4B0, 4, 0)]


def _sscase(sess, args, pokes, stubs, note):
    case('saveset', 'fx:x', args=args, pokes=pokes, stubs=stubs, note=note)
    out[-1] = out[-1].replace(d('fx:x'), '${DUMPS}/m64-w2-ui/cap/%s/save_settings_0.bin.gz' % sess, 1)


for _s in ('stunt2', 'stunt3'):
    if not _os.path.exists(_os.path.join(_W2C, _s, 'save_settings_0.bin.gz')):
        continue
    for _mode in (3, 10, 11, 12, 13, 2):
        for _n, _pri in ((1, 7), (3, 0), (2, 7)):
            _sscase(_s, [0, _mode, 0, 0, 0x807F35C0, 0x807F35C4, 0x30], _SSC + [(0x807F3580, 4, _n)],
                    ['8000BE50:%X/1' % _pri, '800C9AE0', '800C813C/2'], 'mode %d, done after %d polls, thread pri %d' % (_mode, _n, _pri))
    for _np in (0, 1, 2, 4):
        _sscase(_s, [1, 3, 0x11, 0x22, 0x807F35C0, 0x807F35C4, 0], _SSC + [(0x807F3580, 4, 2), (0x80151AD0, 2, _np)],
                ['8000BE50:7/1', '800C9AE0', '800C813C/2'], '%d players (view save / hide / restore per player)' % _np)
# the per-player view save / restore: 0x800A7428 jumped to a routine 0x807F3600 that fills its six outputs with values
# derived from the player index (its 7th argument), 0x800A7480 stubbed with its first six arguments logged, so the
# restore loop's reads of the six stack arrays are compared
_VS = [0x8FA80018, 0x25091230, 0xA4890000, 0x25094560, 0xA4A90000, 0x25090011, 0xA0C90000, 0x25090022, 0xA0E90000,
       0x8FAA0010, 0x25090033, 0xA1490000, 0x8FAA0014, 0x25090044, 0xA1490000, 0x03E00008, 0x00000000]
_VSC = [(0x807F3600 + 4 * i, 4, w) for i, w in enumerate(_VS)] + [(0x800A7428, 4, 0x081FCD80), (0x800A742C, 4, 0)]
for _s in ('stunt2', 'stunt3'):
    if not _os.path.exists(_os.path.join(_W2C, _s, 'save_settings_0.bin.gz')):
        continue
    for _np in (1, 2, 3, 4):
        _sscase(_s, [1, 12, 0, 0, 0x807F35C0, 0x807F35C4, 7], _SSC + _VSC + [(0x807F3580, 4, 1), (0x80151AD0, 2, _np)],
                ['8000BE50:0/1', '800C9AE0', '800C813C/2', '800A7480/6'], '%d players, view arrays filled, restores logged' % _np)
