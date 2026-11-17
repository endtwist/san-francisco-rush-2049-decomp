# gen_cases_fe10_c4.py — cases of the cleanup lane C4 hand ports in game/frontend/fe10_ptpak.c; exec'd by
# gen_cases_fe10.py (helpers case / d / out of that file).
#
# 0x800A2D4C track_process_main (the pak note open / create). Base: the real emulator entry capture of the PAK CREATE
# session (dumps/b15F/emu/pakcreate/cap/f800A2D4C_0: controller 0, the note name "RUSH2049AABC" at 0x80031BC0, ext "P"
# 0x801211E0, size 0x810, company 0x3544, game 'NRUE'; the pak lock queue 0x801497D0 holds its token). The three libultra
# Controller Pak calls reach the SI (they block in mipsi) and are jumped, on both sides, to small routines poked into
# free RDRAM (the C port reaches them through pp_call -> the ROM copy):
#   osPfsAllocateFile 0x8000A970 -> 0x807F3A00: returns the scripted words 0x807F3490, 0x807F3494, 0x807F3498 one per
#     call (then 0), writes *file_no = 0x807F34A0 on success, logs a0 / a1 / a2 / the size, copies the 16 name and 4 ext
#     bytes it gets (pak font codes made by 0x800A150C in the caller's frame) to 0x807F3500 / 0x807F3510, counts calls;
#   osPfsFileState 0x8000A520 -> 0x807F3B00: returns 0x807F3590 then 0x807F3594 (then 0), writes the state's file size
#     0x807F35A0 then 0x807F35A4 (then 0), logs a0 / a1 / a2, counts calls;
#   osPfsFreeBlocks 0x8000B240 (SI) is stubbed with its arguments logged; the note delete 0x800A2680 (SI) -> 0x807F3D00:
#     logs its handle, counts calls, and when the byte 0x807F3487 is set clears 0x8011194C (the re-lock after it);
# the pak error callback *0x80144008 -> 0x807F3C00: writes the retry bytes 0x807F3480, 0x807F3481, 0x807F3482 one per call
#   into *(sp+0x10), logs a0..a3, the stack words +0x14 / +0x18 and the controller byte 0x8011EAE8 it is called
#   under, counts calls, and when the byte 0x807F3483 is set
#   clears the lock-created flag 0x8011194C (so the re-lock creates the queue again: its first-use arm).
# Designed: every error code the map 0x800A1E94 turns into 3 (no-pak class, callback message 0), 8 (note exists: the slot
# search), 6 (bad data: retry refused) or others; the record's status byte +1; retry / no retry; the slot table (a slot of
# the same name / ext / game / company, each field differing), the controller's open-note list (the node to delete, absent,
# empty); osPfsFileState errors and the zero-size answer; other controllers, sizes and codes.
def _asm(org, prog):
    """tiny MIPS assembler: prog = list of (mnemonic, operands...) or 'label:' strings"""
    R = {'zero': 0, 'at': 1, 'v0': 2, 'v1': 3, 'a0': 4, 'a1': 5, 'a2': 6, 'a3': 7, 't0': 8, 't1': 9, 't2': 10, 't3': 11,
         't4': 12, 't5': 13, 't6': 14, 't7': 15, 'sp': 29, 'ra': 31}
    lab, pc = {}, org
    for x in prog:
        if isinstance(x, str):
            lab[x[:-1]] = pc
        else:
            pc += 4
    ws, pc = [], org
    I = {'lui': 0x0F, 'addiu': 0x09, 'slti': 0x0A, 'lw': 0x23, 'sw': 0x2B, 'lb': 0x20, 'lbu': 0x24, 'sb': 0x28}
    for x in prog:
        if isinstance(x, str):
            continue
        m = x[0]
        if m == 'nop':
            w = 0
        elif m == 'jr':
            w = R[x[1]] << 21 | 8
        elif m == 'addu':
            w = R[x[2]] << 21 | R[x[3]] << 16 | R[x[1]] << 11 | 0x21
        elif m == 'lui':
            w = 0x0F << 26 | R[x[1]] << 16 | (x[2] & 0xFFFF)
        elif m in ('addiu', 'slti'):
            w = I[m] << 26 | R[x[2]] << 21 | R[x[1]] << 16 | (x[3] & 0xFFFF)
        elif m in ('lw', 'sw', 'lb', 'lbu', 'sb'):
            w = I[m] << 26 | R[x[3]] << 21 | R[x[1]] << 16 | (x[2] & 0xFFFF)
        elif m in ('beq', 'bne'):
            w = (4 if m == 'beq' else 5) << 26 | R[x[1]] << 21 | R[x[2]] << 16 | (((lab[x[3]] - pc - 4) >> 2) & 0xFFFF)
        else:
            raise ValueError(m)
        ws.append(w)
        pc += 4
    return [(org + 4 * i, 4, w) for i, w in enumerate(ws)]


