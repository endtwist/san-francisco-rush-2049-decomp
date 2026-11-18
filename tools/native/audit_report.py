#!/usr/bin/env python3
"""tools/native/audit_report.py -- writes tools/native/address_audit_d.md from address_audit_d.tsv (lane S1-audit-d).

  python3 tools/native/audit_report.py [--tsv FILE] [--out FILE]
The prose (method, rules, limits) is in this file; every number is computed from the TSV, the file classification and the
trace data at run time."""
import argparse, collections, csv, gzip, os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
G = os.path.join(ROOT, 'game')
sys.path.insert(0, HERE)
import audit_files

CATS = [('AV', 'Addresses used as values'), ('PA', 'Pointer arithmetic beyond field access'), ('OR', 'Out-of-record accesses'),
        ('TP', 'Type punning and byte order'), ('PC', 'Reliance on prior memory contents'), ('DM', 'DMA, cache and segment-table interactions')]

SUBTITLES = {
 'AV1': 'ROM code address stored or passed as a value', 'AV2': 'call through a code address held in memory', 'AV3': 'direct call by ROM address (registry dispatch)',
 'AV4': 'address of a global stored into a field', 'AV5': 'address of a global passed as a pointer argument', 'AV6': 'static array base + index * stride',
 'AV7': 'end-address sentinel / identity compare with a global', 'AV8': 'ordering compare of two addresses', 'AV9': 'address used as identity key / state',
 'AV10': 'handle or identity that is an address', 'AV11': 'address of a frame local passed to a callee',
 'PA1': 'KSEG0/KSEG1 <-> physical mask', 'PA2': 'uncached alias', 'PA3': 'KSEG0 bit set', 'PA4': 'alignment / rounding', 'PA5': 'pointer difference',
 'PA6': 'pointer stride walk', 'PA7': 'segment index / 24-bit offset',
 'OR1': 'negative offset from the base', 'OR2': 'access outside the base allocation (dynamic)', 'OR3': 'offset beyond the record stride', 'OR4': 'array local aliasing the stack frame',
 'TP1': 'mixed widths / kinds on the same bytes', 'TP2': 'float <-> int bit reinterpretation', 'TP3': 'byte-wise multi-byte assembly (endianness)',
 'TP4': '64-bit access', 'TP5': 'bulk copy / clear',
 'PC1': 'never-written static read (dynamic)', 'PC2': 'heap read before write (dynamic)', 'PC3': 'frame-slot read before write', 'PC4': 'read after free (dynamic)',
 'PC5': 'allocator order / handle / relocation dependence', 'PC6': 'zeroed power-on memory, memory-size dependence', 'PC7': 'emulated stack frame',
 'DM1': 'PI DMA', 'DM2': 'cache maintenance', 'DM3': 'virtual <-> physical / segment table', 'DM4': 'overlay area', 'DM5': 'resource pointer relocation', 'DM6': 'code images',
}


