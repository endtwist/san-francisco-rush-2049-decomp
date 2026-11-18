#!/usr/bin/env python3
"""tools/native/audit_c_build.py -- builds tools/native/address_audit_c.tsv and .md (lane S1-audit-c).

  python3 tools/native/audit_c_build.py [--tsv OUT.tsv] [--md OUT.md]

Rows come from four sources:
  manual   audit_c_manual.py: findings written after reading the code
  detector the pattern detectors of audit_c_detect.py, grouped per function (literal addresses, registry calls by ROM
           address, record-stride indexing, emulated stack frames, DL / segment words in the host renderer)
  trace    facts from the recorder tables: reads no traced store ever wrote, overlapping field widths
  (the Car array extent and heap-block facts go to the .md)
Every row carries the source line, whether the recorded sessions reach it, and the native replacement.
"""
import argparse, collections, glob, gzip, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import audit_c_scan as S
import audit_c_detect as D
import audit_c_trace as T
import audit_c_manual as MAN

ROOT = S.ROOT
GAME = os.path.join(ROOT, 'game')
HOST_FILES = re.compile(r'^(render/rdl_[a-z_]+\.c|track/(track_collision|track_render|track_mem)\.c|physics/(physics_host|helpers|test_physics)\.c|track/test_(collision|render)\.c|physics/physai_adapters\.c|render/render_adapters\.c)$')
TEST_FILES = re.compile(r'(^|/)test_[^/]*\.c$')

CAT_ORDER = ['addr-order', 'addr-identity', 'addr-key', 'addr-code', 'addr-data',
             'ptr-diff', 'ptr-mask', 'ptr-region', 'ptr-stride',
             'oor',
             'pun-width', 'pun-endian', 'pun-float',
             'prior-unwritten', 'prior-zero', 'prior-stale', 'alloc-order',
             'dma-load', 'dma-cache', 'seg-kseg', 'seg-dl', 'gfx-task',
             'stack-local', 'stack-spill', 'stack-uninit', 'sync-lock']
RISK = {  # default: does a naive native conversion change behaviour (H), need care (M), or is mechanical (L)
    'addr-order': 'M', 'addr-identity': 'L', 'addr-key': 'M', 'addr-code': 'M', 'addr-data': 'L',
    'ptr-diff': 'M', 'ptr-mask': 'M', 'ptr-region': 'M', 'ptr-stride': 'L',
    'oor': 'H', 'pun-width': 'M', 'pun-endian': 'M', 'pun-float': 'M',
    'prior-unwritten': 'M', 'prior-zero': 'M', 'prior-stale': 'M', 'alloc-order': 'H',
    'dma-load': 'M', 'dma-cache': 'L', 'seg-kseg': 'M', 'seg-dl': 'M', 'gfx-task': 'M',
    'stack-local': 'L', 'stack-spill': 'L', 'stack-uninit': 'M', 'sync-lock': 'M'}
STRIDE_NAME = {2056: 'Car (cars[], 6 used)', 952: 'CarData (game_car[])', 68: 'scene node (models[])', 88: 'prim/poly record (prim_pool[200])',
               152: 'View camera block', 124: 'StuntTrick', 120: 'StuntScore', 772: 'PakState', 80: 'Checkpoint / AI row',
               64: '64-byte record', 56: '56-byte record', 48: '48-byte record (xform / ObjectModel)', 44: '44-byte record',
               36: '36-byte record', 60: '60-byte record'}


def load_functions():
    funcs = {}
    for d in S.SLICE:
        for p in sorted(glob.glob(os.path.join(GAME, d, '*.c')) + glob.glob(os.path.join(GAME, d, '*.h'))):
            fs, raw = S.parse_functions(p)
            rel = os.path.relpath(p, GAME)
            funcs[rel] = (fs, raw.split('\n'))
    return funcs


FUNCS = load_functions()


def load_names():
    nm = {}
    try:
        for l in open(os.path.join(ROOT, 'tools/refactor/state_map.tsv')):
            if l.startswith('#') or l.startswith('addr'):
                continue
            x = l.rstrip('\n').split('\t')
            if len(x) > 6 and x[6] and not x[6].startswith(('unk_', 'arr_')):
                a = x[0].split('+')[0]
                if a.startswith('0x'):
                    nm.setdefault(int(a, 16), x[6])
        for l in open(os.path.join(ROOT, 'tools/refactor/data/arrays.tsv')):
            if l.startswith('#') or l.startswith('base'):
                continue
            x = l.rstrip('\n').split('\t')
            if len(x) > 3 and x[0].startswith('0x') and x[3]:
                nm[int(x[0], 16)] = x[3]
    except OSError:
        pass
    return nm