def _jmp(at, to):
    return [(at, 4, 0x08000000 | ((to >> 2) & 0x3FFFFFF)), (at + 4, 4, 0)]


_ALLOC = _asm(0x807F3A00, [
    ('lui', 't1', 0x807F), ('lw', 'v0', 0x3490, 't1'), ('lw', 't2', 0x3494, 't1'), ('sw', 't2', 0x3490, 't1'),
    ('lw', 't2', 0x3498, 't1'), ('sw', 't2', 0x3494, 't1'), ('sw', 'zero', 0x3498, 't1'),
    ('bne', 'v0', 'zero', 'nofno'), ('nop',), ('lw', 't3', 0x18, 'sp'), ('lw', 't2', 0x34A0, 't1'), ('sw', 't2', 0, 't3'),
    'nofno:', ('sw', 'a0', 0x34B0, 't1'), ('sw', 'a1', 0x34B4, 't1'), ('sw', 'a2', 0x34B8, 't1'), ('lw', 't2', 0x14, 'sp'),
    ('sw', 't2', 0x34BC, 't1'), ('lw', 't2', 0x34C0, 't1'), ('addiu', 't2', 't2', 1), ('sw', 't2', 0x34C0, 't1'),
    ('addiu', 't4', 'zero', 0),
    'cp:', ('addu', 't5', 'a3', 't4'), ('lbu', 't6', 0, 't5'), ('addu', 't5', 't1', 't4'), ('sb', 't6', 0x3500, 't5'),
    ('addiu', 't4', 't4', 1), ('slti', 'at', 't4', 16), ('bne', 'at', 'zero', 'cp'), ('nop',),
    ('lw', 't5', 0x10, 'sp'), ('lbu', 't6', 0, 't5'), ('sb', 't6', 0x3510, 't1'), ('lbu', 't6', 1, 't5'), ('sb', 't6', 0x3511, 't1'),
    ('lbu', 't6', 2, 't5'), ('sb', 't6', 0x3512, 't1'), ('lbu', 't6', 3, 't5'), ('sb', 't6', 0x3513, 't1'),
    ('jr', 'ra'), ('nop',)])
_FSTATE = _asm(0x807F3B00, [
    ('lui', 't1', 0x807F), ('lw', 'v0', 0x3590, 't1'), ('lw', 't2', 0x3594, 't1'), ('sw', 't2', 0x3590, 't1'),
    ('sw', 'zero', 0x3594, 't1'), ('lw', 't2', 0x35A0, 't1'), ('sw', 't2', 0, 'a2'), ('lw', 't2', 0x35A4, 't1'),
    ('sw', 't2', 0x35A0, 't1'), ('sw', 'zero', 0x35A4, 't1'), ('sw', 'a0', 0x35B0, 't1'), ('sw', 'a1', 0x35B4, 't1'),
    ('sw', 'a2', 0x35B8, 't1'), ('lw', 't2', 0x35C0, 't1'), ('addiu', 't2', 't2', 1), ('sw', 't2', 0x35C0, 't1'),
    ('jr', 'ra'), ('nop',)])
_CBR = _asm(0x807F3C00, [
    ('lui', 't1', 0x807F), ('lbu', 't2', 0x3480, 't1'), ('lw', 't3', 0x10, 'sp'), ('sb', 't2', 0, 't3'),
    ('lbu', 't2', 0x3481, 't1'), ('sb', 't2', 0x3480, 't1'), ('lbu', 't2', 0x3482, 't1'), ('sb', 't2', 0x3481, 't1'),
    ('sb', 'zero', 0x3482, 't1'), ('sw', 'a0', 0x3600, 't1'), ('sw', 'a1', 0x3604, 't1'), ('sw', 'a2', 0x3608, 't1'),
    ('sw', 'a3', 0x360C, 't1'), ('lw', 't2', 0x14, 'sp'), ('sw', 't2', 0x3610, 't1'), ('lw', 't2', 0x18, 'sp'),
    ('sw', 't2', 0x3614, 't1'), ('lw', 't2', 0x3618, 't1'), ('addiu', 't2', 't2', 1), ('sw', 't2', 0x3618, 't1'),
    ('lui', 't3', 0x8012), ('lbu', 't2', -0x1518, 't3'), ('sb', 't2', 0x361B, 't1'),
    ('lbu', 't2', 0x3483, 't1'), ('beq', 't2', 'zero', 'out'), ('nop',), ('lui', 't3', 0x8011), ('sb', 'zero', 0x194C, 't3'),
    'out:', ('jr', 'ra'), ('nop',)])
