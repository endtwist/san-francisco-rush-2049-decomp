#!/usr/bin/env python3
"""reachmap.py — whole-game reach map: which ROM functions each feature runs, joined with
the project evidence levels (docs/079).

  reachmap.py build  [SESSION ...]   dumps/cov10/runs/<s>/*.cov -> tools/coverage/data/reach/<s>.tsv
  reachmap.py evidence [--build-dir DIR] [--parts P1,P2]
                                     refresh tools/coverage/data/evidence.tsv from tools/port/report.py
                                     (default GC_BUILD_DIR); the committed snapshot is what `report` reads.
                                     --parts (batch 15, docs/107): replace only the rows of these report.py
                                     parts (e.g. wave1,wave2/musyx: the parts a lane's build dir actually ran)
                                     and keep every other row and data/dispatch.tsv of the snapshot
  reachmap.py report [--md FILE] [--json FILE] [--top N]
                                     join reach/*.tsv + evidence.tsv + features.json + the function
                                     inventory -> data/reachmap.json, data/gaps.tsv and the Markdown
                                     report (default tools/coverage/data/reachmap.md)
                     [--shipped FILE | --no-shipped]
                                     the shipped-port audit (tools/gate/shipped.sh -> data/shipped.tsv, docs/126)
                                     is applied BY DEFAULT (docs/127): every non-REVIEWED finding whose function
                                     would otherwise count as done is reclassified UNPORTED, levels.tsv keeps the
                                     credit it had in its `credit_before_shipped` column (shipped.py re-checks that
                                     credit), and `report` exits 1 when any finding applied. --shipped FILE reads
                                     another findings file; --no-shipped skips the audit (exploration only)

`report` needs only committed files (works from a clean checkout); `build` needs the local
session output of run_sessions.py; `evidence` needs a game build dir (GC_BUILD_DIR of a run_all.sh run).

Batch 12 (docs/085):
  - dead code out of the denominators: docs/083 classes a / b / e (tools/coverage/deadcode/classify.tsv,
    + data/dead_extra.tsv) are their own DEAD column, never a gap; data/dead.tsv lists them
  - counter blind spots: docs/083 class f (thread entries, entrypoint, exception, jr targets, inventory
    split) count as entered (entered_by = blind-spot); 0x801046FC / 0x80104704 added (extra_functions.csv)
  - per-implementation attribution: when a hand adapter runs at an address (data/dispatch.tsv, the
    production table of `make -C game/runtime regcheck`, copied by `evidence`), the shadowed
    registry port's report row is not evidence, and only lane claims of the running hand port count;
    data/attribution.tsv lists every such address, with the counted-before class
  - data/thin_evidence.tsv: V3 rows on < 3 counted mutants or sampled mutants < 5 % of executed sites

Counting method (docs/079 sec. 3.2): the private emulator core counts every TAKEN jump with a
link register (JAL, JALR, BxxAL) by target = a CALL, and every taken J by target = a JUMP.
A function is ENTERED in a phase when it has calls > 0, or jumps > 0 at its exact start (tail
call). Overlay window targets (0x8038A400.., ovl1 menus vs ovl2 race/battle HUD share vram) carry
the RDRAM word at 0x8038A400 at call time; each such signature is resolved to the overlay whose
function starts it hits. Not seen by this method: thread entry points started by osCreateThread
and exception/interrupt handlers (entered by eret / the vector, not by a jump); they are listed
as roots in the report."""
import argparse, csv, glob, json, math, os, re, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lane_evidence
from collections import defaultdict, Counter

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
GCT = os.path.join(ROOT, os.environ.get('GC_TREE') or 'game')   # the tree: game (default) | a path to a scratch copy (tools/refactor/tree.sh)
GCN = os.path.basename(os.path.normpath(GCT))
DATA = os.path.join(HERE, 'data')
REACH = os.path.join(DATA, 'reach')
INV = os.path.join(ROOT, 'tools/coverage/data/functions.csv')
EVID = os.path.join(DATA, 'evidence.tsv')
FEAT = os.path.join(HERE, 'features.json')
RUNS = os.path.join(ROOT, 'dumps/cov10/runs')
DEADCLS = os.path.join(HERE, 'deadcode/classify.tsv')
DEADX = os.path.join(DATA, 'dead_extra.tsv')
DISPATCH = os.path.join(DATA, 'dispatch.tsv')
DEAD_CLASSES = ('a', 'b', 'e')     # docs/083: no reference / only from dead code / library with no path
THIN_MUTANTS, THIN_SAMPLE = 3, 0.05
OVL_LO, OVL_HI = 0x8038A400, 0x803C0000
MINPHASE = 300      # frames; shorter phases (boot, load) only attribute what runs nowhere else

# evidence classes, worst first (severity used for the gap ranking)
SEVERITY = {'UNPORTED': 6, 'FAIL': 6, 'KFAIL': 5, 'UNTESTED': 5, 'VACUOUS': 4, 'E2E': 4, 'V1': 3, 'LANE': 3,
            'PLATFORM': 3, 'SHIM': 2, 'NATIVE': 1, 'V2': 1, 'V3': 0, 'EMPTY': 0, 'NOMUT': 0, 'NOOUT': 0, 'REPLACED': 0}
# done classes (docs/056 sec. 9): V3 + EMPTY (verified) + NOMUT (no killable mutant; SHIM rows too) + NOOUT (no
# observable output, tools/port/data/noout.tsv) + REPLACED (PLATFORM/NATIVE with a named host replacement a gate
# exercises, tools/port/data/replaced.tsv). Only V3 is ever reported as V3.
DONE = ('V3', 'EMPTY', 'NOMUT', 'NOOUT', 'REPLACED')


def load_inventory():
    fns = []
    for r in csv.DictReader(open(INV)):
        r['start'] = int(r['addr'], 16)
        r['endi'] = int(r['end'], 16)
        fns.append(r)
    ex = os.path.join(DATA, 'extra_functions.csv')
    if os.path.exists(ex):
        for r in csv.DictReader(open(ex)):
            r.update(start=int(r['addr'], 16), endi=int(r['end'], 16), alt_names='', gamecore_state='', match_state='')
            fns.append(r)
    by_img = defaultdict(list)
    for r in fns:
        by_img[r['image']].append(r)
    for v in by_img.values():
        v.sort(key=lambda r: r['start'])
    return fns, by_img


def find(by_img, img, a):
    """function of image img containing address a (exact start preferred)"""
    lst = by_img.get(img, [])
    lo, hi = 0, len(lst)
    while lo < hi:
        m = (lo + hi) // 2
        if lst[m]['start'] <= a:
            lo = m + 1
        else:
            hi = m
    if lo and lst[lo - 1]['start'] <= a < lst[lo - 1]['endi']:
        return lst[lo - 1]
    return None


def read_cov(path):
    out = []
    for l in open(path):
        if l.startswith('#'):
            continue
        k, a, s, n = l.split()
        out.append((k, int(a, 16), int(s, 16), int(n)))
    return out