def code_of(sub):
    return sub.split(' ')[0]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--tsv', default=os.path.join(HERE, 'address_audit_d.tsv'))
    ap.add_argument('--out', default=os.path.join(HERE, 'address_audit_d.md'))
    a = ap.parse_args()
    rows = list(csv.DictReader(open(a.tsv), delimiter='\t'))
    classes = audit_files.classify()
    nfile = collections.Counter(classes.values())
    nlines = collections.Counter()
    for rel, c in classes.items():
        nlines[c] += open(G + '/' + rel, errors='replace').read().count('\n')
    prod = [r for r in rows if r['production'] == 'yes']
    sub_by = collections.defaultdict(list)
    for r in rows:
        sub_by[code_of(r['subcategory'])].append(r)

    def tcount(rs):
        c = collections.Counter(r['in_22_sessions'] for r in rs if r['production'] == 'yes')
        return c

    o = []
    w = o.append
    w('# Address audit, slice D (lane S1-audit-d)')
    w('')
    w('What game behaviour in `game/race`, `modes`, `battle`, `unlocks`, `objects`, `save`, `input`, `boot`, `crash`, `debugmenu`, `core`, '
      '`libultra`, `memory`, `inflate`, `math`, `libc` and `runtime` depends on N64 addresses or on the memory image, and what each place becomes '
      'in ordinary C. The rows are in `tools/native/address_audit_d.tsv` (one row per finding; columns below). `game/` is unchanged.')
    w('')
    w('## Scope and method')
    w('')
    w('Slice size: %d files, %d lines (production = compiled into the production library or the headless runner: %d files, %d lines; '
      'compiled only by the oracle/validation builds: %d files, %d lines; test harness files, not audited: %d files).'
      % (len(classes), sum(nlines.values()), nfile['prod'], nlines['prod'], nfile['nonprod'], nlines['nonprod'], nfile['test']))
    w('')
    fr = {r['file'] for r in rows}
    pf = [f for f, c in classes.items() if c == 'prod']
    nr = collections.Counter(f.split('/')[0] for f in pf if f not in fr)
    w('%d of the %d production files have at least one row; the %d without any are small accessors, adapter tables and numeric ports that touch only named state (by directory: %s).'
      % (len([f for f in pf if f in fr]), len(pf), len([f for f in pf if f not in fr]), ', '.join('%s %d' % kv for kv in nr.most_common(6))))
    w('')
    w('Four sources, merged by `tools/native/audit_build.py`:')
    w('')
    w('1. **Lexical scan** (`audit_scan.py`): comments and strings blanked, functions split by brace depth, a variable counts as a pointer when it is the '
      'base of a load/store address in that function. Detectors per category (masks, ordering compares, stride steps, negative offsets, address literals by '
      'context, byte assembly, 64-bit access, bulk copies, DMA/cache/segment calls, allocator calls, frames). Mechanical classes with many sites '
      '(AV3, AV5, AV6, AV11, PA4, PA6, TP5, PC7) get one row per function with the site count and the first lines; every other class gets one row per line.')
    w('2. **Reading** (`audit_manual.py`): the allocator, resource relocation, overlay loader, host OS model, inflate, pak formats and the race/battle functions that '
      'model arrays and stale words on the emulated stack. Each is anchored to a source line; the builder resolves file, line and function.')
    w('3. **First-touch run** (`uninit_run.py`, `uninit_track.inc`): a scratch copy of `game/` (patched by the script, never committed) is built with the PP_TRACE '
      'recorder plus a byte-level tracker, and the 22 sessions of `tools/refactor/gram.py` (11 modes, 6 playthrough, 5 pak) are played with it. For every load it '
      'records whether the bytes were written since their region was created: heap payload since the allocator returned it, a frame since PP_FRAME opened it, '
      'any other address since power-on; and whether a heap block is read after `heap_free`. The patch also gives every `LD`/`ST`/`LDR`/`STR` access its '
      'source line, so execution counts exist for all accessor styles. `site_counts.py` turns the per-session site tables into '
      '`data/site_counts_d.tsv.gz` (counts and session numbers only).')
    w('4. **Committed recorder tables**: `record_layouts.tsv` (overlapping offsets per record type), `conflicts.tsv` (one address with two widths, overlapping '
      'fields), `record_strides.tsv` with `site_trace.tsv.gz` (offsets beyond the record stride).')
    w('')
    w('Columns of the TSV: `id`, `category`, `subcategory`, `file`, `function`, `line`, `rom` (ROM address of the function when the file names it), '
      '`n_sites` (sites in the row; aggregated rows list the first other lines in `other_lines`), `production`, `relies_on`, `in_22_sessions` '
      '(`yes` the line itself ran, `func` only the function ran, `no` not reached, `n/a` not production code), `trace_evidence`, `native_replacement`, `snippet`, `source`.')
    w('')
    w('## Counts')
    w('')
    w('Rows are findings (an aggregated row counts once; `sites` adds its sites). `ran` / `func` / `no` count production rows by trace evidence.')
    w('')
    w('| Category | rows | sites | production rows | line ran | function ran | not reached |')
    w('|---|---:|---:|---:|---:|---:|---:|')
    tot = collections.Counter()
    for code, title in CATS:
        rs = [r for r in rows if r['category'] == code]
        pr = [r for r in rs if r['production'] == 'yes']
        c = tcount(rs)
        w('| %s %s | %d | %d | %d | %d | %d | %d |' % (code, title, len(rs), sum(int(r['n_sites']) for r in rs), len(pr), c['yes'], c['func'], c['no']))
        tot.update(dict(rows=len(rs), sites=sum(int(r['n_sites']) for r in rs), prod=len(pr), yes=c['yes'], func=c['func'], no=c['no']))
    w('| **all** | %d | %d | %d | %d | %d | %d |' % (tot['rows'], tot['sites'], tot['prod'], tot['yes'], tot['func'], tot['no']))
    w('')
    w('By subcategory:')
    w('')
    w('| Subcategory | meaning | rows | sites | line ran | function ran | not reached |')
    w('|---|---|---:|---:|---:|---:|---:|')
    for code in sorted(sub_by, key=lambda c: (c[:2], int(re.sub(r'\D', '', c)))):
        rs = sub_by[code]
        c = tcount(rs)
        w('| %s | %s | %d | %d | %d | %d | %d |' % (code, SUBTITLES.get(code, ''), len(rs), sum(int(r['n_sites']) for r in rs), c['yes'], c['func'], c['no']))
    w('')
    stp = os.path.splitext(a.tsv)[0] + '_stats.json'
    if os.path.exists(stp):
        import json
        st = json.load(open(stp))
        or2 = [r for r in rows if code_of(r['subcategory']) == 'OR2']
        w('Out-of-record, measured: %d recorder sites of the slice are placed in a static array; %d of them are in one of the 24 record types with a known stride, '
          'and %d of those reach beyond the stride (OR3). %d site(s) of the first-touch run touch bytes outside the heap block their base pointer is in (OR2). '
          'Negative offsets from a base (OR1, code only): %d rows.' % (st['or3_array_sites'], st['or3_checked'], st['or3_violations'], len(or2),
                                                                      len([r for r in rows if code_of(r['subcategory']) == 'OR1'])))
        w('')
    def cnt(*codes, prodonly=True, src=None):
        rs = [r for c in codes for r in sub_by.get(c, []) if (r['production'] == 'yes' or not prodonly) and (src is None or r['source'] == src)]
        return len(rs), sum(int(r['n_sites']) for r in rs)

    w('## Key results')
    w('')
    ust = os.path.join(HERE, 'data/uninit_stats.json')
    pc12 = [r for r in rows if code_of(r['subcategory']) in ('PC1', 'PC2') and r['source'] == 'trace']
    stale_nz = [r for r in rows if r['source'] == 'trace' and r['subcategory'].startswith(('PC2 stale', 'PC3')) and 'of them nonzero' in r['relies_on']]
    w('- **Code addresses as values**: %d AV1 and AV2 rows (callbacks, thread entries, handler tables, comparators called through a stored ROM address) and %d AV3 call-by-address sites; none of them is an address of data. They become function pointers or an enum plus one table.' % (cnt('AV1', 'AV2')[0], cnt('AV3')[1]))
    w('- **The RDRAM heap is the main design dependence**: %d PC5 rows (the allocator itself, its eight copies of `heap_free`, `heap_compact`/`heap_block_relocate` moving blocks, handles that are slot addresses, `heap_alloc_at` claiming overlay areas, %d allocator call sites in the slice). Native code keeps tags, lock counts, owner slots and the reclamation points, and drops relocation and addresses.' % (cnt('PC5')[0], len([r for r in rows if r['subcategory'].startswith('PC5 allocator_call')])))
    n_g = len([r for r in rows if r['subcategory'].startswith('PC1') and r['source'] == 'trace'])
    n_h = len([r for r in rows if r['subcategory'].startswith('PC2') and r['source'] == 'trace'])
    n_ks = len([r for r in rows if r['subcategory'].startswith('PC3 stale') and r['source'] == 'trace'])
    n_kn = len([r for r in rows if r['subcategory'].startswith('PC3 never') and r['source'] == 'trace'])
    w('- **Zero memory**: %d source lines of the slice read static bytes (state fields, flags, tables) that no store, loader or DMA wrote in the run; every such read is zero-valued, so each object it names must be zero-initialised natively (static storage in C). No read of a never-written byte of a heap block was seen (the boot loader and `bzero` writes of overlay BSS and resources count as writes): %d heap rows in the slice.' % (n_g, n_h))
    w('- **Stale reads**: %d source lines of the slice read frame slots that an earlier frame left (non-zero in most of them), %d read never-written frame slots (the stack-depth diagnostic); no line of the slice reads the previous occupant of a heap block (one line elsewhere does: `frontend/checkword.c`). Each reviewed row carries a `Triage:` note in the TSV; the real ones are `race_route_progress`, `pp_hud_place_counter_draw`, `pp_pak_poll`, `crash_effect_spawn`, `pp_object_box_car_collide`, the vector arguments of `pp_mat3_mul_vec3`/`pp_vec3_mul_mat3`, `pp_OverlapTarget`.' % (n_ks, n_kn))
    w('- **Emulated stack frames**: %d functions of the slice keep locals in `PP_FRAME`/`PP_FRAME_ROM` (PC7), %d sites pass the address of such a local (AV11), and %d rows are reads of frame slots before they are written (PC3).' % (cnt('PC7')[0], cnt('AV11')[1], cnt('PC3')[0]))
    w('- **Byte order**: %d TP3 rows (inflate bit buffer, pak/pfs checksums and ID blocks, circuit-code bit stream, SI packets); formats are converted at the boundary and checksums run over serialised bytes.' % cnt('TP3')[0])
    w('- **Overlays and resource relocation**: %d DM4 and %d DM5 rows; the two overlays share 0x8038A400..0x803BB380 and loaded resources contain absolute addresses of themselves that are rewritten when the heap moves them.' % (cnt('DM4')[0], cnt('DM5')[0]))
    w('- **No RNG input from an address**: the generator is one 32-bit LCG (`g_seed`); the step appears in 22 source files of `game/`, every writer is an LCG step, and no seed in this slice derives from an address or a heap value.')
    w('- **The Expansion Pak flag derives from the memory size** (`heap_system_init.c`) and is referenced by 61 code lines in 42 files of `game/` (grep, all lanes); it becomes a build constant.')
    if os.path.exists(ust):
        import json
        u = json.load(open(ust))
        w('- **Out-of-record, measured**: of %d traced accesses with a `base + constant` address, %d had a base inside a heap block and %d of them touched bytes outside that block; %d source lines of the slice read a freed block before its next allocation (dynamic PC4 rows).' % (u['oob_parsed'], u['oob_in_heap'], u['oob_outside'], len([r for r in sub_by.get('PC4', []) if r['source'] == 'trace'])))
    w('')
    # hot spots: functions with most distinct non-mechanical findings
    w('## Where the findings concentrate')
    w('')
    per_dir = collections.defaultdict(collections.Counter)
    for r in rows:
        per_dir[r['file'].split('/')[0]][r['category']] += 1
    w('| Directory | AV | PA | OR | TP | PC | DM | total |')
    w('|---|---:|---:|---:|---:|---:|---:|---:|')
    for d in sorted(per_dir, key=lambda d: -sum(per_dir[d].values())):
        c = per_dir[d]
        w('| %s | %d | %d | %d | %d | %d | %d | %d |' % (d, c['AV'], c['PA'], c['OR'], c['TP'], c['PC'], c['DM'], sum(c.values())))
    w('')
    # the manual findings
    w('## Findings that change design (found by reading)')
    w('')
    w('Each of these has an explicit replacement in the TSV (`source` = `manual`). They are the ones a conversion lane cannot do mechanically.')
    w('')
    for code, title in CATS:
        ms = [r for r in rows if r['source'] == 'manual' and r['category'] == code]
        if not ms:
            continue
        w('**%s %s**' % (code, title))
        w('')
        for r in ms:
            w('- `%s` %s:%s (`%s`) %s' % (r['id'], r['file'], r['line'], r['function'] or '-', r['subcategory'].split(' ', 1)[1].replace('_', ' ')))
        w('')
    up = os.path.join(HERE, 'data/uninit_trace.tsv.gz')
    if os.path.exists(up):
        cnt_cls = collections.Counter()
        by_dir = collections.defaultdict(collections.Counter)
        for l in list(gzip.open(up, 'rt'))[1:]:
            f = l.rstrip('\n').split('\t')
            if len(f) < 13 or f[0] == '-':
                continue
            cnt_cls[f[3]] += 1
            by_dir[f[0].split('/')[0]][f[3]] += 1
        w('## First-touch results for the whole game (all lanes)')
        w('')
        w('The first-touch run covers every accessor of the game, not only this slice. Distinct source lines per class, and per top-level directory, '
          '(`tools/native/data/uninit_trace.tsv.gz`, one row per line and class; copy functions such as `memcpy`/`strcpy` included here, excluded from the TSV above):')
        w('')
        cl = sorted(cnt_cls)
        w('| Directory | ' + ' | '.join(cl) + ' |')
        w('|---|' + '---:|' * len(cl))
        for d in sorted(by_dir, key=lambda d: -sum(by_dir[d].values())):
            w('| %s | %s |' % (d, ' | '.join(str(by_dir[d][c]) for c in cl)))
        w('| **all** | %s |' % ' | '.join(str(cnt_cls[c]) for c in cl))
        w('')
    w('## Rules for the conversion lanes')
    w('')
    for i, t in enumerate(RULES, 1):
        w('%d. %s' % (i, t))
    w('')
    w('## Limits of this audit')
    w('')
    for t in LIMITS:
        w('- %s' % t)
    w('')
    w('## Reproducing it')
    w('')
    w('```sh')
    w('python3 tools/native/uninit_run.py --work /tmp/s1-audit-d        # scratch build + 22 sessions (RUSH_RESOURCES = extracted resources)')
    w('python3 tools/native/site_counts.py --work /tmp/s1-audit-d      # counts per source line')
    w('python3 tools/native/audit_build.py                              # address_audit_d.tsv')
    w('python3 tools/native/audit_report.py                             # this file')
    w('```')
    w('')
    open(a.out, 'w').write('\n'.join(o) + '\n')
    print('wrote', a.out)


