#!/usr/bin/env python3
"""reachmap.py — whole-game reach map: which ROM functions each feature runs, joined with
the project evidence levels (docs/079).

  reachmap.py build  [SESSION ...]   dumps/cov10/runs/<s>/*.cov -> tools/coverage/data/reach/<s>.tsv
  reachmap.py evidence [--build-dir DIR]
                                     refresh tools/coverage/data/evidence.tsv from tools/port/report.py
                                     (default GC_BUILD_DIR); the committed snapshot is what `report` reads
  reachmap.py report [--md FILE] [--json FILE] [--top N]
                                     join reach/*.tsv + evidence.tsv + features.json + the function
                                     inventory -> data/reachmap.json, data/gaps.tsv and the Markdown
                                     report (default tools/coverage/data/reachmap.md)

`report` needs only committed files (works from a clean checkout); `build` needs the local
session output of run_sessions.py; `evidence` needs a gamecore build dir.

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
DATA = os.path.join(HERE, 'data')
REACH = os.path.join(DATA, 'reach')
INV = os.path.join(ROOT, 'tools/plan/inventory/functions.csv')
EVID = os.path.join(DATA, 'evidence.tsv')
FEAT = os.path.join(HERE, 'features.json')
RUNS = os.path.join(ROOT, 'dumps/cov10/runs')
OVL_LO, OVL_HI = 0x8038A400, 0x803C0000
MINPHASE = 300      # frames; shorter phases (boot, load) only attribute what runs nowhere else

# evidence classes, worst first (severity used for the gap ranking)
SEVERITY = {'UNPORTED': 6, 'FAIL': 6, 'KFAIL': 5, 'UNTESTED': 5, 'VACUOUS': 4, 'E2E': 4, 'V1': 3, 'LANE': 3,
            'PLATFORM': 3, 'SHIM': 2, 'NATIVE': 1, 'V2': 1, 'V3': 0, 'EMPTY': 0}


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
    os.replace(tmp, EVID)
    meta = {'source': 'tools/port/report.py --tsv', 'GC_BUILD_DIR': env.get('GC_BUILD_DIR', '(default)'),
            'rows': sum(1 for _ in open(EVID)) - 1}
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
    for each address of the merged wave 1 + wave 2 table. tools/port/merge.py writes it into a scratch dir."""
    global _PROD
    if _PROD is None:
        import tempfile
        out = tempfile.mkdtemp(prefix='reachmap-merge-')
        subprocess.check_call([sys.executable, os.path.join(ROOT, 'tools/port/merge.py'), '--out', out],
                              stdout=subprocess.DEVNULL)
        _PROD = {int(r['addr'], 16): (r['part'], r['name'])
                 for r in csv.DictReader(open(os.path.join(out, 'manifest.tsv')), delimiter='\t')}
    return _PROD


def shipped(r):
    """is this report.py row the port registry_prod.c ships for its address (same part and name)?"""
    a = int(r['addr'], 16) if r.get('addr') else None
    return a is not None and prod_registry().get(a) == (r['part'], r['name'])


CRANK = {'EMPTY': 10, 'V3': 10, 'V2': 9, 'V1': 8, 'LANE': 7, 'VACUOUS': 6, 'E2E': 5, 'KFAIL': 4, 'UNTESTED': 3, 'FAIL': 2}


def ev_class(f, by_addr, by_name, lane):
    """-> (class, source, lane_name). The strongest of: the docs/070 evidence row (generated ports) and
    the lane evidence (lane_evidence.py: hand-port registries + lane level tables). A lane V3 beats a
    weaker generated-twin row; a generated V1 beats a lane port without a stated level. A report row whose
    port does not ship (not the registry_prod.c entry of its address, e.g. a wave2/<batch>/unvalidated/
    candidate) is not evidence for the address when a lane hand port of it is registered: the shipped
    implementation wins (batch 11 audit: 0x800DFBA0 / 0x800DFB08, docs/082 sec. 1.7)."""
    cands = []
    r = None
    if f['image'] in ('static', 'game'):
        r = by_addr.get(f['start'])
        if r is None:
            for n in [f['name']] + [x for x in f['alt_names'].split(';') if x]:
                if n in by_name and not by_name[n]['addr']:
                    r = by_name[n]
                    break
    if r is not None:
        lv = r['level']
        if lv in ('V1', 'V2', 'V3', 'EMPTY'):     # EMPTY (verified): docs/056 sec. 9, tools/port/empty.py
            c = lv
        elif r['verdict'] in ('FAIL', 'KFAIL', 'UNTESTED'):
            c = r['verdict']
        else:
            c = 'VACUOUS' if r['evidence'] == 'VACUOUS' else 'UNTESTED'
        cands.append((c, 'report:' + r['part']))
    le, lname = lane.get(f['image'], f['start'])
    if r is not None and cands and lane.registered(f['image'], f['start']) and not shipped(r):
        cands = []                                  # non-shipped twin of a registered hand port
    if le:
        cands.append((le['level'], 'lane:' + le['source']))
    if cands:
        c, src = max(cands, key=lambda cs: CRANK[cs[0]])
        return c, src, lname
    a = f['start']
    if f['image'] in ('static', 'game') and a in SHIMS:
        return 'SHIM', 'docs/060 shim table', None
    if f['image'] in ('static', 'game') and a in BOOTSPINE:
        return 'LANE', 'docs/072', None
    if f['subsystem'] == 'libgcc':
        return 'NATIVE', 'libgcc helper', None
    if f['subsystem'] == 'inflate':
        return 'LANE', 'docs/072 inflate endpoints', None
    if (f.get('gamecore_state') or '').startswith(('validated', 't3-validated')):
        return 'LANE', 'inventory gamecore_state (stale; no registry entry)', None
    if f['subsystem'] == 'libultra':
        return 'PLATFORM', 'libultra, docs/056 sec. 9', None
    return 'UNPORTED', '-', None