# ---------------------------------------------------------------- build
def cmd_build(a):
    fns, by_img = load_inventory()
    starts = {img: {r['start'] for r in v} for img, v in by_img.items()}
    os.makedirs(REACH, exist_ok=True)
    sessions = a.sessions or sorted(os.path.basename(p) for p in glob.glob(os.path.join(RUNS, '*')) if os.path.isdir(p))
    for s in sessions:
        d = os.path.join(RUNS, s)
        covs = sorted(glob.glob(os.path.join(d, '*.cov')), key=os.path.getmtime)
        if not covs:
            print('skip %s: no .cov' % s)
            continue
        # phase order = order of 'phase' steps in the trace (boot first)
        order = ['boot']
        frames = Counter()                       # frames spent per phase (a phase name may recur)
        cur, t0 = 'boot', 0
        tr = os.path.join(d, 'trace.log')
        if os.path.exists(tr):
            for l in open(tr):
                m = re.match(r'S (\d+) do phase (\S+)', l)
                e = re.match(r'S (\d+) END', l)
                if m:
                    frames[cur] += int(m.group(1)) - t0
                    cur, t0 = m.group(2), int(m.group(1))
                    if cur not in order:
                        order.append(cur)
                elif e:
                    frames[cur] += int(e.group(1)) - t0
        raw = {os.path.basename(p)[:-4]: read_cov(p) for p in covs}
        # resolve overlay signatures across the whole session
        sigvote = defaultdict(Counter)
        for ents in raw.values():
            for k, t, sig, n in ents:
                if OVL_LO <= t < OVL_HI and k == 'C':
                    for img in ('ovl1', 'ovl2'):
                        if t in starts[img]:
                            sigvote[sig][img] += 1
        sigimg = {sig: (c.most_common(1)[0][0] if c else 'ovl?') for sig, c in sigvote.items()}
        rows = []
        unknown = Counter()
        for ph in [p for p in order if p in raw] + [p for p in raw if p not in order]:
            agg = defaultdict(lambda: [0, 0, 0])   # calls, tail jumps, interior call targets
            for k, t, sig, n in raw[ph]:
                if OVL_LO <= t < OVL_HI:
                    img = sigimg.get(sig, 'ovl?')
                elif t >= 0x80086A50:
                    img = 'game'
                else:
                    img = 'static'
                f = find(by_img, img, t)
                if f is None:
                    if k == 'C':
                        unknown[(img, t)] += n
                    continue
                key = (img, f['start'])
                if t == f['start']:
                    if k == 'C':
                        agg[key][0] += n
                    else:
                        agg[key][1] += n
                elif k == 'C':
                    agg[key][2] += n
            for (img, st), (c, j, i) in sorted(agg.items()):
                if c or j or i:
                    rows.append((ph, img, '0x%08X' % st, c, j, i))
        out = os.path.join(REACH, s + '.tsv')
        with open(out, 'w') as f:
            f.write('# cov10 reach: session %s (docs/079). calls = taken JAL/JALR/BxxAL to the function start; '
                    'tails = taken J to the start; interior = call targets inside the body\n' % s)
            for ph in order:
                f.write('#frames\t%s\t%d\n' % (ph, frames.get(ph, 0)))
            f.write('phase\timage\taddr\tcalls\ttails\tinterior\n')
            for r in rows:
                f.write('%s\t%s\t%s\t%d\t%d\t%d\n' % r)
            for (img, t), n in sorted(unknown.items()):
                f.write('#unmapped\t%s\t0x%08X\t%d\n' % (img, t, n))
        nf = len({(r[1], r[2]) for r in rows})
        print('%-10s phases=%d functions=%d unmapped-targets=%d sigs=%s' % (
            s, len(raw), nf, len(unknown), {('%08X' % k): v for k, v in sigimg.items()}))


# ---------------------------------------------------------------- evidence
def cmd_evidence(a):
    env = dict(os.environ)
    if a.build_dir:
        env['GC_BUILD_DIR'] = a.build_dir
    tmp = os.path.join(DATA, 'evidence.tsv.new')
    subprocess.check_call([sys.executable, os.path.join(ROOT, 'tools/port/report.py'), '--tsv', tmp], env=env,
                          stdout=subprocess.DEVNULL)
    if getattr(a, 'parts', None):
        parts = set(a.parts.split(','))
        new = open(tmp).read().splitlines()
        old = open(EVID).read().splitlines()
        if new[0] != old[0]:
            sys.exit('evidence --parts: report.py columns changed; refresh the whole snapshot instead')
        keep = [l for l in old[1:] if l.split('\t')[0] not in parts]
        got = [l for l in new[1:] if l.split('\t')[0] in parts]
        if not got:
            sys.exit('evidence --parts: the build dir has no rows for %s' % a.parts)
        open(EVID, 'w').write('\n'.join([old[0]] + keep + got) + '\n')
        os.unlink(tmp)
        meta = json.load(open(os.path.join(DATA, 'evidence.meta.json')))
        meta.setdefault('parts', {})
        for pt in sorted(parts):
            meta['parts'][pt] = env.get('GC_BUILD_DIR', '(default)')
        meta['rows'] = sum(1 for _ in open(EVID)) - 1
        json.dump(meta, open(os.path.join(DATA, 'evidence.meta.json'), 'w'), indent=1)
        print('evidence.tsv: %d rows (%d replaced from %s for %s)' % (meta['rows'], len(got), meta['parts'][sorted(parts)[0]], a.parts))
        return
    os.replace(tmp, EVID)
    gcb = env.get('GC_BUILD_DIR') or os.path.join(os.environ.get('TMPDIR', '/tmp'), GCN + '-build')
    dsp = os.path.join(gcb, 'ported/dispatch.tsv')
    if os.path.exists(dsp):           # production dispatch table (game/runtime `make regcheck`, docs/071 sec. 4)
        import shutil
        shutil.copyfile(dsp, DISPATCH)
    else:
        print('WARNING: no %s (run make -C game/runtime regcheck with this GC_BUILD_DIR): data/dispatch.tsv kept' % dsp)
    meta = {'source': 'tools/port/report.py --tsv', 'GC_BUILD_DIR': env.get('GC_BUILD_DIR', '(default)'),
            'rows': sum(1 for _ in open(EVID)) - 1, 'dispatch': dsp if os.path.exists(dsp) else '(kept)'}
    json.dump(meta, open(os.path.join(DATA, 'evidence.meta.json'), 'w'), indent=1)
    print('evidence.tsv: %d rows' % meta['rows'])


def load_evidence():
    by_addr, by_name = {}, {}
    for r in csv.DictReader(open(EVID), delimiter='\t'):
        if r['addr']:
            by_addr[int(r['addr'], 16)] = r
        by_name[r['name']] = r
    return by_addr, by_name


_PROD = None


def prod_registry():
    """{addr: (part, name)} of the ONE production registry (registry_prod.c, docs/071): the port that ships
    for each address of the merged wave 1 + wave 2 table. Read from game/runtime/manifest.tsv, the checked-in
    manifest of the production registry (docs/133 sec. 4)."""
    global _PROD
    if _PROD is None:
        _PROD = {int(r['addr'], 16): (r['part'], r['name'])
                 for r in csv.DictReader(open(os.path.join(GCT, 'runtime', 'manifest.tsv')), delimiter='\t')}
    return _PROD


def shipped(r):
    """is this report.py row the port registry_prod.c ships for its address (same part and name)?"""
    a = int(r['addr'], 16) if r.get('addr') else None
    return a is not None and prod_registry().get(a) == (r['part'], r['name'])