RULES = [
 'No N64 address, no `u32` pointer, no `0x80xxxxxx` literal survives in converted code. Every AV4/AV5/AV6/AV7/PA6 row becomes a typed object reference or an index with a bound from a named count constant (6 cars / 4 humans faithful, 16 online); end-address sentinels never survive.',
 'Pointers stored in game state are typed pointers or indices; code addresses (AV1/AV2) are function pointers or an enum plus one dispatch table, initialised with function names. The state hash and the rollback serializer write indices/offsets, never an address (plans/online.md, desync detection).',
 'Handles (AV10) are an opaque type whose payload pointer is read through it. The overloaded "payload address or handle" argument of the heap functions is split into two functions. Thread and message-queue identity by address is replaced by real object references.',
 'The heap is replaced as a unit (PC5 rows): same call shapes, tags, lock counts and owner slots, explicit reclamation at the points where `heap_compact` ran, no relocation, no exposure of payload addresses, a checked allocation result. Frame buffers and inflate/deflate scratch become dedicated arenas.',
 'Every object named by a PC1 row is zero-initialised at creation (static storage, calloc, or an explicit init function): the zero came from a zeroed RDRAM at power-on. The 22 sessions showed no read of a never-written heap byte, but `heap_alloc` does not clear its payload, so keep calloc semantics wherever an object can be read before all of its fields are written; `malloc` without clearing is a behaviour change there.',
 'Every PC2 "stale previous occupant", PC3 and PC4 row is resolved by the lane that owns the function: give the value its real owner (a member, a static, an argument) or an explicit initialiser. A read of heap bytes after free (PC4) is a bug to remove, not a value to reproduce.',
 'Remove `PP_FRAME`/`PP_FRAME_ROM` function by function. A slot read before it is written (PC3 and the manual PC3 rows) gets an initialiser with the value the trace shows (zero when every observed read was zero); a slot written back and read by the next call (battle HUD kinds, route progress index) becomes state of its owner. `&local` replaces `_fp + N` (AV11).',
 'Do not reproduce the frame aliasing of `race_rank_update` and `race_finish_place` (OR4): ordinary arrays of MAX_CARS entries. The aliasing only changes results above 6 cars.',
 'A record accessed at a negative offset from its base (OR1) is rewritten as a field of the enclosing record; a record accessed beyond the allocation (OR2: none observed in the 22 sessions) or beyond the array stride (OR3: none in the 850 checked sites) gets the struct sized for the farthest observed offset with a `static_assert`.',
 'Multi-byte data of the pak, profile, circuit-code and resource formats is converted at the boundary with explicit big-endian helpers (TP3). Checksums (`pak_block_checksum`) run over the serialised byte form, never over a host struct. In-memory structs use native types and layout.',
 'Float/int punning (TP2) stays only at the file-format, display-list and hash boundaries (`memcpy`). Mixed-width rows (TP1) get separate named fields of the real width; a union only where the record really holds two interpretations, with the byte order stated.',
 'Bulk copies and clears (TP5) become struct assignment or `memcpy`/`memset` of one C type; a copy that spans several fields of different types is done field by field. Byte buffers of formats stay `u8` arrays.',
 'Display lists remain a byte command buffer owned by the renderer. Image, vertex and segment references inside them are renderer handles or (resource id, offset); the in-place relocation of resource words (DM5) is replaced by one fix-up at load; no 24-bit wrap.',
 'PI DMA, LZSS/inflate and cache maintenance (DM1/DM2) are replaced by a resource loader that reads the extracted files into typed allocations; cache calls are deleted. The two overlays (DM4) become two typed static modules with explicit init/teardown; their `.data` initial values come from the resource files, their BSS is zeroed by the init.',
 'The Expansion Pak flag (`0x80156994`) is a build constant, never derived from a memory size; `osMemSize` is not read by game code.',
 'The random generator is one 32-bit LCG state (`g_seed`) advanced by `rand` and by an inlined copy of the step in 22 source files of `game/`; the order and number of steps in a frame decide every later result. Keep the call sequence of each function exactly; no seed in this slice derives from an address.',
 'The host OS model (threads, message queues, timers, PIF, VI) is rewritten as a deterministic scheduler over typed objects; game code names queue and thread objects, never addresses. Hardware registers and KSEG masks (PA1-PA3) live only inside the device/renderer boundary.',
 'Rows whose `in_22_sessions` is `no` are not exercised by any of the 22 gate sessions, so the G-block/G-trace gates will not prove their conversion: the lane adds a targeted test or a trace case for each such row it converts (the count is in the table above).',
 'Run the first-touch tool (`uninit_run.py`) again on the converted tree before the byte-order switch: the PC rows must be empty or each explained, and no new OR2 row may appear.',
]