def _addrs(path, lo=None, hi=None):
    """every 0x8XXXXXXX literal in a file (optionally between two marker lines)"""
    p = os.path.join(ROOT, path)
    if not os.path.exists(p):
        return set()
    t = open(p).read()
    if lo:
        i = t.find(lo)
        t = t[i:t.find(hi, i)] if i >= 0 else ''
    return {int(x, 16) for x in re.findall(r'0x(8[0-9A-Fa-f]{7})', t)}


SHIMS = _addrs('gamecore/ported/shims/shims.c')
BOOTSPINE = _addrs('docs/072-boot-main-loop.md', '| `boot_spine.c`', '| `boot_libultra.c`')


# ---------------------------------------------------------------- report
def cmd_report(a):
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
    # every function entered anywhere
    entered = defaultdict(int)
    where = defaultdict(Counter)
    for s, phs in reach.items():
        for ph, d in phs.items():
            for k, n in d.items():
                entered[k] += n
                where[k]['%s/%s' % (s, ph)] += n
    lane = lane_evidence.load()
    cls, csrc, lname = {}, {}, {}
    for r in fns:
        k = (r['image'], r['start'])
        cls[k], csrc[k], ln = ev_class(r, by_addr, by_name, lane)
        if ln:
            lname[k] = ln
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
    # baseline sets for "unique to feature": everything reached by the boot/frontend phases
    base = set()
    for s, phs in reach.items():
        for ph in ('boot', 'frontend', 'title'):
            base |= set(phs.get(ph, {}))
    # gaps: entered functions whose class is not V3, ranked by the most important feature reaching them
    gaps = []
    for k, n in entered.items():
        c = cls.get(k)
        if c is None or c in ('V3', 'EMPTY'):     # done = V3 + EMPTY (docs/056 sec. 9)
            continue
        f = fidx[k]
        # attribution: the phase that calls k most per frame ("hottest"); its feature = the first feature
        # (features.json order) whose reach lists that phase; else the highest-impact feature reaching k
        cand = [pn for pn in where[k].items() if pframes.get(pn[0], 0) >= MINPHASE] or list(where[k].items())
        # attribute to a player-reachable phase when the function has one (not to a precondition-poke session)
        cand = [pn for pn in cand if pn[0].split('/')[0] not in npr] or cand
        hot = max(cand, key=lambda pn: pn[1] / max(1, pframes.get(pn[0], 1)))[0]
        hs, hp = hot.split('/')
        best = None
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
        imp = best['impact'] if best else 1
        score = imp * SEVERITY[c] * (1 + math.log10(1 + n))
        gaps.append({'image': k[0], 'addr': '0x%08X' % k[1], 'name': lname.get(k, f['name']), 'inventory_name': f['name'],
                     'subsystem': f['subsystem'], 'class': c, 'source': csrc[k], 'calls': n, 'feature': best['id'] if best else '-', 'impact': imp,
                     'score': round(score, 2), 'hot_phase': hot, 'phases': [p for p, _ in where[k].most_common(6)], 'n_phases': len(where[k]),
                     'reachable': any(p.split('/')[0] not in npr for p in where[k])})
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
                            'entered': bool(k and any(k in reach[s][p] for s in reach for p in reach[s]))})
        summ.append({'id': ft['id'], 'impact': ft['impact'], 'reached': bool(ft['_set']), 'functions': len(ft['_set']),
                     'classes': dict(st), 'unique_functions': len(uniq), 'unique_classes': dict(su), 'anchors': anchors})
    total = Counter(cls[k] for k in entered if k in cls)
    allc = Counter(cls.values())
    never = Counter(c for k, c in cls.items() if k not in entered)
    reach_ok = {k for k in entered if any(p.split('/')[0] not in npr for p in where[k])}
    out = {'sessions': {s: sorted(phs) for s, phs in reach.items()}, 'entered_total': len(entered),
           'not_player_reachable_sessions': sorted(npr), 'entered_player_reachable': len(reach_ok),
           'entered_only_not_player_reachable': sorted('%s:0x%08X' % k for k in entered if k not in reach_ok),
           'entered_only_npr_classes': dict(Counter(cls[k] for k in entered if k not in reach_ok and k in cls)),
           'entered_classes': dict(total), 'inventory_classes': dict(allc), 'never_entered_classes': dict(never), 'features': summ, 'gaps': gaps,
           'never_entered': sorted('%s:0x%08X' % k for k in cls if k not in entered)}
    jp = a.json or os.path.join(DATA, 'reachmap.json')
    json.dump(out, open(jp, 'w'), indent=1)
    with open(os.path.join(DATA, 'gaps.tsv'), 'w') as f:
        f.write('rank\tscore\tfeature\timpact\tclass\tlevel_source\timage\taddr\tname\tinventory_name\tsubsystem\tcalls\thot_phase\tphases\treachable\n')
        for i, g in enumerate(gaps, 1):
            f.write('%d\t%.2f\t%s\t%d\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%d\t%s\t%s\t%s\n' % (i, g['score'], g['feature'], g['impact'], g['class'], g['source'],
                    g['image'], g['addr'], g['name'], g['inventory_name'], g['subsystem'], g['calls'], g['hot_phase'], ' '.join(g['phases'][:6]),
                    'yes' if g['reachable'] else 'no (only %s: precondition poke)' % '/'.join(sorted(npr))))
    with open(os.path.join(DATA, 'levels.tsv'), 'w') as f:      # every inventory function: class + level source
        f.write('image\taddr\tname\tclass\tlevel_source\tentered_calls\n')
        for k in sorted(cls, key=lambda k: (k[1], k[0])):
            f.write('%s\t0x%08X\t%s\t%s\t%s\t%d\n' % (k[0], k[1], lname.get(k, fidx[k]['name']), cls[k], csrc[k], entered.get(k, 0)))
    md = render_md(out, fres, reach, cls, fidx, a.top)
    open(a.md or os.path.join(DATA, 'reachmap.md'), 'w').write(md)
    print('entered %d functions in %d sessions (%d player-reachable; %d only in not-player-reachable %s); '
          'gaps (entered, below V3/EMPTY) %d (%d player-reachable); report -> %s' % (
        len(entered), len(reach), len(reach_ok), len(entered) - len(reach_ok), '/'.join(sorted(npr)), len(gaps),
        sum(1 for g in gaps if g['reachable']), a.md or os.path.join(DATA, 'reachmap.md')))