CRANK = {'EMPTY': 10, 'V3': 10, 'NOMUT': 10, 'NOOUT': 10, 'V2': 9, 'V1': 8, 'LANE': 7, 'VACUOUS': 6, 'E2E': 5, 'KFAIL': 4, 'UNTESTED': 3, 'FAIL': 2}

# lane of a claim source / hand registry file (per-implementation attribution, batch 12)
LANE_OF = [('game/runtime/hand_adapters.c', 'race'), ('game/race/race_adapters.c', 'race'),
           ('game/race/', 'race'), ('docs/066', 'race'), ('docs/043', 'race'), ('docs/064', 'race'),
           ('game/physics/physai_adapters.c', 'physai'), ('docs/067', 'physai'), ('docs/077', 'physai'),
           ('game/battle/battle_adapters.c', 'battle'), ('game/battle/', 'battle'), ('docs/068', 'battle'),
           ('game/race/raceframe_adapters.c', 'raceframe'), ('docs/082', 'raceframe+fe10'),
           ('game/frontend/fe10_adapters.c', 'fe10'), ('game/frontend/fe10_', 'fe10'), ('docs/076', 'fe10'),
           ('docs/105', 'fe10'), ('docs/110', 'fe10'),
           ('game/crash/crash10_adapters.c', 'crash10'), ('docs/078', 'crash10'),
           ('game/race/snapfree_adapters.c', 'load'), ('game/race/load10_adapters.c', 'load'),
           ('docs/075', 'load'), ('game/render/render_adapters.c', 'render'),
           ('game/audio/audio_adapters.c', 'audio'), ('docs/072', 'boot'), ('docs/054', 'unlocks')]
PREFIXES = ('race_', 'phys_', 'battle_', 'crash_', 'hand_', 'rf_', 'fe10_')


def lane_of(src):
    if src.endswith('_adapters.c'):
        # a hand-adapter registry is matched by its own entry only: the adapters sit in their subsystem
        # directories (game/race/raceframe_adapters.c), so the directory prefixes below must not claim them
        for pre, ln in LANE_OF:
            if src == pre:
                return ln
        return '?'
    for pre, ln in LANE_OF:
        if src.startswith(pre):
            return ln
    return '?'


def _norm(n):
    n = re.sub(r'\(.*?\)', '', (n or '').strip('`* ').lower()).strip()
    for p in PREFIXES:
        if n.startswith(p):
            n = n[len(p):]
    return n


def name_match(claim_name, impl_name):
    if not claim_name:
        return False
    return _norm(impl_name) in {_norm(x) for x in re.split(r'\s*/\s*', claim_name)}


_DISP = None


def dispatch():
    """{addr: {'hand': name|None, 'registry': name|None, 'tier': hand|registry|shadowed}} from data/dispatch.tsv"""
    global _DISP
    if _DISP is None:
        _DISP = {}
        if os.path.exists(DISPATCH):
            for r in csv.DictReader(open(DISPATCH), delimiter='\t'):
                d = _DISP.setdefault(int(r['addr'], 16), {'hand': None, 'registry': None, 'tier': None})
                if r['tier'] == 'hand':
                    d['hand'] = r['name']
                else:
                    d['registry'], d['tier'] = r['name'], r['tier']
    return _DISP


def _report_class(r):
    lv = r['level']
    if lv in ('V1', 'V2', 'V3', 'EMPTY', 'NOMUT', 'NOOUT'):     # EMPTY (verified): docs/056 sec. 9, tools/port/empty.py
        return lv
    if r['verdict'] in ('FAIL', 'KFAIL', 'UNTESTED'):
        return r['verdict']
    return 'VACUOUS' if r['evidence'] == 'VACUOUS' else 'UNTESTED'


def _ev_class(f, by_addr, by_name, lane, attrib=None):
    """-> (class, source, lane_name). The strongest claim on the code that RUNS at the address:
      - the docs/070 evidence row (generated / wave-2 port) when it is the production registry entry and no
        hand adapter shadows it;
      - the lane evidence (lane_evidence.py) of the running hand adapter: its registration (LANE / E2E) and
        the lane's level rows that name it or come from its lane (batch 12, docs/085). A lane V3 that names
        another implementation (e.g. docs/067 ground_speed at 0x8008B3C8, where race_vec_mag runs) is not
        counted. With no hand adapter at the address, every lane claim counts as before (IPA helpers of a
        hand port: battle ovl2).
    A report row whose port does not ship (not the registry_prod.c entry, e.g. wave2/<b>/unvalidated/) is
    not evidence when a hand port is registered (batch 11 audit). attrib (dict) gets the details, incl. the
    batch-11 class (`old`: strongest of report row + every lane claim)."""
    cands, old = [], []
    r = None
    rpb = REPLACED.get((f['image'], f['start']))
    if rpb and rpb['how'] == 'boot':
        # docs/127 sec. 2 (owner decision 2026-11-15): production (boot_install) runs a boot-layer OS / libultra /
        # pak replacement at this address in front of the credited shim or registry port, so neither is the code
        # that runs; the docs/056 REPLACED rule applies (replaced.tsv names the replacement and its gate)
        return 'REPLACED', 'replaced.tsv: %s (boot); gate %s' % (rpb['replacement'], rpb['gate']), None
    if f['image'] in ('static', 'game'):
        r = by_addr.get(f['start'])
        if r is None:
            for n in [f['name']] + [x for x in f['alt_names'].split(';') if x]:
                if n in by_name and not by_name[n]['addr']:
                    r = by_name[n]
                    break
    a = f['start']
    regfile = lane.registered(f['image'], a)
    d = dispatch().get(a, {}) if (f['image'] in ('static', 'game') or regfile) else {}
    hand = d.get('hand') if (regfile or f['image'] in ('static', 'game')) else None
    rep = None
    if r is not None:
        rep = (_report_class(r), 'report:' + r['part'])
        old.append(rep)
        shadowed = hand is not None and r.get('addr') and d.get('registry') == r['name']
        if shadowed or (regfile and not shipped(r)):
            rep = None                                   # code that does not run at this address
        if attrib is not None and shadowed:
            attrib['shadowed'] = (r['part'], r['name'], _report_class(r), r.get('kill', ''), r.get('mutants', ''),
                                  r.get('hand_pass', ''), r.get('hand_total', ''))
    if rep:
        cands.append(rep)
    le, lname = lane.get(f['image'], a)
    if le:
        old.append((le['level'], 'lane:' + le['source']))
    if hand is not None:
        hl = lane_of(regfile or '')
        ok, bad = [], []
        for c in lane.all_claims(f['image'], a):
            cl = lane_of(c['source'])
            if c['source'] == regfile or name_match(c['name'], hand) or (hl != '?' and hl in cl.split('+')):
                ok.append(c)
            else:
                bad.append(c)
        for c in ok:
            cands.append((c['level'], 'lane:' + c['source']))
        if not ok:                                       # registered at run time by a list lane_evidence does not parse
            cands.append(('LANE', 'dispatch.tsv: hand %s (no lane level)' % hand))
        if attrib is not None:
            attrib.update(hand=hand, regfile=regfile, excluded=bad)
    elif le:
        cands.append((le['level'], 'lane:' + le['source']))
    if attrib is not None:
        attrib['old'] = max(old, key=lambda cs: CRANK[cs[0]]) if old else None
    rp = REPLACED.get((f['image'], a))
    if cands:
        c, src = max(cands, key=lambda cs: CRANK[cs[0]])
        # batch 15 (docs/106 sec. 3): a REPLACED row (named host replacement + gate) beats a lane claim that
        # states no level (LANE / E2E: a registration or a file table, not evidence)
        if rp and c in ('LANE', 'E2E'):
            return 'REPLACED', 'replaced.tsv: %s (%s); gate %s' % (rp['replacement'], rp['how'], rp['gate']), lname
        he = HAND_EMPTY.get((f['image'], a))
        if he and c == 'LANE':                           # EMPTY (verified) hand port: tools/port/empty.py --hand
            return 'EMPTY', 'hand_empty.tsv: ' + he[:160], lname
        # batch 15 (docs/106 sec. 1): a no-level claim of a port that production does not run (no registry,
        # dispatch or boot table entry) is stale: the address is a stub hit in production
        if c == 'LANE' and src.startswith(('lane:docs/054',)) and not production_port(f['image'], a, lane):
            return 'UNPORTED', 'stale claim %s: port not registered in production (docs/106 sec. 1)' % src[5:], lname
        return c, src, lname
    dr = lane.drafted(f['image'], a)
    if dr:
        return 'UNPORTED', 'draft %s (%s): not registered in production (docs/095 sec. 2.2, docs/106 sec. 1)' % (dr[0], dr[1]), None
    if f['image'] in ('static', 'game') and a in SHIMS:
        return 'NOMUT', 'SHIM: docs/060 shim table, tested against the ROM, nothing to mutate (docs/056 sec. 9)', None
    if f['image'] in ('static', 'game') and a in BOOTSPINE:
        return 'LANE', 'docs/072', None
    if rp:
        return 'REPLACED', 'replaced.tsv: %s (%s); gate %s' % (rp['replacement'], rp['how'], rp['gate']), None
    if f['subsystem'] == 'libgcc':
        return 'NATIVE', 'libgcc helper', None
    if f['subsystem'] == 'inflate':
        # batch 15 (docs/106 sec. 3): no C port exists. The cartridge endpoints are REPLACED (replaced.tsv), but
        # the saved-ghost loader 0x800CBE08 inflates a RAM buffer through inflate_entry_alt 0x8000697C, so the
        # DEFLATE internals are live game code with no port (they were LANE "docs/072 inflate endpoints")
        return 'UNPORTED', 'no C port (DEFLATE internals; live via inflate_entry_alt 0x8000697C from 0x800CBE08, docs/106 sec. 3)', None
    if (f.get('gamecore_state') or '').startswith(('validated', 't3-validated')):
        if not production_port(f['image'], a, lane):    # batch 15 (docs/106 sec. 1): production runs a stub here
            return 'UNPORTED', 'inventory gamecore_state %s is stale: no port registered in production (docs/106 sec. 1)' \
                % f['gamecore_state'], None
        return 'LANE', 'inventory gamecore_state (stale; no registry entry)', None
    if f['subsystem'] == 'libultra':
        return 'PLATFORM', 'libultra, docs/056 sec. 9', None
    return 'UNPORTED', '-', None