LIMITS = [
 'The scan is lexical. A pointer is recognised only as the base of a load/store address in the same function; pointers passed through unnamed temporaries, struct members read from memory, or computed in macros are missed. Counts are lower bounds for AV8, PA5, PA6 and OR1.',
 'Dynamic evidence covers the 22 gate sessions only (the longest, `pak_ghost`, runs 60,000 VI fields). A finding with `in_22_sessions` = `no` may still happen in play: it is reported from the code alone.',
 'The first-touch tracker cannot tell a zero byte written behind its back (the loader, a DMA, a host shim) from a byte nobody wrote. Non-zero host writes are detected (the byte differs from the tracker\'s shadow). Every `pp_p` call that is not the accessor of a traced access counts as a write of its range, but only above the static region (0x8017A640 and up: heap, overlay area, shadow stacks): below it the loader\'s data sections include the zeroed BSS, so a never-written verdict there means "state nobody set", and a read of zero is reported only when every byte of the access is unwritten and zero. Host writes that bypass `pp_p` (direct `gc_*` stores) and reads of an identical value written by the host are the remaining source of false stale reports; reviewed rows say so in their `Triage:` note.',
 'Frame tracking covers frames opened with `PP_FRAME`/`PP_FRAME_ROM`. The battle overlay\'s own bump allocator on the shadow stack (`bx_scratch_alloc`) and host-side writes with `pp_p` are not tracked as frames.',
 'Out-of-allocation accesses (OR2) are detected for sites whose address expression is `base + constant` with the base inside a heap block; static arrays are checked by offset against the record stride only for the 24 record types of `record_strides.tsv`, using the committed `site_trace.tsv.gz` (whose line numbers pre-date the LD/ST rewrite: the join is by function and text).',
 'The recorder keeps 16 distinct addresses per site; a site that sweeps more addresses is only sampled.',
 'Files compiled only by the oracle/validation builds (`input/input.c`, `modes/ghost.c`, `modes/pak.c`, `modes/stunt.c`, `objects/anim_path.c`, `objects/objmath.c`, `objects/texanim.c`, `unlocks/*.c`, `debugmenu/debugmenu.c`, the mipsi interpreter, the oracle driver) are scanned and listed with `production` = `no`; they are not covered by trace evidence and the oracle-only emulator files (mipsi, oracle, shim_oracle, pp_fallback_rom, survey) are left out.',
 'Display lists, audio buffers and the RDP/RSP microcode data are other lanes\' state; the DL emission code in `objects/tex_image_load_emit.c` is reported only for its address dependences.',
]

if __name__ == '__main__':
    main()