_DEL = _asm(0x807F3D00, [
    ('lui', 't1', 0x807F), ('sw', 'a0', 0x361C, 't1'), ('lw', 't2', 0x3620, 't1'), ('addiu', 't2', 't2', 1),
    ('sw', 't2', 0x3620, 't1'), ('lbu', 't2', 0x3487, 't1'), ('beq', 't2', 'zero', 'out'), ('nop',), ('lui', 't3', 0x8011),
    ('sb', 'zero', 0x194C, 't3'), 'out:', ('jr', 'ra'), ('nop',)])
_TPM_CODE = _ALLOC + _FSTATE + _CBR + _DEL + _jmp(0x8000A970, 0x807F3A00) + _jmp(0x8000A520, 0x807F3B00) + \
    _jmp(0x800A2680, 0x807F3D00) + [(0x80144008, 4, 0x807F3C00)]
_TPM_STUBS = ['8000B240:0/2']
_TPM_CAP = '${DUMPS}/b15F/emu/pakcreate/cap/f800A2D4C_0.bin.gz'
_TPM_ARGS = [0, 0x80031BC0, 0x801211E0, 0x810, 0x3544, 0x4E525545]
import os as _os4
_TPM_OK = _os4.path.exists(_os4.path.join(_os4.path.dirname(_os4.path.abspath(__file__)), '../../../dumps/b15F/emu/pakcreate/cap/f800A2D4C_0.bin.gz'))


def _tpm(pokes, note, args=None, stubs=None, alloc=(0,), fno=3, fst=(0,), fsz=(0x900,), retry=(), unq=0, delq=0):
    q = list(_TPM_CODE)
    al = list(alloc) + [0] * (3 - len(alloc))
    q += [(0x807F3490 + 4 * i, 4, v) for i, v in enumerate(al[:3])] + [(0x807F34A0, 4, fno)]
    fs = list(fst) + [0] * (2 - len(fst))
    fz = list(fsz) + [0] * (2 - len(fsz))
    q += [(0x807F3590 + 4 * i, 4, v) for i, v in enumerate(fs[:2])] + [(0x807F35A0 + 4 * i, 4, v) for i, v in enumerate(fz[:2])]
    rt = list(retry) + [0] * (3 - len(retry))
    q += [(0x807F3480 + i, 1, v) for i, v in enumerate(rt[:3])] + [(0x807F3483, 1, unq), (0x807F3487, 1, delq)]
    case('tpm', 'fx:x', args=args or _TPM_ARGS, pokes=q + list(pokes), stubs=(stubs or []) + _TPM_STUBS, note=note)
    out[-1] = out[-1].replace(d('fx:x'), _TPM_CAP, 1)


def _str(a, bs, n):
    bs = bs + bytes(n - len(bs))
    return [(a + i, 1, b) for i, b in enumerate(bs[:n])]


_REC = 0x80144030
_SLOT = lambda c, k: _REC + 0x304 * c + 0x28 * k


def _slotname(c, k, name=b'\x2b\x2e\x2c\x21\x12\x10\x14\x19\x1a\x1a\x1b\x1c', ext=b'\x29', game=0x4E525545, comp=0x3544):
    s = _SLOT(c, k)
    return _str(s + 0x9A, name, 16) + _str(s + 0x96, ext, 4) + [(s + 0x90, 4, game), (s + 0x94, 2, comp)]