NAMES = load_names()


def lit_name(lit):
    n = NAMES.get(int(lit, 16))
    return '%s [%s]' % (lit, n) if n else lit
ROM2 = T.rom_map()
_sessions = None


def fn_sessions():
    global _sessions
    if _sessions is None:
        _sessions = {}
        with gzip.open(os.path.join(T.DATA, 'access_trace.tsv.gz'), 'rt') as f:
            next(f)
            for l in f:
                x = l.rstrip('\n').split('\t')
                fn = int(x[0], 16)
                s = int(x[6])
                if s > _sessions.get(fn, 0):
                    _sessions[fn] = s
    return _sessions


def func_at(file, line):
    fs = FUNCS[file][0]
    best = None
    for f in fs:
        if f['start'] <= line <= f['end']:
            if best is None or (f['end'] - f['start']) < (best['end'] - best['start']):
                best = f
    return best


def file_sessions(file):
    best = 0
    for rom, items in ROM2.items():
        if any(fl == file for fl, nm in items):
            best = max(best, fn_sessions().get(rom, 0))
    return best


def seen(file, line, fn):
    if TEST_FILES.search(file):
        return 'no (test harness, not part of the game)'
    if HOST_FILES.match(file):
        return 'host code (no recorder); %s' % ('runs in the production build' if not TEST_FILES.search(file) else 'test')
    v = T.site_executed(file, line, slack=2)
    ss = file_sessions(file)
    if v:
        return 'yes: %d recorded accesses at the line; the file ran in up to %d/22 sessions' % (v, ss)
    if fn is not None:
        n, tot = T.func_sites(file, fn['start'], fn['end'])
        if n:
            return 'function ran (%d accesses; the file ran in up to %d/22 sessions); no recorded access at this line' % (tot, ss)
    if ss:
        return 'file ran in up to %d/22 sessions; no recorded access in this function' % ss
    return 'no recorded access (function not reached in the 22 sessions, or no memory access)'


def srcline(file, line):
    ls = FUNCS[file][1]
    if 1 <= line <= len(ls):
        return re.sub(r'\s+', ' ', ls[line - 1]).strip()[:170]
    return ''


def clean(s):
    return re.sub(r'[\t\r\n]+', ' ', str(s)).strip()


ROWS = []


def add(file, line, cat, relies, repl, basis, risk=None, func=None):
    fn = func_at(file, line)
    name = func or (fn['name'] if fn else '(file scope)')
    ROWS.append(dict(file=file, function=name, line=line, category=cat, risk=risk or RISK[cat], basis=basis,
                     seen=seen(file, line, fn), relies=clean(relies), repl=clean(repl), src=srcline(file, line)))


# ------------------------------------------------------------------ manual
def do_manual():
    for (file, line, cat, relies, repl, func) in MAN.M:
        add(file, line, cat, relies, repl, 'manual', func=func)


# ------------------------------------------------------------------ detector rows
def regclass(a):
    r = T.region(a)
    return r