_BOOTREG = None


def production_port(image, a, lane):
    """is a port of this address installed in production? (batch 15, docs/106 sec. 1): the production dispatch
    table (data/dispatch.tsv, main image: hand or registry tier), a hand registry (lane.reg: hand/*_adapters.c
    and the fe10 lists they register), or a boot-lane registry entry (game/boot/*.c: PPPortInfo / E(...))"""
    global _BOOTREG
    if _BOOTREG is None:
        _BOOTREG = set()
        for p in glob.glob(os.path.join(GCT, 'boot/*.c')):
            for l in open(p, errors='ignore'):
                if 'PPPortInfo' in l or re.match(r'\s*E\(', l):
                    _BOOTREG.update(int(x, 16) for x in re.findall(r'0x(8[0-9A-Fa-f]{7})u', l))
    if image in ('static', 'game') and a in dispatch():
        return True
    return bool(lane.registered(image, a)) or a in _BOOTREG


def load_dead():
    """{(image, addr): (class, evidence, feature)} of docs/083: dead (a/b/e) and blind spots (f)"""
    dead, blind = {}, {}
    if os.path.exists(DEADCLS):
        for r in csv.DictReader((l for l in open(DEADCLS) if not l.startswith('#')), delimiter='\t'):
            k = (r['image'], int(r['addr'], 16))
            if r['class'] in DEAD_CLASSES:
                dead[k] = (r['class'], r['evidence'], r['feature'])
            elif r['class'] == 'f':
                blind[k] = ('f', r['evidence'], r['feature'])
    if os.path.exists(DEADX):
        for r in csv.DictReader((l for l in open(DEADX) if not l.startswith('#')), delimiter='\t'):
            dead[(r['image'], int(r['addr'], 16))] = (r['class'], r['evidence'], '-')
    return dead, blind


def _addrs(path, lo=None, hi=None):
    """every 0x8XXXXXXX literal in a file (optionally between two marker lines)"""
    p = os.path.join(GCT, path[len('game/'):]) if path.startswith('game/') else os.path.join(ROOT, path)
    if not os.path.exists(p):
        return set()
    t = open(p).read()
    if lo:
        i = t.find(lo)
        t = t[i:t.find(hi, i)] if i >= 0 else ''
    return {int(x, 16) for x in re.findall(r'0x(8[0-9A-Fa-f]{7})', t)}


SHIMS = _addrs('game/runtime/shims/shims.c', 'const PPShim pp_shim_table[] = {', '};')   # the table only (docs/126 sec. 2.2, docs/127)
REPLACED = {(r['image'], int(r['addr'], 16)): r for r in csv.DictReader(
    (l for l in open(os.path.join(ROOT, 'tools/port/data/replaced.tsv')) if not l.startswith('#')), delimiter='\t')
    if r['status'] == 'REPLACED'} if os.path.exists(os.path.join(ROOT, 'tools/port/data/replaced.tsv')) else {}
_US = os.path.join(ROOT, 'tools/coverage/data/unshipped.tsv')
UNSHIPPED = {(r['image'], int(r['addr'], 16)): r['reason'] for r in csv.DictReader(
    (l for l in open(_US) if not l.startswith('#')), delimiter='\t')} if os.path.exists(_US) else {}


# shipped-port audit (docs/126): {(image, addr): 'FINDING reason'} of data/shipped.tsv, applied by `report` by
# default (docs/127; `--no-shipped` skips it). SHIPPED_APPLIED: {(image, addr): (class, source)} the credit each
# finding took away (written to levels.tsv `credit_before_shipped`, so tools/coverage/shipped.py re-checks it)
SHIPPED = {}
SHIPPED_APPLIED = {}


def load_shipped(path):
    """the non-REVIEWED findings of tools/coverage/shipped.py output"""
    out = {}
    for r in csv.DictReader((l for l in open(path) if not l.startswith('#')), delimiter='\t'):
        if not r['finding'].startswith('REVIEWED'):
            out[(r['image'], int(r['addr'], 16))] = '%s %s' % (r['finding'], r['reason'])
    return out


