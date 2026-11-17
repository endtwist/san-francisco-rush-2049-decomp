#!/usr/bin/env python3
"""empty.py — the EMPTY (verified) class (docs/056 sec. 9, owner decision 2026-11-11).

A registered function is EMPTY when ALL of:
  1. its ROM body is exactly `jr ra; nop` (0x03E00008, 0x00000000), read from the ROM file
     (boot segment linear, game image / overlays inflated: tools/census/romimg.py);
  2. its C port body is empty (the function that the registry entry's pp_info points at has
     no statement: only braces / comments / `(void)x;`), and the registry ret is 'v';
  3. no caller reads v0 / f0 after the call. Every `jal ADDR` in every code image (boot, game,
     ovl_a, ovl_b) is scanned: from the instruction after the jal's delay slot, every path
     (both branch outcomes, branch delay slots included, up to 400 instructions) until v0 / f0
     is overwritten; a read of v0 / f0 (incl. f1 in a double-format op) while live disqualifies.
     A later `jal` / `jalr` ends the path (callee clobbers v0 / f0; its delay slot is still
     scanned). A path reaching `jr ra` with v0 / f0 still live returns it: the caller's own
     call sites are then scanned the same way (recursively, depth 4). `j ADDR` (tail call)
     is a return of the caller as well. `jr` through another register (jump table) or an
     unknown caller start is UNKNOWN and disqualifies. The address taken as data (a 32-bit
     word in a data section or a lui/addiu|ori pair in code) means calls through a pointer
     that this scan cannot attribute: every `jalr` site is then scanned too, and any jalr site
     that reads v0 / f0 disqualifies all address-taken candidates (conservative).

  python3 tools/port/empty.py [--tsv FILE]   classify every registered function (wave 1 + wave 2)
  import: empty.classify(rows) -> {name: (status, reason)}  status EMPTY | DISQUALIFIED | -
"""
import json, os, re, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'census'))

JR_RA, NOP = 0x03E00008, 0x00000000
# code / data ranges of each image (tools/standalone/extract.py section maps)
BOOT_TEXT = [(0x80000400, 0x8000C980), (0x8000C990, 0x800277D0), (0x800277D0, 0x800278BC),
             (0x800278C4, 0x80027978), (0x80027980, 0x80027DD0), (0x8002C5E0, 0x8002C5FC)]
BOOT_DATA = [(0x8002AF80, 0x8002C5E0), (0x8002C5FC, 0x8002DDF0), (0x8002E440, 0x8002E8E0)]
IMAGES = {   # name: (text ranges, data ranges)
    'boot': (BOOT_TEXT, BOOT_DATA),
    'game': ([(0x80086A50, 0x8010FD80)], [(0x8010FD80, 0x801249F0)]),
    'ovl_a': ([(0x8038A400, 0x803AF978)], [(0x803AF978, 0x803B9A50)]),
    'ovl_b': ([(0x8038A400, 0x80393B34)], [(0x80393B34, 0x80394F70)]),
}
_MEM = None


def mem():
    """{image: (vram, bytes)} from the ROM file"""
    global _MEM
    if _MEM is None:
        import romimg
        r = romimg.rom()
        img = romimg.Image(r)
        _MEM = {'boot': img.segs[0], 'game': img.segs[1]}
        for k in ('a', 'b'):
            o, _ = romimg.inflate_at(r, img.ovl_rom[k])
            _MEM['ovl_' + k] = (romimg.OVL_VRAM, o)
    return _MEM


def word(image, a):
    v, b = mem()[image]
    o = a - v
    if o < 0 or o + 4 > len(b):
        return None
    return struct.unpack_from('>I', b, o)[0]


def image_of(a, origin=''):
    for n in ('boot', 'game'):
        if any(lo <= a < hi for lo, hi in IMAGES[n][0]):
            return [n]
    if 0x8038A400 <= a < 0x803BAE20:
        return ['ovl_b'] if origin == 'B' else ['ovl_a'] if origin == 'A' else ['ovl_a', 'ovl_b']
    return []