def do_detector(cands):
    manual_fn = collections.defaultdict(set)
    for r in ROWS:
        manual_fn[(r['file'], r['function'])].add(r['category'])
    by = collections.defaultdict(list)
    for c in cands:
        by[c['det']].append(c)

    # -- stack frames: one row per function with an emulated frame
    frames = {}
    for file, (fs, lines) in FUNCS.items():
        if TEST_FILES.search(file):
            continue
        for f in fs:
            txt = '\n'.join(f['body'])
            m = re.search(r'PP_FRAME(_ROM)?\(\s*(\w+)\s*,\s*(\w+)\s*\)', txt)
            if m:
                frames[(file, f['name'])] = (f, m.group(3), m.group(1) is not None, m.group(2))
    esc = collections.defaultdict(set)
    unw = collections.defaultdict(set)
    for c in by['stack_escape']:
        esc[(c['file'], c['func'])].add(c['off'])
    for c in by['stack_read_unwritten']:
        unw[(c['file'], c['func'])].add(c['off'])
    for (file, name), (f, size, rom, var) in sorted(frames.items()):
        if 'stack-local' in manual_fn[(file, name)]:
            continue
        e = sorted(esc.get((file, name), []))
        u = sorted(unw.get((file, name), []))
        pf = [i for i, l in enumerate(f['body']) if 'PP_FRAME' in l]
        line = f['body_start'] + (pf[0] if pf else 0)
        rel = 'emulated stack frame of %s bytes (%s)%s' % (size, 'PP_FRAME_ROM: frame also validated against ROM callees' if rom else 'PP_FRAME',
                                                           '; slot offsets passed to callees as out-parameter addresses: %s' % ','.join(map(str, e)) if e else '')
        cat = 'stack-local'
        repl = 'real locals (arrays/structs) in place of fp slots; address-of-local passed to callees becomes &local'
        if u:
            rel += '; slots read in this function with no store in it (written by a callee through the pointer): %s' % ','.join(map(str, u))
        add(file, line, cat, rel, repl, 'detector')

    # -- registry calls by ROM address: code addresses as values
    grp = collections.defaultdict(list)
    for c in by['call_rom']:
        grp[(c['file'], c['func'])].append(c)
    for (file, name), L in sorted(grp.items()):
        tg = sorted({c['target'] for c in L})
        add(file, L[0]['line'], 'addr-code',
            'calls %d ROM function(s) by address through the registry (pp_call_*): %s' % (len(L), ', '.join(tg)),
            'direct C calls of the named functions (the registry and format strings go away); the callee list must become declarations',
            'detector', func=name)

    # -- literal addresses outside an accessor: pointers to globals, tables, strings, code
    callee_lines = {(c['file'], c['func'], c['line']) for c in by['call_rom']}
    grp = collections.defaultdict(lambda: collections.defaultdict(list))
    for c in by['lit']:
        a = int(c['lit'], 16)
        if len(c['lines']) == 1 and re.search(r'(?:pp_call_[a-z]|CALL[0-9N])\(\s*' + c['lit'][2:] + r'u?\b', c['text'], re.I):
            continue  # the call target itself: reported by the addr-code (call_rom) row
        if a in (0x80000000, 0x80800000):
            continue
        reg = T.region(a)
        grp[(c['file'], c['func'])][reg].append(c)
    REPL = {
        'game-code': 'direct call / function pointer (enum for stored callbacks); no code address as data',
        'boot-code': 'direct call to the libultra/libc equivalent; no code address as data',
        'game-data': 'typed const table / string literal / named global (&obj); no raw address',
        'boot-data': 'typed const table / named global (&obj)',
        'game-bss': 'named global or array element (&obj, &table[i]); pointer-typed parameter',
        'boot-bss': 'named global (&obj); for RSP task buffers see gfx-task rows',
        'os-low': 'named OS global',
        'heap': 'pointer to the object/allocation; no fixed heap address',
        'overlay': 'overlay areas disappear; named globals',
        'outside': 'named object'}
    for (file, name), d in sorted(grp.items()):
        for reg, L in sorted(d.items()):
            lits = sorted({c['lit'] for c in L})
            cat = 'addr-code' if reg in ('game-code', 'boot-code') else 'addr-data'
            if cat == 'addr-data' and 'addr-data' in manual_fn[(file, name)] and False:
                pass
            add(file, L[0]['line'], cat,
                '%d literal %s address(es) used as values (passed, stored or used as a table base): %s%s' % (
                    len(lits), reg, ', '.join(lit_name(x) for x in lits[:12]), ' ...' if len(lits) > 12 else ''),
                REPL.get(reg, 'named object'), 'detector', func=name)

    # -- record-stride indexing / walking
    grp = collections.defaultdict(lambda: collections.defaultdict(list))
    for c in by['stride_index'] + by['stride_step']:
        if TEST_FILES.search(c['file']):
            continue
        grp[(c['file'], c['func'])][c['stride']].append(c['line'])
    for (file, name), d in sorted(grp.items()):
        for stride, ls in sorted(d.items()):
            if stride < 36:
                continue
            nm = STRIDE_NAME.get(stride, '%d-byte record' % stride)
            add(file, min(ls), 'ptr-stride',
                'records of %d bytes (stride matches: %s) addressed as base + index * %d (%d sites%s)' % (stride, nm, stride, len(ls),
                                                                                       ', lines ' + ','.join(map(str, sorted(set(ls))[:8])) if ls else ''),
                'array indexing (records[i]); the stride constant is sizeof(Record), asserted against the ROM size',
                'detector', func=name)

    # -- locks and thread stops around state updates
    LOCKS = {0x801461D0: 'display/graphics lock queue', 0x80152770: 'heap lock queue', 0x80142728: 'sound command lock queue',
             0x80034840: 'sim thread (id 5, entry 0x800E7808)', 0x8002E998: 'thread at 0x8002E998'}
    for file, (fs, lines) in sorted(FUNCS.items()):
        if TEST_FILES.search(file) or file.startswith('render/rdl_'):
            continue
        for f in fs:
            if f['name'].startswith('pp_thunk'):
                continue
            body = '\n'.join(f['body'])
            acq = re.findall(r'osRecvMesg\(\s*(?:pp_ai\()?(0x8[0-9A-Fa-f]{7})u?\)?\s*,\s*(?:pp_ai\()?0\)?\s*,\s*(?:pp_ai\()?1\)?', body)
            stp = re.findall(r'osStopThread\(\s*(0x8[0-9A-Fa-f]{7})', body)
            if not acq and not stp:
                continue
            ln = None
            for i, l in enumerate(f['body']):
                if 'osRecvMesg' in l or 'osStopThread' in l:
                    ln = f['body_start'] + i
                    break
            parts = []
            for a in sorted(set(int(x, 16) for x in acq)):
                parts.append('takes %s (blocking osRecvMesg ... osSendMesg pair)' % LOCKS.get(a, '0x%08X' % a))
            for a in sorted(set(int(x, 16) for x in stp)):
                parts.append('stops %s for the duration of the update (osStopThread ... osStartThread)' % LOCKS.get(a, '0x%08X' % a))
            add(file, ln, 'sync-lock',
                '; '.join(parts) + ': the state it updates is shared with another thread and the update is made atomic by the lock / thread stop',
                'explicit mutex or a handoff (double buffer / snapshot) between the sim, game and render threads; with a single-threaded native build the lock disappears but the update order must stay (the other thread must see the state either before or after, never half)',
                'detector', func=f['name'])

    # -- host renderer: segment / KSEG0 masks (rdl_*), grouped per function
    grp = collections.defaultdict(list)
    manual_lines = {(r['file'], r['line']) for r in ROWS}
    for c in by['seg']:
        if re.match(r'render/rdl_', c['file']) and (c['file'], c['line']) not in manual_lines:
            grp[(c['file'], c['func'])].append(c)
    for (file, name), L in sorted(grp.items()):
        lits = sorted({x for c in L for x in c['lits']})
        add(file, L[0]['line'], 'seg-kseg',
            'host display-list code masks/ORs address words: %s (%d lines): 24-bit offsets with the segment/KSEG0 byte stripped or re-added' % (', '.join(lits), len(L)),
            'one DL address encoding (arena offsets + segment id); no 0x80000000 tagging or masking by value',
            'detector', func=name)