ORDER = ['V3', 'EMPTY', 'V2', 'V1', 'VACUOUS', 'UNTESTED', 'KFAIL', 'FAIL', 'LANE', 'E2E', 'SHIM', 'NATIVE', 'PLATFORM', 'UNPORTED']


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
    L.append('Columns: ' + ' / '.join(ORDER) + ' (docs/079 sec. 3.3).\n')
    L.append('| session | phases |')
    L.append('|---|---|')
    for s, phs in sorted(out['sessions'].items()):
        L.append('| %s | %s |' % (s, ', '.join(phs)))
    L.append('')
    L.append('**Entered by the real game in these sessions: %d of %d inventory functions.**\n' % (out['entered_total'], len(cls)))
    L.append('| set | functions | ' + ' | '.join(ORDER) + ' |')
    L.append('|---|---|' + '---|' * len(ORDER))
    L.append('| entered (all sessions) | %d | %s |' % (out['entered_total'], crow(out['entered_classes'])))
    L.append('| of which only in not-player-reachable sessions (%s: precondition poke, docs/080 sec. 8.2) | %d | %s |' % (
        '/'.join(out['not_player_reachable_sessions']), len(out['entered_only_not_player_reachable']), crow(out['entered_only_npr_classes'])))
    L.append('| never entered | %d | %s |' % (len(cls) - out['entered_total'], crow(out['never_entered_classes'])))
    L.append('| whole inventory | %d | %s |' % (len(cls), crow(out['inventory_classes'])))
    L.append('')
    L.append('Per feature (functions entered in the feature\'s session phases; "unique" = not entered by boot/title/front-end):\n')
    L.append('| feature | impact | entered | ' + ' | '.join(ORDER) + ' | unique | unique below V3 |')
    L.append('|---|---|---|' + '---|' * len(ORDER) + '---|---|')
    for s in out['features']:
        if not s['reached']:
            continue
        ub = sum(v for k, v in s['unique_classes'].items() if k not in ('V3', 'EMPTY'))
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
    e = sp.add_parser('evidence'); e.add_argument('--build-dir')
    r = sp.add_parser('report'); r.add_argument('--md'); r.add_argument('--json'); r.add_argument('--top', type=int, default=60)
    a = ap.parse_args()
    {'build': cmd_build, 'evidence': cmd_evidence, 'report': cmd_report}[a.cmd](a)


if __name__ == '__main__':
    main()