def is_likely(w):
    """branch-likely (delay slot annulled when not taken): beql bnel blezl bgtzl, regimm bltzl bgezl
    bltzall bgezall, bc1fl / bc1tl"""
    op, rs, rt = w >> 26, (w >> 21) & 31, (w >> 16) & 31
    if op in (0x14, 0x15, 0x16, 0x17):
        return True
    if op == 1:
        return rt in (0x02, 0x03, 0x12, 0x13)
    if op == 0x11 and rs == 8:
        return bool(rt & 2)
    return False


# ---- register access (the fields this check needs) -------------------------------------------
def access(w):
    """(gpr_read, gpr_write, fpr_read, fpr_write, kind, target) of one instruction word.
    kind: '' | 'br' (conditional branch, target) | 'j' | 'jal' | 'jr' | 'jalr' | 'ret'"""
    op, rs, rt, rd = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31
    fn, sh = w & 63, (w >> 6) & 31
    simm = (w & 0xFFFF) - 0x10000 if w & 0x8000 else (w & 0xFFFF)
    gr, gw, fr, fw = set(), set(), set(), set()
    kind, tgt = '', None
    if op == 0:
        if fn in (0, 2, 3):                       # sll srl sra
            gr |= {rt}; gw |= {rd}
        elif fn in (4, 6, 7):                     # sllv srlv srav
            gr |= {rs, rt}; gw |= {rd}
        elif fn == 8:                             # jr
            gr |= {rs}; kind = 'ret' if rs == 31 else 'jr'
        elif fn == 9:                             # jalr
            gr |= {rs}; gw |= {rd}; kind = 'jalr'
        elif fn in (0x10, 0x12):                  # mfhi mflo
            gw |= {rd}
        elif fn in (0x11, 0x13):                  # mthi mtlo
            gr |= {rs}
        elif fn in (0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F):   # mult/div (+ d variants)
            gr |= {rs, rt}
        elif fn in (0x0C, 0x0D, 0x0F):            # syscall break sync
            pass
        elif fn >= 0x30 and fn <= 0x36:           # traps
            gr |= {rs, rt}
        else:                                     # ALU rd = rs op rt
            gr |= {rs, rt}; gw |= {rd}
    elif op == 1:                                 # regimm branches
        gr |= {rs}; kind = 'br'
        if rt in (0x10, 0x11, 0x12, 0x13):
            gw |= {31}
    elif op in (2, 3):
        kind = 'j' if op == 2 else 'jal'
        tgt = 0x80000000 | ((w & 0x3FFFFFF) << 2)
        if op == 3:
            gw |= {31}
    elif op in (4, 5, 0x14, 0x15):
        gr |= {rs, rt}; kind = 'br'
    elif op in (6, 7, 0x16, 0x17):
        gr |= {rs}; kind = 'br'
    elif 8 <= op <= 0x0E or op in (0x18, 0x19):
        gr |= {rs}; gw |= {rt}
    elif op == 0x0F:
        gw |= {rt}
    elif op == 0x11:                              # COP1
        fmt, ft, fs, fd = rs, rt, rd, sh
        if fmt in (0, 1):                         # mfc1 dmfc1
            fr |= {fs}; gw |= {ft}
        elif fmt in (4, 5):                       # mtc1 dmtc1
            gr |= {ft}; fw |= {fs}
        elif fmt == 2:
            gw |= {ft}
        elif fmt == 6:
            gr |= {ft}
        elif fmt == 8:                            # bc1f / bc1t
            kind = 'br'
        elif fmt in (16, 17, 20, 21):             # S D W L
            dbl = fmt in (17, 21)
            src = {fs}
            if fn in (0, 1, 2, 3) or fn >= 0x30:
                src |= {ft}
            if dbl:
                src |= {r + 1 for r in src}
            fr |= src
            if fn < 0x30:
                fw |= {fd}
    elif op in (0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x37):   # loads
        gr |= {rs}; gw |= {rt}
    elif op in (0x28, 0x29, 0x2A, 0x2B, 0x2E, 0x3F):                      # stores
        gr |= {rs, rt}
    elif op in (0x31, 0x35):                      # lwc1 ldc1
        gr |= {rs}; fw |= {rt} | ({rt + 1} if op == 0x35 else set())
    elif op in (0x39, 0x3D):                      # swc1 sdc1
        gr |= {rs}; fr |= {rt} | ({rt + 1} if op == 0x3D else set())
    elif op == 0x2F:                              # cache
        gr |= {rs}
    if kind == 'br':
        tgt = None  # filled by the caller (needs pc)
    return gr, gw, fr, fw, kind, tgt, simm