def ev_class(f, by_addr, by_name, lane, attrib=None):
    """_ev_class, except that evidence for a port production does not run is not credited (data/unshipped.tsv;
    with `report --shipped`, also the findings of the shipped-port audit, data/shipped.tsv, docs/126)"""
    c = _ev_class(f, by_addr, by_name, lane, attrib)
    k = (f['image'], int(f['addr'], 16) if isinstance(f['addr'], str) else f['addr'])
    u = UNSHIPPED.get(k)
    if u and c[0] not in ('UNPORTED',):
        return 'UNPORTED', 'unshipped.tsv: ' + u[:160], c[2] if len(c) > 2 else None
    sh = SHIPPED.get(k)
    if sh and c[0] in DONE:
        SHIPPED_APPLIED[k] = (c[0], c[1])
        return 'UNPORTED', 'shipped.tsv: ' + sh[:160], c[2] if len(c) > 2 else None
    return c


_HE = os.path.join(ROOT, 'tools/port/data/hand_empty.tsv')
HAND_EMPTY = {(r['image'], int(r['addr'], 16)): r['reason'] for r in csv.DictReader(
    (l for l in open(_HE) if not l.startswith('#')), delimiter='\t') if r['status'] == 'EMPTY'} if os.path.exists(_HE) else {}
BOOTSPINE = {int(r['addr'], 16) for r in csv.DictReader((l for l in open(os.path.join(DATA, 'boot_spine.tsv')) if not l.startswith('#')), delimiter='\t')}