# ------------------------------------------------------------------ trace rows
def do_trace():
    rm = ROM2
    nw = T.never_written(rm)
    manual_fn = {(r['file'], r['function']) for r in ROWS if r['category'] == 'prior-unwritten'}
    # a ROM address can belong to more than one file (static helper copies): rows go to the file's first function
    for (file, rom), e in sorted(nw.items()):
        rc = collections.Counter(T.region(a) for a in e['addrs'])
        fs = FUNCS[file][0]
        pp = [f for f in fs if not f['name'].startswith('pp_thunk')]
        names = {nm for fl, nm in rm.get(rom, []) if fl == file and nm}
        pick = [f for f in pp if f['name'] in names or f['name'] in {'pp_' + n for n in names}]
        f0 = pick[0] if pick else (max(pp, key=lambda f: f['end'] - f['start']) if pp else (fs[0] if fs else None))
        if f0 is None:
            continue
        line = f0['start']
        parts = []
        for reg in ('game-bss', 'boot-bss', 'heap', 'boot-data'):
            ad = sorted(a for a in e['addrs'] if T.region(a) == reg)
            if not ad:
                continue
            if reg == 'game-bss' and (file, f0['name']) in manual_fn:
                continue
            if file in ('ai/race_stats_commit_mode2.c', 'physics/attract_state_run.c', 'render/video_options_screen.c') and reg == 'game-bss':
                continue
            if reg == 'game-bss':
                add(file, line, 'prior-unwritten',
                    'reads %d BSS byte-range(s) that no traced store (any function, 22 sessions) wrote: %s; every recorded read saw the zero-initialised BSS value (other code paths may write them)' % (
                        len(ad), ', '.join('0x%08X' % a for a in ad[:8])),
                    'zero-initialised state member; initialise at game/race start so the zero is explicit', 'trace', func=None)
            elif reg == 'heap':
                add(file, line, 'prior-unwritten',
                    'reads %d heap address(es) %s..%s with no traced store: bytes written by the resource loader (inflate/DMA, untraced), i.e. loaded model/text/display-list data' % (
                        len(ad), '0x%08X' % ad[0], '0x%08X' % ad[-1]),
                    'typed arrays/structs filled by the native loader; the reader indexes them, never assumes a layout from a raw buffer', 'trace')
            elif reg == 'boot-data':
                add(file, line, 'prior-unwritten',
                    'reads %d boot .data address(es) never written by a traced store (%s): static initial values of the boot data (video size 0x8002AFC0.., viewport table 0x8002AFC8.., tables)' % (
                        len(ad), ', '.join('0x%08X' % a for a in ad[:5])),
                    'initialised global with the same default (const initialiser); first write must precede any behaviour that depends on a changed value', 'trace')
        n = rc.get('game-data', 0)
        if n:
            ad = sorted(a for a in e['addrs'] if T.region(a) == 'game-data')
            add(file, line, 'prior-unwritten',
                'reads %d game .data/.rodata byte-ranges (0x%08X..0x%08X) that no traced store ever wrote: constants (float tables, curves, type tables) or defaults with ROM initial values' % (n, ad[0], ad[-1]),
                'const arrays / static initialisers with the same values (extracted data tables); not state', 'trace', risk='L')