V0, F0 = 2, {0, 1}


def text_words(image):
    v, b = mem()[image]
    for lo, hi in IMAGES[image][0]:
        for a in range(lo, hi, 4):
            o = a - v
            if 0 <= o and o + 4 <= len(b):
                yield a, struct.unpack_from('>I', b, o)[0]


_FUNCS = None


def func_starts():
    global _FUNCS
    if _FUNCS is None:
        s = set()
        for l in open(os.path.join(HERE, 'data', 'fninfo.tsv')):
            if l[:1] in '0123456789ABCDEF' and '\t' in l:
                s.add(int(l.split('\t')[0], 16))
        p = os.path.join(ROOT, 'SFRush2049-decomp', 'symbol_addrs.us.txt')
        if os.path.exists(p):
            for l in open(p):
                m = re.match(r'\s*\w+\s*=\s*0x([0-9A-Fa-f]+);\s*//.*type:func', l)
                if m:
                    s.add(int(m.group(1), 16))
        _FUNCS = sorted(s)
    return _FUNCS


def containing(a):
    import bisect
    f = func_starts()
    i = bisect.bisect_right(f, a) - 1
    return f[i] if i >= 0 else None


def scan_after(image, start, maxn=400):
    """paths from `start` with v0 / f0 live: 'read@PC' | 'unknown@PC' | 'return' (live at jr ra) | ''"""
    work = [(start, True, True)]
    seen = set()
    returns = False
    steps = 0
    while work:
        pc, lv, lf = work.pop()
        while lv or lf:
            if (pc, lv, lf) in seen:
                break
            seen.add((pc, lv, lf))
            steps += 1
            if steps > maxn * 8:
                return 'unknown@%08X(limit)' % pc
            w = word(image, pc)
            if w is None:
                return 'unknown@%08X' % pc
            gr, gw, fr, fw, kind, tgt, simm = access(w)
            if (lv and V0 in gr) or (lf and fr & F0):
                return 'read@%08X' % pc
            if kind in ('br', 'j', 'jal', 'jalr', 'jr', 'ret'):
                d = word(image, pc + 4)                 # delay slot
                dgr, dgw, dfr, dfw = access(d)[:4]
                if (lv and V0 in dgr) or (lf and dfr & F0):
                    return 'read@%08X' % (pc + 4)
                nv = lv and V0 not in dgw
                nf = lf and 0 not in dfw
                if kind == 'br':
                    t = pc + 4 + (simm << 2)
                    if w >> 16 == 0x1000:           # `b` = beq $zero, $zero: unconditional, no fall-through
                        pc, lv, lf = t, nv, nf
                        continue
                    work.append((t, nv, nf))
                    if is_likely(w):
                        # branch-likely: the delay slot is annulled on fall-through, so its
                        # v0 / f0 write does not happen on that path (its read was checked above:
                        # the taken path executes it)
                        pc += 8
                    else:
                        pc += 8; lv, lf = nv, nf
                    continue
                if kind == 'j':
                    if image_of(tgt) and tgt not in func_starts():
                        pc, lv, lf = tgt, nv, nf      # local jump
                        continue
                    if nv or nf:
                        returns = True              # tail call: the caller returns the callee's v0
                    break
                if kind in ('jal', 'jalr'):
                    break                           # callee clobbers v0 / f0
                if kind == 'ret':
                    if nv or nf:
                        returns = True
                    break
                return 'unknown@%08X(jr)' % pc
            if V0 in gw:
                lv = False
            if 0 in fw:
                lf = False
            pc += 4
    return 'return' if returns else ''