if _TPM_OK:
    # allocated at once, the open path (note numbers, sizes: the bitmap byte count and the image size rounding)
    _tpm([], 'allocated, note 3, size 0x900')
    for _fno, _sz in ((0, 0x810), (15, 1), (7, 0x20), (1, 0x21), (2, 0x7FE0), (5, 0x100)):
        _tpm(_slotname(0, _fno), 'allocated, note %d, size 0x%X, slot name / ext kept' % (_fno, _sz), fno=_fno, fsz=(_sz,))
    _tpm([(0x8011194C, 1, 0)], 'lock queue not created at entry')
    for _c in (1, 2, 3):
        _tpm([], 'controller %d' % _c, args=[_c] + _TPM_ARGS[1:])
    for _sz in (0, 0xFF, 0x100, 0x101, 0x7F01):
        _tpm([], 'size argument 0x%X' % _sz, args=_TPM_ARGS[:3] + [_sz] + _TPM_ARGS[4:])
    _tpm([], 'company 0x13544 (masked to 16 bits for the allocate)', args=_TPM_ARGS[:4] + [0x13544, 0x4E525545])
    # osPfsAllocateFile errors: every map class, status byte +1, retry / not
    for _e in (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, -1):
        for _p1 in (0, 1):
            for _rt in (0, 1):
                _tpm([(_REC + 1, 1, _p1)], 'allocate error %d, record +1 %d, retry %d' % (_e, _p1, _rt), alloc=(_e,), retry=(_rt,))
    _tpm([(_REC + 1, 1, 1)], 'allocate error 4 twice then ok, retry twice', alloc=(4, 4), retry=(1, 1))
    _tpm([(_REC + 1, 1, 1)], 'allocate error 4, callback clears the lock flag, retry', alloc=(4,), retry=(1,), unq=1)
    _tpm([(_REC + 1, 1, 0)], 'allocate error 2 (class 3), callback clears the lock flag, no retry', alloc=(2,), retry=(0,), unq=1)
    # note exists (error 9 -> 8) with retry: the slot search
    _tpm([(_REC + 1, 1, 1)], 'exists, retry, no slot matches -> allocate again', alloc=(9,), retry=(1,))
    _tpm([(_REC + 1, 1, 1)], 'exists, retry, no slot matches, exists again, no retry', alloc=(9, 9), retry=(1, 0))
    for _k in (0, 4, 15):
        _tpm([(_REC + 1, 1, 1)] + _slotname(0, _k), 'exists, retry, slot %d matches, open list empty' % _k, alloc=(9,), retry=(1,))
    # the field tests of the search, each differing in one field
    for _nm, _f in ((dict(name=b'\x2b\x2e\x2c\x21\x12\x10\x14\x19\x1a\x1a\x1b\x1d'), 'name'), (dict(ext=b'\x2a'), 'ext'),
                    (dict(game=0x4E525546), 'game'), (dict(comp=0x3545), 'company')):
        _tpm([(_REC + 1, 1, 1)] + _slotname(0, 2, **_nm), 'exists, retry, slot 2 differs in %s' % _f, alloc=(9,), retry=(1,))
    _tpm([(_REC + 1, 1, 1)] + _slotname(0, 2), 'exists, retry, slot 2 matches but company arg has high bits', alloc=(9,),
         retry=(1,), args=_TPM_ARGS[:4] + [0x13544, 0x4E525545])
    # the open-note list of controller 0 (0x80144D68): node -> object (+0x11 note), object word 0 -> next node
    _N = [(0x807F3800, 4, 0x807F3810), (0x807F3810, 4, 0x807F3840), (0x807F3810 + 0x11, 1, 1),
          (0x807F3840, 4, 0x807F3850), (0x807F3850, 4, 0), (0x807F3850 + 0x11, 1, 2)]
    for _k, _w in ((1, 'first node'), (2, 'second node'), (3, 'absent')):
        _tpm([(_REC + 1, 1, 1), (0x80144D68, 4, 0x807F3800)] + _N + _slotname(0, _k), 'exists, slot %d matches, open list: %s' % (_k, _w),
             alloc=(9,), retry=(1,))
    _tpm([(_REC + 1, 1, 1), (0x80144D68, 4, 0x807F3800)] + _N + _slotname(0, 2), 'exists, slot 2 matches, the delete clears the lock flag',
         alloc=(9,), retry=(1,), delq=1)
    _tpm([(_REC + 1, 1, 1), (0x80144D68, 4, 0x807F3800)] + _N + _slotname(0, 2), 'exists, slot 2 matches, callback clears the lock flag',
         alloc=(9,), retry=(1,), unq=1)
    # error 7 / 8 -> 6 (retry refused) with / without the retry byte
    for _e in (7, 8):
        _tpm([(_REC + 1, 1, 1)], 'error %d (class 6), retry byte set: cleared' % _e, alloc=(_e,), retry=(1,))
    # osPfsFileState: an error, a zero size, the status byte, retry / not
    for _fe, _fz in ((5, 0x900), (0, 0), (-1, 0x40)):
        for _p1 in (0, 1):
            for _rt in (0, 1):
                _tpm([(_REC + 1, 1, _p1)], 'file state %d size 0x%X, record +1 %d, retry %d' % (_fe, _fz, _p1, _rt),
                     fst=(_fe,), fsz=(_fz, 0x900), retry=(_rt,))
    _tpm([(_REC + 1, 1, 1)], 'file state error, callback clears the lock flag, retry', fst=(4,), fsz=(0x900, 0x900), retry=(1,), unq=1)
    _tpm([(_REC + 1, 1, 1)], 'file state error then zero size, retry twice', fst=(4, 0), fsz=(0x900, 0), retry=(1, 1))

    # second round (mutation survivors of the first set): the same paths on controller 2 (its record 0x80144638, its
    # open-note list 0x80144D88), the node object / slot bytes the open path clears poisoned first, the search's field
    # tests with an open node for the slot (the delete shows which slot matched), a match only past the 16 slots, the
    # zero-size answer next to a non-zero game code (+0x90), a full 16-character slot name followed by a non-zero byte
    _R2 = _REC + 0x304 * 2
    _A2 = [2] + _TPM_ARGS[1:]
    _N2 = [(0x807F3900, 4, 0x807F3910), (0x807F3910, 4, 0), (0x807F3910 + 0x11, 1, 2)]
    for _e, _rt in ((4, 1), (2, 0), (9, 1), (7, 1)):
        _tpm([(_R2 + 1, 1, 1), (0x80144D88, 4, 0x807F3900)] + _N2 + _slotname(2, 2), 'controller 2: allocate error %d, retry %d' % (_e, _rt),
             args=_A2, alloc=(_e,), retry=(_rt,))
    _tpm([(_R2 + 1, 1, 0)], 'controller 2: allocate error 4, record +1 clear', args=_A2, alloc=(4,), retry=(1,))
    _tpm([(_R2 + 1, 1, 1)], 'controller 2: file state error, retry', args=_A2, fst=(5,), fsz=(0x900, 0x900), retry=(1,))
    _tpm([(_R2 + 1, 1, 0), (_SLOT(2, 3) + 0x90, 1, 0x4E)], 'controller 2: file state zero size, game code byte set', args=_A2,
         fst=(0,), fsz=(0,))
    _tpm([(_REC + 1, 1, 0), (_SLOT(0, 3) + 0x90, 1, 0x4E)], 'file state zero size, game code byte set, record +1 clear', fsz=(0,))
    _tpm([(_REC + 1, 1, 1), (_SLOT(0, 3) + 0x90, 1, 0x4E)], 'file state zero size, game code byte set, retry', fsz=(0, 0), retry=(1, 0))
    _OBJ = 0x80146074          # the free node 0x80144D5C's object in the capture
    _tpm([(_OBJ + 8, 4, 0xA5A5A5A5), (_OBJ + 0xC, 4, 0x5A5A5A5A), (_SLOT(0, 3) + 0x84, 1, 0xFF), (_SLOT(0, 3) + 0x85, 1, 0xFE),
          (_SLOT(0, 3) + 0x86, 1, 0xFD), (_SLOT(0, 3) + 0x88, 2, 0xFFFF)] + _str(_SLOT(0, 3) + 0x9A, bytes(range(0x1A, 0x2A)), 16) +
         [(_SLOT(0, 4) + 0x82, 1, 0x2B)], 'open: node object / slot bytes poisoned, 16-character slot name')
    for _nm, _f in ((dict(name=b'\x2b\x2e\x2c\x21\x12\x10\x14\x19\x1a\x1a\x1b\x1d'), 'name'), (dict(ext=b'\x2a'), 'ext'),
                    (dict(game=0x4E525546), 'game'), (dict(comp=0x3545), 'company')):
        _tpm([(_REC + 1, 1, 1), (0x80144D68, 4, 0x807F3800)] + _N + _slotname(0, 2, **_nm),
             'exists, retry, slot 2 differs in %s, open node for slot 2' % _f, alloc=(9, 9), retry=(1, 0))
    _tpm([(_REC + 1, 1, 1)] + _slotname(0, 16), 'exists, retry, a match only at "slot 16" (past the table)', alloc=(9, 9), retry=(1, 0))