def do_pun():
    st = {}
    rows = []
    byt = collections.defaultdict(list)
    prefix = tuple(d + '/' for d in S.SLICE)
    with gzip.open(os.path.join(T.DATA, 'record_layouts_sites.tsv.gz'), 'rt') as f:
        next(f)
        for l in f:
            x = l.rstrip('\n').split('\t')
            w, k = x[2].split(':')
            sites = [s for s in x[5].split(',') if s.startswith(prefix)]
            if sites:
                byt[x[0]].append((int(x[1]), int(w), k, sites))
    seen_pairs = set()
    for t, L in sorted(byt.items()):
        L.sort()
        for i in range(len(L)):
            for j in range(i + 1, len(L)):
                a, b = L[i], L[j]
                if b[0] >= a[0] + a[1]:
                    break
                if a[0] == b[0] and a[1] == b[1] and (a[2] == b[2] or {a[2], b[2]} <= {'u', 's'}):
                    continue
                if (a[2], b[2]) == ('s', 'u') and a[0] == b[0] and a[1] == b[1]:
                    continue
                fa, la = a[3][0].rsplit(':', 1)
                fb, lb = b[3][0].rsplit(':', 1)
                key = (fa, la, fb, lb)
                if key in seen_pairs:
                    continue
                seen_pairs.add(key)
                if fa not in FUNCS:
                    continue
                kind = 'same offset, different kind' if (a[0] == b[0] and a[1] == b[1]) else ('same offset, different widths' if a[0] == b[0] else 'overlapping fields')
                merged = t.endswith('+*') or t.startswith(('Car+', 'ghost', 'hud_options', 'track+', 'music+', 'CarData+'))
                add(fa, int(la), 'pun-width',
                    'record type %s (from pointer_types/record_layouts): %s: +%d width %d%s here, +%d width %d%s at %s:%s%s' % (
                        t, kind, a[0], a[1], a[2], b[0], b[1], b[2], fb, lb,
                        '; "%s" is a merged pointer type (one pointer variable walks several record kinds), so this may be two different records and not a union' % t if merged else ''),
                    'one named field per offset and one type per field; where two sites really read the same bytes as different types use an explicit union or conversion',
                    'trace', risk='L' if merged else 'M')