_CALLS = None


def call_sites():
    """{target: [(image, pc, 'jal'|'j')]} and the jalr sites per image"""
    global _CALLS
    if _CALLS is None:
        sites, jalr = {}, []
        for im in IMAGES:
            for a, w in text_words(im):
                op = w >> 26
                if op in (2, 3):
                    t = 0x80000000 | ((w & 0x3FFFFFF) << 2)
                    sites.setdefault(t, []).append((im, a, 'jal' if op == 3 else 'j'))
                elif op == 0 and (w & 63) == 9:
                    jalr.append((im, a))
        _CALLS = (sites, jalr)
    return _CALLS


def check_callers(target, origin='', depth=0, seen=None):
    """'' if no caller reads v0 / f0 (recursively through returns), else the reason"""
    seen = seen if seen is not None else set()
    if target in seen:
        return ''
    seen.add(target)
    sites, _ = call_sites()
    imgs = set(image_of(target, origin))
    for im, pc, kind in sites.get(target, []):
        if target >= 0x8038A400 and im not in imgs and im.startswith('ovl'):
            continue                                 # the other overlay's code at the same address
        if kind == 'jal':
            r = scan_after(im, pc + 8)
        else:
            r = 'return'                             # tail call from the caller
            if image_of(target) == [] or target not in func_starts():
                continue                             # a local jump into the function: not a call
        if r.startswith(('read', 'unknown')):
            return '%s %s site %08X: v0/f0 %s' % (kind, im, pc, r)
        if r == 'return':
            if depth >= 4:
                return '%s %s site %08X: v0/f0 live through 4 returns' % (kind, im, pc)
            f = containing(pc)
            if f is None:
                return '%s %s site %08X: caller start unknown' % (kind, im, pc)
            sub = check_callers(f, origin, depth + 1, seen)
            if sub:
                return 'via caller %08X (v0/f0 live at its return): %s' % (f, sub)
    return ''


_ADDR_TAKEN = None


def address_taken():
    """addresses used as data: data words + lui/addiu|ori pairs in code"""
    global _ADDR_TAKEN
    if _ADDR_TAKEN is None:
        s = set()
        for im, (txt, dat) in IMAGES.items():
            v, b = mem()[im]
            for lo, hi in dat:
                for a in range(lo, hi, 4):
                    o = a - v
                    if 0 <= o and o + 4 <= len(b):
                        s.add(struct.unpack_from('>I', b, o)[0])
            hi_of = {}
            for a, w in text_words(im):
                op, rs, rt = w >> 26, (w >> 21) & 31, (w >> 16) & 31
                if op == 0x0F:
                    hi_of[rt] = (w & 0xFFFF) << 16
                elif op in (0x09, 0x0D) and rs in hi_of:
                    lo16 = w & 0xFFFF
                    val = (hi_of[rs] + (lo16 - 0x10000 if (op == 9 and lo16 & 0x8000) else lo16)) & 0xFFFFFFFF
                    s.add(val)
        _ADDR_TAKEN = s
    return _ADDR_TAKEN


_JALR_READS = None


def jalr_reads():
    global _JALR_READS
    if _JALR_READS is None:
        out = []
        for im, pc in call_sites()[1]:
            r = scan_after(im, pc + 8)
            if r.startswith(('read', 'unknown')):
                out.append('%s %08X %s' % (im, pc, r))
        _JALR_READS = out
    return _JALR_READS


# ---- C side -------------------------------------------------------------------------------------
_SRC = None