# 0x800C7818 draw_speedometer (the settings / profile note check and repair; implicit interface: handle in fp, the repair
# flag in the caller's outgoing word sp+4). No session enters it (references/hud-and-minimap.md: a blind spot). Designed state on the same real
# capture (main image, the option defaults 0x80146108 / 0x8014611D, the language byte 0x8014978C): a note handle
# 0x807F4000 -> object 0x807F4010 (+0x2C -> 0x807F4040 -> the 0x810-byte image 0x807F5000, +8 the pak handle
# 0x80144D5C), the image filled with a fixed pseudo-random pattern, version byte +0xC = 0x10 and every block / table entry
# given its correct sum (the sum of 0x800B466C: per byte b, by b & 7: v - b, v | b, v & b, v ^ b, v * b, v / b, else v + b),
# then single blocks / entries spoiled. The pak writer 0x800A2504 and the note delete 0x800A2680 (SI) are stubbed with
# their arguments logged; the option setter 0x800B4818, 0x800C77C4, 0x800C760C (and its setters) and the checksum run.
def _cks(bs):
    v = 0
    for b in bs:
        k = b & 7
        v = (v - b if k == 0 else v | b if k == 1 else v & b if k == 2 else v ^ b if k == 3 else v * b if k == 4 else
             v // b if k == 5 else v + b) & 0xFFFFFFFF
    return v


_DSP_BLK = [(0, 0x18), (0x1C, 0x15), (0x38, 0xB), (0x48, 0x10), (0x5C, 0xC), (0x6C, 0x10), (0x80, 8)]
for _off, _st, _lim in ((0x8C, 0x60, 0x240), (0x50C, 0x40, 0x100), (0x60C, 0xC, 0x60), (0x66C, 0x18, 0x18), (0x684, 0x1C, 0x70),
                        (0x6F4, 0x4C, 0x4C), (0x740, 0x10, 0xD0)):
    for _i in range(0, _lim, _st):
        _DSP_BLK.append((_off + _i, _st - 4))


def _dsp_image(seed=1, per=1):
    # the image starts zero (free RDRAM; a run of zero bytes sums to 0); `per` pseudo-random bytes per block (a case
    # line holds about 150 pokes), the version byte, then every block's sum
    x, im = seed, bytearray(0x810)
    for o, n in _DSP_BLK:
        for _ in range(per):
            x = (x * 1103515245 + 12345) & 0x7FFFFFFF
            im[o + 4 + (x >> 8) % n] = (x >> 16) & 0xFF or 0x5A
    im[0xC] = 0x10
    for o, n in _DSP_BLK:
        im[o:o + 4] = _cks(im[o + 4:o + 4 + n]).to_bytes(4, 'big')
    return im


_DSP_IMG = 0x807F5000


def _dsp(im, rep, note, extra=()):
    q = [(0x807F4000, 4, 0x807F4010), (0x807F4010 + 0x2C, 4, 0x807F4040), (0x807F4040, 4, _DSP_IMG), (0x807F4010 + 8, 4, 0x80144D5C)]
    for i in range(0, len(im), 4):
        w = im[i:i + 4]
        nz = [k for k in range(4) if w[k]]
        if len(nz) == 1:
            q.append((_DSP_IMG + i + nz[0], 1, w[nz[0]]))
        elif nz:
            q.append((_DSP_IMG + i, 4, int.from_bytes(w, 'big')))
    q += list(extra)
    case('dsp', 'fx:x', args=[0x807F4000, rep], pokes=q, stubs=['800A2504/3', '800A2680/1'], note=note)
    out[-1] = out[-1].replace(d('fx:x'), _TPM_CAP, 1)


if _TPM_OK:
    for _rep in (0, 1):
        _dsp(_dsp_image(), _rep, 'image sound, repair %d' % _rep)
        _im = _dsp_image()
        _im[0xC] = 0x11
        _dsp(_im, _rep, 'version byte 0x11, repair %d' % _rep)
        for _o, _n in _DSP_BLK:
            _im = _dsp_image()
            _im[_o + 4 + _n - 1] ^= 0x5A
            _dsp(_im, _rep, 'block +0x%X spoiled, repair %d' % (_o, _rep))
        _im = _dsp_image()
        for _o, _n in _DSP_BLK:
            _im[_o + 3] ^= 0xFF
        _dsp(_im, _rep, 'every block spoiled, repair %d' % _rep, extra=[(0x8014978C, 1, 7)])
    _im = _dsp_image(seed=99)
    _dsp(_im, 1, 'second image, repair 1')
    _im[0x22] ^= 1
    _im[0x4D] ^= 1
    _dsp(_im, 1, 'second image, options + block +0x48 spoiled, language byte 0x13', extra=[(0x8014978C, 1, 0x13)])