# ------------------------------------------------------------------ output
def write(tsv, md, cands=None, inv=None):
    ROWS.sort(key=lambda r: (r['file'], r['line'], r['category']))
    seen_keys = set()
    out = []
    for r in ROWS:
        if TEST_FILES.search(r['file']):
            continue  # test harnesses are not game code
        key = (r['file'], r['function'], r['line'], r['category'], r['basis'], r['relies'][:60])
        if key in seen_keys:
            continue
        seen_keys.add(key)
        out.append(r)
    for i, r in enumerate(out, 1):
        r['id'] = 'C%04d' % i
    cols = ['id', 'file', 'function', 'line', 'category', 'risk', 'basis', 'seen_in_22_sessions', 'relies_on', 'native_replacement', 'source_line']
    with open(tsv, 'w') as f:
        f.write('\t'.join(cols) + '\n')
        for r in out:
            f.write('\t'.join([r['id'], r['file'], r['function'], str(r['line']), r['category'], r['risk'], r['basis'], r['seen'], r['relies'], r['repl'], r['src']]) + '\n')
    if md:
        write_md(md, out, cands or [], inv or [])
    return out


def reach(r):
    s = r['seen']
    if s.startswith('yes'):
        return 'line'
    if s.startswith('function ran') or s.startswith('file ran'):
        return 'func'
    if s.startswith('host'):
        return 'host'
    if s.startswith('no (test'):
        return 'test'
    return 'none'


DESC = {
    'addr-order': 'ordering compare of addresses', 'addr-identity': 'address / pointer equality used as object identity',
    'addr-key': 'address or handle used as key, index source or stored in an integer field', 'addr-code': 'code (function) address used as a value',
    'addr-data': 'address of a global / table / string / heap object passed or stored', 'ptr-diff': 'pointer difference',
    'ptr-mask': 'mask or bit use on an address-sized word', 'ptr-region': 'range / containment test on addresses', 'ptr-stride': 'record-stride walk or index across records',
    'oor': 'access outside the record or array', 'pun-width': 'same bytes accessed with different widths or types', 'pun-endian': 'sub-word access of a stored word or byte-order dependence',
    'pun-float': 'float bits passed or assembled as integers', 'prior-unwritten': 'reads of bytes no traced store ever wrote',
    'prior-zero': 'assumes zeroed / reset memory', 'prior-stale': 'reads stale, freed or leftover contents', 'alloc-order': 'allocator order, fixed-address allocation or free-space dependence',
    'dma-load': 'DMA / inflate / resource load or relocation of loaded data', 'dma-cache': 'cache operations', 'seg-kseg': 'KSEG0 / physical / segment masks on address words',
    'seg-dl': 'address words inside display lists', 'gfx-task': 'RSP task record with RDRAM / ROM addresses', 'stack-local': 'emulated stack frame used as locals / out-parameters',
    'stack-spill': 'spill into the caller frame', 'stack-uninit': 'read of an uninitialised stack slot', 'sync-lock': 'lock or thread stop that makes a state update atomic'}


def read_txt(name, default=''):
    p = os.path.join(HERE, name)
    return open(p).read() if os.path.exists(p) else default