def info_sources():
    """{name: (file, cfunc, ret)} from every `PPPortInfo pp_info_NAME = { "...", addr, sig, ret, .., thunk` and its thunk"""
    global _SRC
    if _SRC is None:
        _SRC = {}
        # game/ keeps one copy of each port (docs/133; the generated draft of an overridden function is gone), so
        # every .c file of the tree is read; the validation-only ports (<sub>/unshipped/) last, so a production
        # port wins over an unshipped draft of the same name
        files = []
        for dp, dns, fs in os.walk(os.path.join(ROOT, 'game')):
            dns[:] = sorted(d for d in dns if d not in ('fixtures', '__pycache__'))
            files += [os.path.join(dp, f) for f in sorted(fs) if f.endswith('.c')]
        files.sort(key=lambda p: ('/unshipped/' in p, p))
        for p in files:
            try:
                s = open(p, errors='replace').read()
            except OSError:
                continue
            for m in re.finditer(r"PPPortInfo pp_info_(\w+)\s*=\s*\{\s*\"[^\"]*\",\s*0x([0-9A-Fa-f]+)u?,\s*\"([^\"]*)\",\s*'(.)',\s*\d+,\s*(\w+)", s):
                _SRC.setdefault(m.group(1), (p, m.group(5), m.group(4), int(m.group(2), 16), s))
    return _SRC


def body_of(src, fname):
    m = re.search(r'^[^\n;]*\b%s\s*\([^;{]*\)\s*\{' % re.escape(fname), src, re.M)
    if not m:
        return None
    i, dep = m.end() - 1, 0
    for j in range(i, len(src)):
        if src[j] == '{':
            dep += 1
        elif src[j] == '}':
            dep -= 1
            if dep == 0:
                return src[i + 1:j]
    return None


def c_empty(name):
    """(empty?, reason)"""
    e = info_sources().get(name)
    if not e:
        return False, 'no registry source'
    p, thunk, ret, addr, src = e
    if ret != 'v':
        return False, "registry ret '%s'" % ret
    tb = body_of(src, thunk)
    if tb is None:
        return False, 'thunk not found'
    calls = re.findall(r'\b(pp_\w+)\s*\(', re.sub(r'memset\([^)]*\)', '', tb))
    calls = [c for c in calls if not c.startswith('pp_thunk')]
    if len(calls) != 1:
        return False, 'thunk does not call one port function'
    b = body_of(src, calls[0])
    if b is None:
        return False, 'port function %s not found' % calls[0]
    b = re.sub(r'/\*.*?\*/', '', b, flags=re.S)
    b = re.sub(r'//[^\n]*', '', b)
    b = re.sub(r'\(void\)\s*\w+\s*;', '', b)
    b = re.sub(r'[\s{};]', '', b)
    return (b == '', 'C body not empty' if b else '')


def classify(rows):
    """{name: (status, reason)} for rows with an addr; status EMPTY / DISQUALIFIED (jr ra; nop but
    excluded) / '-' (not a jr-ra-nop body)"""
    res = {}
    at = None
    for r in rows:
        n, a = r['name'], r.get('addr') or ''
        if not a:
            e = info_sources().get(n)
            if not e:
                continue
            a = '0x%08X' % e[3]
        a = int(a, 16)
        origin = ''
        ims = image_of(a, origin)
        if not ims or not all(word(im, a) == JR_RA and word(im, a + 4) == NOP for im in ims):
            res[n] = ('-', '')
            continue
        ok, why = c_empty(n)
        if not ok:
            res[n] = ('DISQUALIFIED', why)
            continue
        why = check_callers(a, origin)
        if not why and a in (at if at is not None else address_taken()) and a not in NOT_CALL_TARGET:
            at = address_taken()
            jr = jalr_reads()
            if jr:
                why = 'address taken (pointer calls) and %d jalr sites read v0/f0 (e.g. %s)' % (len(jr), jr[0])
        res[n] = ('DISQUALIFIED', why) if why else ('EMPTY', '')
    return res