# ---------------------------------------------------------------- report
def cmd_report(a):
    if a.no_shipped:
        print('report: --no-shipped: the shipped-port audit (data/shipped.tsv, docs/126) is NOT applied: '
              'the done figure may credit ports production does not run')
    elif not os.path.exists(a.shipped):
        sys.exit('report: %s missing: run tools/gate/shipped.sh first (or --no-shipped)' % os.path.relpath(a.shipped, ROOT))
    else:
        SHIPPED.update(load_shipped(a.shipped))
        print('report: shipped-port audit %s: %d non-reviewed findings' % (os.path.relpath(a.shipped, ROOT), len(SHIPPED)))
    fns, by_img = load_inventory()
    fidx = {(r['image'], r['start']): r for r in fns}
    by_addr, by_name = load_evidence()
    feats = json.load(open(FEAT))['features']
    reach = {}      # session -> phase -> {(img,addr): calls+tails}
    pframes = {}    # 'session/phase' -> frames
    for p in sorted(glob.glob(os.path.join(REACH, '*.tsv'))):
        s = os.path.basename(p)[:-4]
        reach[s] = defaultdict(dict)
        for l in open(p):
            if l.startswith('#frames\t'):
                _, ph, n = l.rstrip('\n').split('\t')
                pframes['%s/%s' % (s, ph)] = int(n)
                continue
            if l.startswith('#') or l.startswith('phase\t'):
                continue
            ph, img, ad, c, j, i = l.rstrip('\n').split('\t')
            n = int(c) + int(j)
            if n:
                reach[s][ph][(img, int(ad, 16))] = n
    # sessions the shipped game cannot reach without a precondition poke (features.json not_player_reachable)
    npr = set(json.load(open(FEAT)).get('not_player_reachable', {}))
    # every function entered anywhere (by the jump counter)
    counted = defaultdict(int)
    where = defaultdict(Counter)
    for s, phs in reach.items():
        for ph, d in phs.items():
            for k, n in d.items():
                counted[k] += n
                where[k]['%s/%s' % (s, ph)] += n
    # docs/083: dead (a/b/e: out of the denominators, own column) and counter blind spots (f: entered)
    dead, blind = load_dead()
    dead = {k: v for k, v in dead.items() if k in fidx}
    blind = {k: v for k, v in blind.items() if k in fidx and k not in counted}
    dead_but_entered = sorted(k for k in dead if k in counted)
    for k in dead_but_entered:                  # the counter wins over the static classification: entered, not dead
        print('WARNING: %s:0x%08X is docs/083 class %s (dead) but the counter entered it %d times: counted as entered'
              % (k[0], k[1], dead[k][0], counted[k]))
        del dead[k]
    entered = dict(counted)
    for k in blind:
        entered[k] = 0
    entered_by = {k: ('counter' if k in counted else 'blind-spot (docs/083 class f)') for k in entered}
    lane = lane_evidence.load()
    cls, csrc, lname, attrib = {}, {}, {}, {}
    for r in fns:
        k = (r['image'], r['start'])
        at = {}
        cls[k], csrc[k], ln = ev_class(r, by_addr, by_name, lane, at)
        attrib[k] = at
        if ln:
            lname[k] = ln
    live = [k for k in cls if k not in dead]
    # HWONLY (docs/056 sec. 9, batch 12): the live functions whose level rests on a branch denominator with
    # HWONLY outcomes excluded — report rows (evidence.tsv `hwonly`) and lane rows whose source line says so
    hwk = {}
    _lines = {}
    for k in live:
        src = csrc.get(k) or ''
        n = 0
        if src.startswith('report:'):
            rr = by_addr.get(k[1]) if k[0] in ('static', 'game') else None
            n = int((rr or {}).get('hwonly') or 0)
        elif src.startswith('lane:') and ':' in src[5:]:
            fp, _, ln_ = src[5:].rpartition(':')
            if ln_.isdigit():
                if fp not in _lines:
                    pth = os.path.join(ROOT, fp)
                    _lines[fp] = open(pth).read().split('\n') if os.path.exists(pth) else []
                m = re.search(r'\((\d+) HWONLY excluded\)', _lines[fp][int(ln_) - 1] if int(ln_) <= len(_lines[fp]) else '')
                n = int(m.group(1)) if m else 0
        if n:
            hwk[k] = n
    # features -> reached function sets
    fres = []
    for ft in feats:
        sel = ft.get('reach', [])
        fset = {}
        for spec in sel:
            s, _, ph = spec.partition('/')
            for s2 in (reach if s == '*' else [s]):
                for p2, d in reach.get(s2, {}).items():
                    if ph in ('', '*') or p2 == ph:
                        for k, n in d.items():
                            fset[k] = fset.get(k, 0) + n
        ft['_set'] = fset
        fres.append(ft)
    fbyid = {ft['id']: ft for ft in fres}
    # baseline sets for "unique to feature": everything reached by the boot/frontend phases
    base = set()
    for s, phs in reach.items():
        for ph in ('boot', 'frontend', 'title'):
            base |= set(phs.get(ph, {}))
    # gaps: entered functions whose class is not V3, ranked by the most important feature reaching them
    gaps = []
    for k, n in entered.items():
        c = cls.get(k)
        if c is None or c in DONE:     # done classes (docs/056 sec. 9)
            continue
        f = fidx[k]
        best, hot = None, '-'
        if where[k]:
            # attribution: the phase that calls k most per frame ("hottest"); its feature = the first feature
            # (features.json order) whose reach lists that phase; else the highest-impact feature reaching k
            cand = [pn for pn in where[k].items() if pframes.get(pn[0], 0) >= MINPHASE] or list(where[k].items())
            # attribute to a player-reachable phase when the function has one (not to a precondition-poke session)
            cand = [pn for pn in cand if pn[0].split('/')[0] not in npr] or cand
            hot = max(cand, key=lambda pn: pn[1] / max(1, pframes.get(pn[0], 1)))[0]
            hs, hp = hot.split('/')
            for ft in fres:
                for spec in ft.get('reach', []):
                    s_, _, p_ = spec.partition('/')
                    if s_ in (hs, '*') and p_ in (hp, '', '*'):
                        best = ft
                        break
                if best:
                    break
            if best is None:
                for ft in fres:
                    if k in ft['_set'] and (best is None or ft['impact'] > best['impact']):
                        best = ft
        else:                                    # blind spot: no phase; docs/083 feature column
            best = fbyid.get(blind[k][2])
            hot = 'blind-spot'
        imp = best['impact'] if best else 1
        score = imp * SEVERITY[c] * (1 + math.log10(1 + n))
        gaps.append({'image': k[0], 'addr': '0x%08X' % k[1], 'name': lname.get(k, f['name']), 'inventory_name': f['name'],
                     'subsystem': f['subsystem'], 'class': c, 'source': csrc[k], 'calls': n, 'feature': best['id'] if best else '-', 'impact': imp,
                     'score': round(score, 2), 'hot_phase': hot, 'phases': [p for p, _ in where[k].most_common(6)], 'n_phases': len(where[k]),
                     'reachable': (not where[k]) or any(p.split('/')[0] not in npr for p in where[k]), 'entered_by': entered_by[k]})
    gaps.sort(key=lambda g: (-g['score'], -g['calls']))
    # summary per feature
    summ = []
    for ft in fres:
        st = Counter(cls[k] for k in ft['_set'] if k in cls)
        uniq = [k for k in ft['_set'] if k not in base]
        su = Counter(cls[k] for k in uniq if k in cls)
        anchors = []
        for ad in ft.get('rom_functions', []):
            a_ = int(ad.split()[0].split("..")[0], 16)
            img = 'ovl1' if ft.get('overlay') == 'ovl1' and a_ >= OVL_LO else ('ovl2' if ft.get('overlay') == 'ovl2' and a_ >= OVL_LO else None)
            hit = [k for k in fidx if k[1] == a_ and (img is None or k[0] == img)]
            k = hit[0] if hit else None
            anchors.append({'addr': ad, 'class': cls.get(k, '?') if k else 'not-in-inventory',
                            'entered': bool(k and k in entered)})
        summ.append({'id': ft['id'], 'impact': ft['impact'], 'reached': bool(ft['_set']), 'functions': len(ft['_set']),
                     'classes': dict(st), 'unique_functions': len(uniq), 'unique_classes': dict(su), 'anchors': anchors})
    total = Counter(cls[k] for k in entered if k in cls)
    allc = Counter(cls[k] for k in live)
    never = Counter(cls[k] for k in live if k not in entered)
    dead_cls = Counter(cls[k] for k in dead)
    reach_ok = {k for k in entered if k in blind or any(p.split('/')[0] not in npr for p in where[k])}
    done_live = sum(1 for k in live if cls[k] in DONE)
    out = {'sessions': {s: sorted(phs) for s, phs in reach.items()}, 'entered_total': len(entered),
           'entered_by_counter': len(counted), 'entered_blind_spot': sorted('%s:0x%08X' % k for k in blind),
           'not_player_reachable_sessions': sorted(npr), 'entered_player_reachable': len(reach_ok),
           'entered_only_not_player_reachable': sorted('%s:0x%08X' % k for k in entered if k not in reach_ok),
           'entered_only_npr_classes': dict(Counter(cls[k] for k in entered if k not in reach_ok and k in cls)),
           'entered_classes': dict(total), 'inventory_total': len(cls), 'live_total': len(live), 'dead_total': len(dead),
           'dead_by_docs083_class': dict(Counter(v[0] for v in dead.values())), 'dead_classes': dict(dead_cls),
           'dead_but_entered': ['%s:0x%08X' % k for k in dead_but_entered],
           'inventory_classes': dict(allc), 'never_entered_classes': dict(never), 'never_entered_live': sum(never.values()),
           'done_live': done_live, 'empty_live': allc.get('EMPTY', 0), 'empty_dead': dead_cls.get('EMPTY', 0),
           'hwonly_live': {'functions': len(hwk), 'v3': sum(1 for k in hwk if cls[k] == 'V3'), 'outcomes': sum(hwk.values()),
                           'list': sorted('%s:0x%08X %s %d' % (k[0], k[1], cls[k], n) for k, n in hwk.items())},
           'features': summ, 'gaps': gaps,
           'never_entered': sorted('%s:0x%08X' % k for k in live if k not in entered),
           'dead': sorted('%s:0x%08X' % k for k in dead)}
    # per-implementation attribution (task: hand adapter shadows a registry port)
    att = []
    for k, at in attrib.items():
        if 'hand' not in at or 'shadowed' not in at and not at.get('excluded'):
            continue
        oldc = at['old'][0] if at.get('old') else '-'
        weaker = CRANK.get(oldc, 0) > CRANK.get(cls[k], 0)
        sp = at.get('shadowed')
        att.append({'image': k[0], 'addr': '0x%08X' % k[1], 'entered_calls': entered.get(k, 0), 'entered': k in entered,
                    'dead': k in dead, 'running': at['hand'], 'running_file': at.get('regfile') or '(dispatch.tsv only)',
                    'running_class': cls[k], 'running_source': csrc[k],
                    'counted_before': oldc, 'counted_before_source': at['old'][1] if at.get('old') else '-',
                    'shadowed_port': ('%s:%s %s kill %s' % (sp[0], sp[1], sp[2], sp[3] or '-')) if sp else '-',
                    'hand_xcheck': ('%s/%s' % (sp[5], sp[6])) if sp and sp[6] not in ('', '0', None) else '-',
                    'excluded_claims': '; '.join('%s %s (%s)' % (c['level'], c['source'], c['name']) for c in at.get('excluded', [])) or '-',
                    'weaker': weaker})
    att.sort(key=lambda r: (not r['weaker'], -r['entered_calls'], r['addr']))
    out['attribution'] = {'shadowed_addresses': sum(1 for r in att if r['shadowed_port'] != '-'),
                          'weaker': [r['addr'] for r in att if r['weaker']],
                          'weaker_entered': [r['addr'] for r in att if r['weaker'] and r['entered']]}
    # thin evidence: V3 report rows on few mutants / a small sample of the executed sites (report only)
    thin = []
    for r in csv.DictReader(open(EVID), delimiter='\t'):
        if r.get('level') != 'V3':
            continue
        mu = int(r.get('mutants') or 0)
        eq = int(r.get('mut_equiv') or 0)
        se = int(r.get('sites_exec') or 0)
        frac = (mu + eq) / se if se else 0.0
        why = []
        if mu < THIN_MUTANTS:
            why.append('%d counted mutant%s (< %d)' % (mu, '' if mu == 1 else 's', THIN_MUTANTS))
        if se and frac < THIN_SAMPLE:
            why.append('%d sampled of %d executed sites = %.1f %% (< %d %%)' % (mu + eq, se, 100 * frac, 100 * THIN_SAMPLE))
        if not why:
            continue
        ad = int(r['addr'], 16) if r.get('addr') else None
        ks = [k for k in fidx if ad is not None and k[1] == ad and k[0] in ('static', 'game')]
        k = ks[0] if ks else None
        thin.append({'part': r['part'], 'name': r['name'], 'addr': r.get('addr', ''), 'kill': r.get('kill', ''),
                     'mutants': mu, 'equivalent': eq, 'sites_exec': se, 'sites_total': r.get('sites_total', ''),
                     'sampled_pct': '%.1f' % (100 * frac) if se else '-', 'why': '; '.join(why),
                     'dispatch': r.get('dispatch', '') or '-',
                     'counted_in_coverage': bool(k and cls[k] == 'V3' and csrc[k] == 'report:' + r['part']),
                     'entered': bool(k and k in entered), 'dead': bool(k and k in dead)})
    thin.sort(key=lambda t: (not t['entered'], t['mutants'], t['addr']))
    out['thin_evidence'] = {'total': len(thin), 'counted_in_coverage': sum(t['counted_in_coverage'] for t in thin),
                            'entered': sum(t['entered'] for t in thin), 'few_mutants': sum(t['mutants'] < THIN_MUTANTS for t in thin),
                            'low_sample': sum('sampled of' in t['why'] for t in thin)}
    jp = a.json or os.path.join(DATA, 'reachmap.json')
    json.dump(out, open(jp, 'w'), indent=1)
    with open(os.path.join(DATA, 'gaps.tsv'), 'w') as f:
        f.write('rank\tscore\tfeature\timpact\tclass\tlevel_source\timage\taddr\tname\tinventory_name\tsubsystem\tcalls\thot_phase\tphases\treachable\tentered_by\n')
        for i, g in enumerate(gaps, 1):
            f.write('%d\t%.2f\t%s\t%d\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%d\t%s\t%s\t%s\t%s\n' % (i, g['score'], g['feature'], g['impact'], g['class'], g['source'],
                    g['image'], g['addr'], g['name'], g['inventory_name'], g['subsystem'], g['calls'], g['hot_phase'], ' '.join(g['phases'][:6]),
                    'yes' if g['reachable'] else 'no (only %s: precondition poke)' % '/'.join(sorted(npr)), g['entered_by']))
    with open(os.path.join(DATA, 'levels.tsv'), 'w') as f:      # every inventory function: class + level source
        f.write('image\taddr\tname\tclass\tlevel_source\tentered_calls\tdead\tentered_by\tcredit_before_shipped\n')
        for k in sorted(cls, key=lambda k: (k[1], k[0])):
            sa = SHIPPED_APPLIED.get(k)
            f.write('%s\t0x%08X\t%s\t%s\t%s\t%d\t%s\t%s\t%s\n' % (k[0], k[1], lname.get(k, fidx[k]['name']), cls[k], csrc[k], entered.get(k, 0),
                    dead[k][0] if k in dead else '-', entered_by.get(k, '-'),
                    ('%s|%s' % (sa[0], sa[1].replace('\t', ' '))) if sa else '-'))
    with open(os.path.join(DATA, 'dead.tsv'), 'w') as f:        # input for tools/harvest/worklist.py (skip these)
        f.write('# GENERATED by tools/coverage/reachmap.py report: dead functions (docs/083 class a/b/e + data/dead_extra.tsv), '
                'out of every coverage denominator and never a gap or a worklist item (docs/085)\n')
        f.write('image\taddr\tname\tdocs083_class\tevidence_class\tevidence\n')
        for k in sorted(dead, key=lambda k: (k[1], k[0])):
            f.write('%s\t0x%08X\t%s\t%s\t%s\t%s\n' % (k[0], k[1], lname.get(k, fidx[k]['name']), dead[k][0], cls[k], dead[k][1]))
    cols = ['addr', 'image', 'entered', 'entered_calls', 'dead', 'running', 'running_file', 'running_class', 'running_source',
            'counted_before', 'counted_before_source', 'weaker', 'shadowed_port', 'hand_xcheck', 'excluded_claims']
    with open(os.path.join(DATA, 'attribution.tsv'), 'w') as f:
        f.write('# GENERATED by tools/coverage/reachmap.py report (docs/085): addresses where a hand adapter runs in production '
                '(data/dispatch.tsv) and a registry port is shadowed or a lane claim names another implementation. '
                'weaker = the running code has weaker evidence than the batch-11 count credited (worklist input); hand_xcheck = '
                'the wave-1 oracle -x cross-check of the hand adapter on the shadowed port\'s cases (pass/total; agreement only, '
                'no branch coverage or mutation of the hand code)\n')
        f.write('\t'.join(cols) + '\n')
        for r in att:
            f.write('\t'.join(str(r[c]) for c in cols) + '\n')
    cols = ['addr', 'part', 'name', 'kill', 'mutants', 'equivalent', 'sites_exec', 'sites_total', 'sampled_pct', 'why', 'dispatch',
            'counted_in_coverage', 'entered', 'dead']
    with open(os.path.join(DATA, 'thin_evidence.tsv'), 'w') as f:
        f.write('# GENERATED by tools/coverage/reachmap.py report (docs/085): V3 rows of tools/port/report.py resting on < %d counted '
                'mutants or on sampled mutants (counted + equivalent) < %d %% of the executed mutable sites. Report only: levels unchanged\n'
                % (THIN_MUTANTS, 100 * THIN_SAMPLE))
        f.write('\t'.join(cols) + '\n')
        for t in thin:
            f.write('\t'.join(str(t[c]) for c in cols) + '\n')
    md = render_md(out, fres, reach, cls, fidx, a.top)
    open(a.md or os.path.join(DATA, 'reachmap.md'), 'w').write(md)
    print('entered %d functions (%d by the counter + %d blind spots) in %d sessions (%d player-reachable; %d only in not-player-reachable %s); '
          'gaps (entered, not done) %d (%d player-reachable); dead %d (out of the denominators); live inventory %d, done %d '
          '(V3 %d [%d HWONLY excluded] + EMPTY %d + NOMUT %d + NOOUT %d + REPLACED %d; EMPTY dead %d), VACUOUS %d; attribution: %d shadowed addresses, %d weaker (%d entered); '
          'thin V3 %d; report -> %s' % (
        len(entered), len(counted), len(blind), len(reach), len(reach_ok), len(entered) - len(reach_ok), '/'.join(sorted(npr)), len(gaps),
        sum(1 for g in gaps if g['reachable']), len(dead), len(live), done_live, allc.get('V3', 0), out['hwonly_live']['v3'], allc.get('EMPTY', 0),
        allc.get('NOMUT', 0), allc.get('NOOUT', 0), allc.get('REPLACED', 0), dead_cls.get('EMPTY', 0), allc.get('VACUOUS', 0), out['attribution']['shadowed_addresses'], len(out['attribution']['weaker']),
        len(out['attribution']['weaker_entered']), len(thin), a.md or os.path.join(DATA, 'reachmap.md')))
    if SHIPPED_APPLIED:      # docs/127: a credited port production does not run is a gate failure, not just a smaller count
        print('report: FAIL shipped-port audit: %d functions would count as done but production does not run the credited '
              'code (data/shipped.tsv; reclassified UNPORTED above). Register the port, or record it in '
              'data/unshipped.tsv / data/shipped_review.tsv (docs/126, docs/127):' % len(SHIPPED_APPLIED))
        for k in sorted(SHIPPED_APPLIED, key=lambda k: (k[1], k[0])):
            print('  %s:0x%08X %-8s %s' % (k[0], k[1], SHIPPED_APPLIED[k][0], SHIPPED.get(k, '')[:140]))
        return 1
    return 0