def write_md(path, out, cands, inv):
    cnt = collections.Counter(r['category'] for r in out)
    byreach = collections.defaultdict(collections.Counter)
    byrisk = collections.defaultdict(collections.Counter)
    bydir = collections.defaultdict(collections.Counter)
    for r in out:
        byreach[r['category']][reach(r)] += 1
        byrisk[r['category']][r['risk']] += 1
        bydir[r['file'].split('/')[0]][r['category']] += 1
    nfunc = len(inv)
    nthunk = sum(1 for f in inv if f['name'].startswith('pp_thunk'))
    nacc = sum(f['naccs'] for f in inv)
    nlines = nfiles_c = nfiles_h = 0
    for d in S.SLICE:
        for p in glob.glob(os.path.join(GAME, d, '*.c')):
            nfiles_c += 1
            nlines += sum(1 for _ in open(p, errors='replace'))
        for p in glob.glob(os.path.join(GAME, d, '*.h')):
            nfiles_h += 1
            nlines += sum(1 for _ in open(p, errors='replace'))
    dc = collections.Counter(c['det'] for c in cands)
    nraw = len(T.raw_rows())
    L = []
    w = L.append
    w('# Address and memory-image audit, lane S1-audit-c')
    w('')
    w('Slice: `game/physics/`, `game/cars/`, `game/ai/`, `game/camera/`, `game/render/`, `game/track/` (top-level `.c` and `.h`; the `test/`, `tools/`, `fixtures/` and `upstream/` subdirectories are not game code and are not scanned).')
    w('Rows: `tools/native/address_audit_c.tsv` (%d rows). Regenerate with `python3 tools/native/audit_c_build.py`.' % len(out))
    w('')
    w('This is the result of reading the code and the 22-session recorder tables for one question: where does game behaviour depend on an N64 address or on the contents of the memory image, so that a native-struct conversion would change behaviour if it only replaced the accessors. `game/` is not changed.')
    w('')
    w('## What was scanned')
    w('')
    w('| Measure | Count |')
    w('|---|---|')
    w('| source files (.c / .h) | %d / %d (294 production .c files per `tools/refactor/rtree.py`; 3 `test_*.c` files are test harnesses) |' % (nfiles_c, nfiles_h))
    w('| source lines | %d |' % nlines)
    w('| functions found (of which %d are `pp_thunk_*` wrappers) | %d |' % (nthunk, nfunc))
    w('| static memory-accessor sites (pp_ld/pp_st, LDW/STW-style macros, LDR/STR) | %d |' % nacc)
    w('| recorder site rows reaching this slice (`site_trace_raw`) | %d |' % nraw)
    w('| recorded sessions | 22 |')
    w('| candidate hits from the pattern detectors | %d |' % len(cands))
    w('| audit rows | %d |' % len(out))
    w('')
    w('## Method')
    w('')
    w('1. A parser (`audit_c_scan.py`) splits every file into functions and every function into accessor calls with their address expressions. A pointer variable is any name used as the first term of an address expression.')
    w('2. Detectors (`audit_c_detect.py`) flag ordering / equality / difference / mask uses of pointer variables, segment and alignment mask literals, literal RDRAM addresses outside an accessor, registry calls by ROM address, stores of addresses into memory, 32-bit loads compared with non-literals, record-stride indexing, emulated stack-frame use, overlapping accesses to one base, `osRecvMesg` / `osStopThread` sections, and allocator calls. Hit counts: ' + ', '.join('%s %d' % (k, v) for k, v in sorted(dc.items(), key=lambda x: -x[1])) + '.')
    w('3. Every hit of the value-use groups (order, eq, diff, mask, cmp32, store_ptr_var, store_lit_addr, seg, rand, dma, alloc, pun_same_expr, pun_overlap) was read in its source context. Real ones became manual rows (`audit_c_manual.py`, written after reading the code); the rest are under "Reviewed and excluded". The literal-address, stride, stack-frame, call-by-ROM-address and lock groups are mechanical and give one row per function and kind.')
    w('4. The recorder tables (`audit_c_trace.py`) give: whether a row is reached in the 22 sessions (per-site access counts, per-function session counts), reads of bytes that no traced store ever wrote, field-width overlaps (`record_layouts_sites`), and heap allocation extents (`site_trace_raw`: allocating port and size per recorded address).')
    w('')
    w('Limits of the evidence:')
    w('')
    w('- The recorder keeps up to 16 distinct addresses per source site and no event order. It can say "ever written" and "ever read", not "read before the first write". Shadow-stack accesses are aggregated without addresses, so stack-slot reads cannot be matched to slot writes from traces; that analysis is static only.')
    w('- Host code (the `rdl_*` display-list interpreter, `track_collision`, `track_render`, `track_mem`, `physics_host`, `helpers`, the adapters) does not use `pp_ld`/`pp_st`, so it has no recorder rows. Its rows say "host code".')
    w('- Resource loading (inflate, DMA of overlays and resources) writes memory without traced stores, so heap bytes that are read but never written are loaded data, not uninitialised memory.')
    w('')
    w('## Counts by category')
    w('')
    w('Reach: **line** = a recorded accessor at or within two lines of the row ran in the sessions; **func** = the function ran but no recorded access at the line; **host** = host code, not recorded; **none** = no recorded access in the function (not reached, or no memory access).')
    w('Risk: H = a naive conversion changes behaviour; M = needs care or a defined rule; L = mechanical.')
    w('')
    w('| Category | What | Rows | line | func | host | none | H | M | L |')
    w('|---|---|---|---|---|---|---|---|---|---|')
    tot = collections.Counter()
    for c in CAT_ORDER:
        n = cnt.get(c, 0)
        rr = byreach[c]
        kk = byrisk[c]
        w('| %s | %s | %d | %d | %d | %d | %d | %d | %d | %d |' % (c, DESC[c], n, rr['line'], rr['func'], rr['host'], rr['none'] + rr['test'], kk['H'], kk['M'], kk['L']))
        tot.update(dict(n=n, line=rr['line'], func=rr['func'], host=rr['host'], none=rr['none'] + rr['test'], H=kk['H'], M=kk['M'], L=kk['L']))
    w('| **total** | | %d | %d | %d | %d | %d | %d | %d | %d |' % (tot['n'], tot['line'], tot['func'], tot['host'], tot['none'], tot['H'], tot['M'], tot['L']))
    w('')
    w('By directory (rows):')
    w('')
    w('| Directory | rows | most frequent categories |')
    w('|---|---|---|')
    for d in S.SLICE:
        c = bydir[d]
        top = ', '.join('%s %d' % (k, v) for k, v in c.most_common(5))
        w('| %s | %d | %s |' % (d, sum(c.values()), top))
    w('')
    w('Basis of the rows: ' + ', '.join('%s %d' % (k, v) for k, v in collections.Counter(r['basis'] for r in out).most_common()) + '. `manual` = read and written by hand; `detector` = pattern hit, one row per function and kind; `trace` = from the recorder tables.')
    w('')
    ex = read_txt('audit_c_md_excluded.txt', '')
    have = {r['file'] for r in out}
    prod = sorted(os.path.relpath(p, GAME) for d in S.SLICE for p in glob.glob(os.path.join(GAME, d, '*.c')) if not TEST_FILES.search(p))
    clean = [f for f in prod if f not in have]
    w('## Files with no row')
    w('')
    w('%d of the %d production `.c` files have no row because no detector hit them: they use named globals and pointer parameters through typed accessors, with no literal address used as a value, no record-stride walk, no frame and no recorded never-written read. Nine were also read by hand in this pass and nothing was found: `movcoll_body_set`, `camera_list_clear`, `visual_objects_update`, `scene_node_create_for_views`, `visual_part_show_set`, `results_stats_commit_by_mode`, `road_graph_nearest`, `scene_node_reparent`, `scene_node_orient_place`.' % (len(clean), len(prod)))
    w('')
    w(', '.join('`%s`' % f for f in clean))
    w('')
    w(read_txt('audit_c_md_findings.txt'))
    w(read_txt('audit_c_md_rules.txt'))
    w(read_txt('audit_c_md_trace.txt'))
    w(ex % dict(order=dc['order'], eq=dc['eq'], diff=dc['diff'], mask=dc['mask'], seg=dc['seg'], rand=dc['rand'], dma=dc['dma'], cmp32=dc['cmp32'],
                store_ptr_var=dc['store_ptr_var'], store_lit_addr=dc['store_lit_addr'], pun_same=dc['pun_same_expr'], pun_overlap=dc['pun_overlap'],
                alloc=dc['alloc'], lit=dc['lit']))
    open(path, 'w').write('\n'.join(L) + '\n')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--tsv', default=os.path.join(HERE, 'address_audit_c.tsv'))
    ap.add_argument('--md', default=os.path.join(HERE, 'address_audit_c.md'))
    ap.add_argument('--stats')
    a = ap.parse_args()
    inv, cands = D.run_all()
    do_manual()
    do_detector(cands)
    do_trace()
    do_pun()
    out = write(a.tsv, a.md, cands, inv)
    cnt = collections.Counter(r['category'] for r in out)
    print(len(out), 'rows')
    for c in CAT_ORDER:
        print('%-16s %d' % (c, cnt.get(c, 0)))
    if a.stats:
        json.dump(dict(rows=out, inv=inv, ncand=len(cands), cand_counts=collections.Counter(c['det'] for c in cands)), open(a.stats, 'w'))


if __name__ == '__main__':
    main()