# Batch 15 (docs/106 sec. 3): addresses that are taken as data but are provably never a call target, so the
# address-taken rule (every jalr site is scanned) does not apply. Each entry lists every use (scratchpad scan of
# data words + lui/addiu|ori pairs in all images, the same scan as address_taken()).
NOT_CALL_TARGET = {
    0x8038A400: 'the overlay load base (start of both overlay images): its only 7 address-taken uses are lui/addiu|ori '
                'pairs in the game image, 0x800A0F9C/0x800A0FA0, 0x800A12FC/0x800A1300, 0x800C8FE4/0x800C8FE8, '
                '0x800C90A0/0x800C90A4 (a1 of the heap free 0x80095FD8: the overlay buffer is released) and '
                '0x800A1270/0x800A129C, 0x800A1368/0x800A1394, 0x800C9028/0x800C903C (s0 = destination of '
                'game_load_overlay 0x800A11E4); no data word holds it, so no pointer call can reach it',
}

# Hand ports (the hand adapter registries, game/*/*_adapters.c) that report.py does not list (no registry row): checked here with
# the same rules, written to data/hand_empty.tsv (committed; tools/coverage/reachmap.py reads it). Entries:
# (image, addr, origin, C source of the port, C function the registry thunk calls).
HAND = [('ovl2', 0x8038A400, 'B', 'game/battle/src/battle_core.c', 'b_8038A400')]


def classify_hand():
    out = []
    for image, a, origin, src, fn in HAND:
        ims = image_of(a, origin)
        if not ims or not all(word(im, a) == JR_RA and word(im, a + 4) == NOP for im in ims):
            out.append((image, a, 'DISQUALIFIED', 'ROM body is not jr ra; nop'))
            continue
        b = body_of(open(os.path.join(ROOT, src)).read(), fn)
        if b is None:
            out.append((image, a, 'DISQUALIFIED', 'C function %s not found in %s' % (fn, src)))
            continue
        b = re.sub(r'/\*.*?\*/|//[^\n]*|\(void\)\s*\w+\s*;|[\s{};]', '', b, flags=re.S)
        if b:
            out.append((image, a, 'DISQUALIFIED', 'C body of %s not empty' % fn))
            continue
        why = check_callers(a, origin)
        note = ''
        if not why and a in address_taken():
            if a in NOT_CALL_TARGET:
                note = 'address taken, never a call target: ' + NOT_CALL_TARGET[a]
            else:
                jr = jalr_reads()
                if jr:
                    why = 'address taken (pointer calls) and %d jalr sites read v0/f0 (e.g. %s)' % (len(jr), jr[0])
        out.append((image, a, 'DISQUALIFIED' if why else 'EMPTY',
                    why or ('ROM jr ra; nop, C body of %s (%s) empty, no caller reads v0/f0%s' % (fn, src, '; ' + note if note else ''))))
    p = os.path.join(HERE, 'data', 'hand_empty.tsv')
    with open(p, 'w') as f:
        f.write('# GENERATED by tools/port/empty.py --hand (docs/056 sec. 9 EMPTY rule for hand ports without a report row; docs/106)\n')
        f.write('image\taddr\tstatus\treason\n')
        for image, a, s, w in out:
            f.write('%s\t0x%08X\t%s\t%s\n' % (image, a, s, w))
    for o in out:
        print('%s 0x%08X %s %s' % (o[0], o[1], o[2], o[3]))
    print('written %s' % p)


def main():
    if '--hand' in sys.argv:
        return classify_hand()
    import report
    rows, _, _ = report.collect()
    res = classify(rows)
    e = sorted(n for n, (s, _) in res.items() if s == 'EMPTY')
    d = sorted((n, w) for n, (s, w) in res.items() if s == 'DISQUALIFIED')
    print('jr-ra-nop registered functions: %d | EMPTY (verified) %d | disqualified %d' % (len(e) + len(d), len(e), len(d)))
    for n, w in d:
        print('  DISQUALIFIED %-28s %s' % (n, w))
    if '--tsv' in sys.argv:
        p = sys.argv[sys.argv.index('--tsv') + 1]
        with open(p, 'w') as f:
            f.write('name\tstatus\treason\n')
            for n, (s, w) in sorted(res.items()):
                if s != '-':
                    f.write('%s\t%s\t%s\n' % (n, s, w))
        print('written %s' % p)


if __name__ == '__main__':
    main()