ORDER =['V3', 'EMPTY', 'NOMUT', 'NOOUT', 'REPLACED', 'V2', 'V1', 'VACUOUS', 'UNTESTED', 'KFAIL', 'FAIL', 'LANE', 'E2E', 'SHIM', 'NATIVE', 'PLATFORM', 'UNPORTED']


def crow(c):
    return ' | '.join(str(c.get(k, 0)) for k in ORDER)


def render_md(out, fres, reach, cls, fidx, top):
    L = []
    L.append('Feature inventory (tools/coverage/features.json; anchors = doc-named ROM functions: class, '
             '`+` entered / `-` not entered in any session):\n')
    L.append('| feature | impact | entry from boot | anchors | sessions/phases | status |')
    L.append('|---|---|---|---|---|---|')
    fs = {x['id']: x for x in out['features']}
    for ft in fres:
        an = ', '.join('%s %s%s' % (a['addr'].split()[0], a['class'], '+' if a['entered'] else '-') for a in fs[ft['id']]['anchors'])
        L.append('| %s: %s | %d | %s | %s | %s | %s |' % (ft['id'], ft['name'], ft['impact'], ft['entry'], an or '-',
                 ', '.join(ft.get('reach', [])) or '-', ft.get('status', '')))
    L.append('')
    L.append('Columns: ' + ' / '.join(ORDER) + ' (docs/079 sec. 3.3); DEAD = docs/083 class a/b/e (no reference anywhere, '
             'only from dead code, library with no path): out of every denominator (docs/085).\n')
    L.append('| session | phases |')
    L.append('|---|---|')
    for s, phs in sorted(out['sessions'].items()):
        L.append('| %s | %s |' % (s, ', '.join(phs)))
    L.append('')
    L.append('**Entered by the real game in these sessions: %d of %d live inventory functions** (%d by the jump counter + %d '
             'counter blind spots, docs/083 class f; %d dead functions are out of the denominator).\n'
             % (out['entered_total'], out['live_total'], out['entered_by_counter'], len(out['entered_blind_spot']), out['dead_total']))
    L.append('| set | functions | ' + ' | '.join(ORDER) + ' | DEAD |')
    L.append('|---|---|' + '---|' * (len(ORDER) + 1))
    L.append('| entered (all sessions + blind spots) | %d | %s | 0 |' % (out['entered_total'], crow(out['entered_classes'])))
    L.append('| of which only in not-player-reachable sessions (%s: precondition poke, docs/080 sec. 8.2) | %d | %s | 0 |' % (
        '/'.join(out['not_player_reachable_sessions']), len(out['entered_only_not_player_reachable']), crow(out['entered_only_npr_classes'])))
    L.append('| never entered, live | %d | %s | 0 |' % (out['never_entered_live'], crow(out['never_entered_classes'])))
    L.append('| dead (evidence class of the dead functions; not counted) | %d | %s | %d |' % (out['dead_total'], crow(out['dead_classes']), out['dead_total']))
    L.append('| whole inventory, live | %d | %s | %d |' % (out['live_total'], crow(out['inventory_classes']), out['dead_total']))
    L.append('')
    hw = out.get('hwonly_live', {'functions': 0, 'v3': 0, 'outcomes': 0})
    L.append('HWONLY (docs/056 sec. 9, tools/port/data/hwonly.tsv): V3 %d (%d HWONLY excluded); %d live functions have %d branch '
             'outcomes excluded from their denominator (divide-check outcomes proven never to run, and the arms behind them; DMA-busy / PI-SI error status).\n'
             % (out['inventory_classes'].get('V3', 0), hw['v3'], hw['functions'], hw['outcomes']))
    L.append('Live inventory: done (V3 + EMPTY + NOMUT + NOOUT + REPLACED, docs/056 sec. 9) %d of %d; EMPTY live %d, EMPTY dead %d (not counted). Thin V3 (report only): %d. '
             'Shadowed-registry attribution: %d addresses, running code weaker than the batch-11 count at %d (data/attribution.tsv).\n'
             % (out['done_live'], out['live_total'], out['empty_live'], out['empty_dead'], out['thin_evidence']['total'],
                out['attribution']['shadowed_addresses'], len(out['attribution']['weaker'])))
    L.append('Per feature (functions entered in the feature\'s session phases; "unique" = not entered by boot/title/front-end):\n')
    L.append('| feature | impact | entered | ' + ' | '.join(ORDER) + ' | unique | unique below V3 |')
    L.append('|---|---|---|' + '---|' * len(ORDER) + '---|---|')
    for s in out['features']:
        if not s['reached']:
            continue
        ub = sum(v for k, v in s['unique_classes'].items() if k not in DONE)
        L.append('| %s | %d | %d | %s | %d | %d |' % (s['id'], s['impact'], s['functions'], crow(s['classes']), s['unique_functions'], ub))
    L.append('')
    nr = [s['id'] for s in out['features'] if not s['reached']]
    L.append('Features with no session yet (%d): %s\n' % (len(nr), ', '.join(nr)))
    L.append('Top %d gaps (entered by the real game, below V3; score = feature impact x class severity x (1 + log10(1 + calls))):\n' % top)
    L.append('| # | score | feature | class | function | subsystem | calls | hottest phase (calls/frame) | player-reachable |')
    L.append('|---|---|---|---|---|---|---|---|---|')
    for i, g in enumerate(out['gaps'][:top], 1):
        L.append('| %d | %.1f | %s | %s | %s %s `%s` | %s | %d | %s | %s |' % (i, g['score'], g['feature'], g['class'], g['image'], g['addr'],
                 g['name'], g['subsystem'], g['calls'], g['hot_phase'], 'yes' if g['reachable'] else '**no**'))
    L.append('')
    return '\n'.join(L) + '\n'


def main():
    ap = argparse.ArgumentParser()
    sp = ap.add_subparsers(dest='cmd', required=True)
    b = sp.add_parser('build'); b.add_argument('sessions', nargs='*')
    e = sp.add_parser('evidence'); e.add_argument('--build-dir'); e.add_argument('--parts')
    r = sp.add_parser('report'); r.add_argument('--md'); r.add_argument('--json'); r.add_argument('--top', type=int, default=60)
    r.add_argument('--shipped', nargs='?', const=os.path.join(DATA, 'shipped.tsv'), default=os.path.join(DATA, 'shipped.tsv'),
                   help='the shipped-port audit findings (tools/coverage/shipped.py output, default data/shipped.tsv): '
                        'non-REVIEWED findings are not credited (docs/126); applied by default (docs/127)')
    r.add_argument('--no-shipped', action='store_true', help='do not apply the shipped-port audit (exploration only)')
    a = ap.parse_args()
    rc = {'build': cmd_build, 'evidence': cmd_evidence, 'report': cmd_report}[a.cmd](a)
    sys.exit(rc or 0)


if __name__ == '__main__':
    main()
