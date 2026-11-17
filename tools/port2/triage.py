#!/usr/bin/env python3
"""tools/port2/triage.py — wave-2 worklist: candidate C sources, parse/transform
check, and 5 byte-balanced batches.

Wave 2 bar: behavioural identity with the ROM (mipsi oracle), not byte-identical
compilation. So any C body for a function — non-matching draft, provisional
group body, earlier per-function attempt, m2c/ghidra output — is a candidate if,
after transform, the oracle agrees with the ROM on real states.

Read-only inputs: tools/coverage/data/functions.csv, SFRush2049-decomp/ (never
written), tools/port/port.py (imported as a library; never modified). The shim
generator game/runtime/shims/gen_shims.py imports this module for stage().
Writes only: tools/port2/{batches/*.txt,triage.json}; scratch in
$PP2_SCRATCH (default $TMPDIR/port2-triage).

Usage: python3 -B tools/port2/triage.py [--no-check] [-j N]
"""
import collections, csv, json, multiprocessing, os, re, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
DECOMP = os.path.join(ROOT, 'SFRush2049-decomp')
INV = os.path.join(ROOT, 'tools/coverage/data')
SCRATCH = os.environ.get('PP2_SCRATCH', os.path.join(tempfile.gettempdir(), 'port2-triage'))
sys.dont_write_bytecode = True

# ------------------------------------------------------------------ population
def load_rows():
    return list(csv.DictReader(open(os.path.join(INV, 'functions.csv'))))


def population(rows):
    """(a) game image, not byte-matched, minus gamecore hand-validated;
       (b) static-image audio (MusyX CPU engine) byte-matched + audio draft-c."""
    A, B, skipped = [], [], []
    for r in rows:
        if r['image'] == 'game' and r['match_state'] in ('draft-c', 'provisional', 'unmatched'):
            if r['gamecore_state'] == 'validated':
                skipped.append(r)
            else:
                r['_pop'] = 'a'
                A.append(r)
        elif r['image'] == 'static' and r['subsystem'] == 'audio' and \
                r['match_state'] in ('matched', 'matched-standalone', 'draft-c'):
            r['_pop'] = 'b'
            B.append(r)
    return A, B, skipped


def names_of(r):
    ns = [r['name']] + [n for n in r['alt_names'].split('|') if n]
    fa = 'func_%08X' % int(r['addr'], 16)
    if fa not in ns:
        ns.append(fa)
    return ns


# ------------------------------------------------------------------ source index
DEF_RE = re.compile(r'^(?![ \t#}/])[^;{}()=\n]*?\b([A-Za-z_]\w*)\s*\(([^;{}]|\n){0,600}?\)\s*(?:\n\s*)?\{', re.M)
KW = {'if', 'for', 'while', 'switch', 'return', 'sizeof', 'do', 'else'}


def kind_of(rel):
    if rel.startswith('src/'):
        return 'draft_c'
    if rel.startswith('cloud/matches/'):
        return 'standalone'
    if rel.startswith('m2c_output/'):
        return 'm2c'
    return 'attempt'


def index_sources(wanted):
    """name -> [(kind, relpath)] for every C definition of a wanted name."""
    idx = collections.defaultdict(list)
    roots = ['src', 'cloud/matches', 'cloud/work', 'work', 'decomp_me_scratches', 'm2c_output']
    for root in roots:
        for dp, dn, fn in os.walk(os.path.join(DECOMP, root)):
            for f in fn:
                if not f.endswith('.c'):
                    continue
                p = os.path.join(dp, f)
                try:
                    txt = open(p, errors='replace').read()
                except OSError:
                    continue
                rel = os.path.relpath(p, DECOMP)
                for m in DEF_RE.finditer(txt):
                    n = m.group(1)
                    if n in wanted and n not in KW:
                        idx[n].append((kind_of(rel), rel))
    return idx


def ghidra_index():
    p = os.path.join(DECOMP, 'ghidra_output/all_functions_clean.c')
    txt = open(p, errors='replace').read()
    out = {}
    starts = [(m.start(), int(m.group(1), 16)) for m in
              re.finditer(r'^[A-Za-z_][\w \*]*?\bFUN_([0-9a-f]{8})\s*\(', txt, re.M)]
    for i, (s, a) in enumerate(starts):
        e = starts[i + 1][0] if i + 1 < len(starts) else len(txt)
        out[0x80000000 | a] = txt[s:e]
    return out


def attempt_rank(rel, names):
    """Prefer attempts whose directory/file is named after the function, then
    files called matched/best/final, then shorter paths."""
    low = rel.lower()
    named = any(n.lower() in low for n in names)
    good = any(k in os.path.basename(low) for k in ('match', 'best', 'final', 'base'))
    return (0 if named else 1, 0 if good else 1, rel.count('/'), rel)


def candidates(r, idx, prov, ghid):
    names = names_of(r)
    out = []
    seen = set()

    def add(kind, rel, sym):
        if (rel, sym) in seen:
            return
        seen.add((rel, sym))
        out.append({'kind': kind, 'path': rel, 'sym': sym})
    # 1. the inventory's own source (matched C for (b), draft C for draft-c);
    #    match_source may list several files ('a.c; b.c')
    for ms in r['match_source'].split(';'):
        ms = ms.strip().replace('SFRush2049-decomp/', '')
        if r['match_state'] in ('matched', 'matched-standalone', 'draft-c') and ms.endswith('.c') \
                and os.path.exists(os.path.join(DECOMP, ms)):
            sym = next((n for n in names for k, rel in idx.get(n, []) if rel == ms), r['name'])
            add('matched_c' if r['match_state'].startswith('matched') else 'draft_c', ms, sym)
    # 2. any other src/ draft (alt names included)
    for n in names:
        for k, rel in idx.get(n, []):
            if k == 'draft_c':
                add('draft_c', rel, n)
    # 3. provisional body (group with stand-in callers)
    pv = None
    for n in names:
        if n in prov:
            pv = prov[n]
    if pv:
        ev = pv.get('evidence', '')
        evd = os.path.join(DECOMP, ev)
        if os.path.isdir(evd):
            for f in sorted(os.listdir(evd)):
                if f.endswith('.c'):
                    rel = os.path.relpath(os.path.join(evd, f), DECOMP)
                    for n in names:
                        if (('attempt', rel) in idx.get(n, []) or ('standalone', rel) in idx.get(n, [])):
                            add('provisional', rel, n)
    # 4. standalone + earlier attempts (best-named first, max 3)
    att = []
    for n in names:
        for k, rel in idx.get(n, []):
            if k in ('standalone', 'attempt'):
                att.append((attempt_rank(rel, names), k, rel, n))
    for _, k, rel, n in sorted(att)[:3]:
        add(k, rel, n)
    r['_n_attempts'] = len({a[2] for a in att})
    # 5. m2c output
    for n in names:
        for k, rel in idx.get(n, []):
            if k == 'm2c':
                add('m2c', rel, n)
    # 6. ghidra (static image only: its FUN_ addresses past the static image are raw ROM bytes)
    a = int(r['addr'], 16)
    if r['image'] == 'static' and a in ghid:
        add('ghidra', 'ghidra_output/all_functions_clean.c', 'FUN_%08x' % (a & 0xFFFFFF))
    return out


# ------------------------------------------------------------------ checks
CLANG = ['clang', '-target', 'mips-unknown-linux-gnu', '-fsyntax-only', '-funsigned-char',
         '-std=gnu89', '-w', '-Wno-error=int-conversion', '-Wno-error=return-mismatch',
         '-Wno-error=implicit-function-declaration', '-Wno-error=incompatible-pointer-types']

M2C_PRELUDE = '''#include "types.h"
#include "m2c_types.h"
#define M2C_ERROR(x) 0
#define M2C_BREAK(x) ((void)0)
#define M2C_TRAP_IF(x) ((void)0)
#define M2C_FIELD(expr, type, off) (*(type)((u8 *)(expr) + (off)))
#define M2C_STRUCT_COPY(a, b) ((void)0)
#define M2C_LWL(x) 0
#define M2C_LWR(x) 0
#define M2C_CARRY 0
'''

GHIDRA_PRELUDE = '''typedef unsigned char undefined, undefined1, byte, uchar, bool;
typedef unsigned short undefined2, ushort, word;
typedef unsigned int undefined4, uint, dword;
typedef unsigned long long undefined8, ulonglong, qword;
typedef long long longlong;
typedef int code(void);
typedef float float4;
typedef unsigned long long undefined3, undefined5, undefined6, undefined7;
#define true 1
#define false 0
'''


def m2c_fixup(text):
    """m2c '?' unknown types -> s32 (only in type positions: start of decl,
    after '(' or ',' or extern/static), so ternaries survive."""
    text = re.sub(r'(^|[(,]\s*|\b(?:extern|static)\s+)\?(?=[\s*)])', r'\1s32', text, flags=re.M)
    return M2C_PRELUDE + text


def ghidra_fixup(body):
    body = '\n'.join(l for l in body.splitlines() if '(GhidraScript)' not in l)
    ids = sorted(set(re.findall(r'\b(_?(?:DAT|PTR|UNK)_[0-9a-fA-F]{6,8}\w*)\b', body)))
    calls = sorted(set(re.findall(r'\b(FUN_[0-9a-f]{8})\s*\(', body)) - set(re.findall(r'^\S.*?\b(FUN_[0-9a-f]{8})\s*\(', body, re.M)[:1]))
    decl = ''.join('extern undefined4 %s;\n' % i for i in ids)
    decl += ''.join('extern int %s();\n' % c for c in calls)
    return GHIDRA_PRELUDE + decl + body


def check_one(job):
    """job: dict(kind, path, sym, key, text?). Returns (key, parse, port, why)."""
    try:
        return _check_one(job)
    except Exception as e:
        return job['key'], 'x', 'check-error: %s: %s' % (type(e).__name__, str(e)[:120])


SHIM = '#define __unaligned\n'          # IDO qualifier clang does not know
LIBC_STUBS = {   # <hdr> -> stub (mips target has no sysroot; attempts include host libc headers)
    'assert.h': '#define assert(x) ((void)0)\n',
    'stdio.h': 'int printf(const char *, ...);\nint sprintf(char *, const char *, ...);\n',
    'string.h': 'void *memcpy(void *, const void *, unsigned int);\nvoid *memset(void *, int, unsigned int);\n'
                'unsigned int strlen(const char *);\nchar *strcpy(char *, const char *);\n'
                'int memcmp(const void *, const void *, unsigned int);\nint strcmp(const char *, const char *);\n',
    'stdlib.h': 'void abort(void);\nint abs(int);\n',
}
ANON_RE = re.compile(r'\b(struct|union)\s*\{')


def _skip(text, i):
    """index just past a comment / string / char literal starting at i, else None."""
    if text.startswith('/*', i):
        j = text.find('*/', i + 2)
        return len(text) if j < 0 else j + 2
    if text.startswith('//', i):
        j = text.find('\n', i)
        return len(text) if j < 0 else j
    if text[i] in '"\'':
        q, j = text[i], i + 1
        while j < len(text) and text[j] != q:
            j += 2 if text[j] == '\\' else 1
        return j + 1
    return None


def match_brace(text, i):
    """text[i] == '{' -> index of its matching '}'."""
    depth = 0
    while i < len(text):
        k = _skip(text, i)
        if k is not None:
            i = k
            continue
        if text[i] == '{':
            depth += 1
        elif text[i] == '}':
            depth -= 1
            if depth == 0:
                return i
        i += 1
    return -1


def slice_to(text, sym, drop=()):
    """tools/port2 pre-pass: keep every declaration but only the target's body;
    every other function definition becomes a prototype (its calls then go
    through pp_call like any cross-file callee). Lets one function out of a
    catch-all draft that does not parse as a whole, and keeps stand-in callees
    of group files from being emitted as static copies."""
    out, pos, found = [], 0, False
    for m in DEF_RE.finditer(text):
        if m.start() < pos:
            continue
        ob = m.end() - 1
        cb = match_brace(text, ob)
        if cb < 0:
            break
        out.append(text[pos:ob])
        if m.group(1) == sym and not found:
            out.append(text[ob:cb + 1])
            found = True
        elif m.group(1) in drop:      # conflicting re-declaration: drop it whole
            out[-1] = out[-1][:m.start() - pos]
        else:
            out.append(';')
        pos = cb + 1
    out.append(text[pos:])
    return ''.join(out) if found else None


def stage(job, d):
    """materialise the candidate in scratch dir d: fixups + header symlinks so
    port.py's own scratch copy (d/pp_<name>) resolves local includes."""
    path = os.path.join(DECOMP, job['path'])
    if job['kind'] == 'ghidra':
        text, name = ghidra_fixup(job['text']), 'ghidra_%s.c' % job['sym']
    elif job['kind'] == 'm2c':
        text, name = m2c_fixup(open(path, errors='replace').read()), 'm2c_' + os.path.basename(path)
    else:
        text, name = open(path, errors='replace').read(), os.path.basename(path)
    for h, body in LIBC_STUBS.items():
        g = 'PP2_' + re.sub(r'\W', '_', h).upper()
        open(os.path.join(d, 'pp2_' + h), 'w').write('#ifndef %s\n#define %s\n%s#endif\n' % (g, g, body))
        text = re.sub(r'#\s*include\s*<%s>' % re.escape(h), '#include "pp2_%s"' % h, text)
    # inline quote-included headers that hold anonymous struct/union members:
    # port.py names anonymous tags only in the main file text (upstream fix 4)
    def inline(m):
        for hd in (os.path.dirname(path), os.path.join(DECOMP, 'include')):
            hp = os.path.join(hd, m.group(1))
            if os.path.isfile(hp):
                ht = open(hp, errors='replace').read()
                if ANON_RE.search(ht):
                    return '/* pp2: inlined %s */\n%s\n' % (m.group(1), ht)
                return m.group(0)
        return m.group(0)
    text = re.sub(r'^\s*#\s*include\s*"([^"]+)"[^\n]*', inline, text, flags=re.M)
    for hd in (os.path.dirname(path), os.path.join(DECOMP, 'src'), os.path.join(DECOMP, 'src/rom')):
        if os.path.isdir(hd):
            for f in os.listdir(hd):
                if f.endswith('.h') and not os.path.exists(os.path.join(d, f)):
                    os.symlink(os.path.join(hd, f), os.path.join(d, f))
    return SHIM + text, name


def _check_one(job):
    sys.path.insert(0, os.path.join(ROOT, 'tools/port'))
    import port as P
    d = os.path.join(SCRATCH, job['key'])
    if os.path.isdir(d):
        import shutil
        shutil.rmtree(d)
    os.makedirs(d)
    text, name = stage(job, d)
    inc = ['-I', d, '-I', os.path.join(DECOMP, 'include'),
           '-I', os.path.dirname(os.path.join(DECOMP, job['path'])), '-I', os.path.join(DECOMP, 'src')]

    def parse(t, nm):
        f = os.path.join(d, nm)
        open(f, 'w').write(t)
        open(os.path.join(d, 'chk_' + nm), 'w').write(P.preprocess(t))
        r = subprocess.run(CLANG + inc + [os.path.join(d, 'chk_' + nm)], capture_output=True, text=True)
        if r.returncode == 0:
            return f, ''
        err = next((l for l in r.stderr.splitlines() if 'error' in l), r.stderr[:160])
        return None, re.sub(r'^.*?error: ', '', err)[:140]

    def port(f):
        try:
            P.port(f, os.path.join(d, 'out.c'), only=[job['sym']], scratch=d)
            return True, ''
        except P.Unsupported as e:
            return False, str(e).replace('\n', ' ')[:140]
        except Exception as e:   # transform crash = refusal, recorded as such
            return False, 'crash %s: %s' % (type(e).__name__, str(e)[:120])

    f, perr = parse(text, name)
    if f and job['kind'] == 'ghidra':
        return job['key'], 'p', 'ghidra: parses; never port-attempted'
    why = []
    if f:
        ok, e = port(f)
        if ok:
            return job['key'], 'P', ''
        why.append('port: ' + e)
    else:
        why.append('parse: ' + perr)
    if job['kind'] == 'ghidra':
        return job['key'], 'x', why[0]
    drop = set()
    for _ in range(40):
        st = slice_to(text, job['sym'], drop)
        if st is None:
            return job['key'], ('p' if f else 'x'), '; '.join(why + ['slice: target body not found'])
        fs, serr = parse(st, 'slice_' + name)
        m = re.match(r"conflicting types for '(\w+)'", serr)
        if fs or not m or m.group(1) in drop or m.group(1) == job['sym']:
            break
        drop.add(m.group(1))
    if not fs:
        return job['key'], ('p' if f else 'x'), '; '.join(why + ['slice parse: ' + serr])
    ok, e = port(fs)
    if ok:
        return job['key'], 'S', '; '.join(why)
    return job['key'], 'p', '; '.join(why + ['slice port: ' + e])


# ------------------------------------------------------------------ call graph
def call_edges(rows):
    sys.exit('triage.py: the batch call graph needed the retired inventory builder (ROM image and jal decoding); '
             'the batches are fixed (tools/port2/batches/*.txt, triage.json)')
    keys = {(r['image'], int(r['addr'], 16)): r for r in rows if r['image'] in ('static', 'game')}
    edges = collections.defaultdict(set)
    for (img, a), r in keys.items():
        words = BI.func_words(imgs, img, a, int(r['size']))
        jal, tail, _, _ = BI.decode_function(words, a)
        for t in jal | tail:
            for ti in ('game', 'static'):
                if (ti, t) in keys and t != a:
                    edges[(img, a)].add((ti, t))
    return keys, edges


# ------------------------------------------------------------------ batching
SEEDS = [  # (batch name, game subsystems that seed it)
    ('vehicle', {'physics', 'ai', 'race', 'track', 'camera'}),
    ('ui', {'frontend', 'modes', 'hud', 'input', 'battle'}),
    ('world', {'render', 'effects', 'objects'}),
    ('loop', {'game_loop'}),
]


def make_batches(A, B, keys, edges):
    k = lambda r: (r['image'], int(r['addr'], 16))
    sub2b = {s: b for b, ss in SEEDS for s in ss}
    batch = {}
    # MusyX batch: static audio (b) + game-image audio (a): the game-side sound
    # layer is MusyX's direct caller set.
    for r in B:
        batch[k(r)] = 'musyx'
    for r in A:
        if r['subsystem'] == 'audio':
            batch[k(r)] = 'musyx'
        elif r['subsystem'] in sub2b:
            batch[k(r)] = sub2b[r['subsystem']]
    # label every function in the image graph (matched ones too) by subsystem
    lab = {kk: ('musyx' if rr['subsystem'] == 'audio' else sub2b.get(rr['subsystem']))
           for kk, rr in keys.items()}
    und = collections.defaultdict(set)
    for a, bs in edges.items():
        for b in bs:
            und[a].add(b)
            und[b].add(a)
    unk = [r for r in A if k(r) not in batch]
    # label propagation over the whole call graph for unlabelled nodes
    for _ in range(12):
        changed = False
        for kk in sorted(keys):
            if lab.get(kk) or keys[kk]['image'] != 'game':
                continue
            c = collections.Counter(lab[n] for n in sorted(und[kk]) if lab.get(n))
            if c:
                lab[kk] = c.most_common(1)[0][0]
                changed = True
        if not changed:
            break
    # address-nearest labelled game neighbour for the rest (TU locality)
    glab = sorted((a, lab[(img, a)]) for (img, a) in keys if img == 'game' and lab.get((img, a)))
    import bisect
    ga = [a for a, _ in glab]
    for r in unk:
        kk = k(r)
        if not lab.get(kk):
            a = kk[1]
            i = bisect.bisect_left(ga, a)
            cand = [glab[j] for j in (i - 1, i) if 0 <= j < len(glab)]
            lab[kk] = min(cand, key=lambda t: abs(t[0] - a))[1]
        batch[kk] = lab[kk] if lab[kk] != 'musyx' else 'loop'
        r['_affinity'] = lab[kk]
    # units = connected components of unknown-subsystem functions inside the
    # population (keep their direct call chains together), then rebalance the
    # four game batches to ~equal bytes by moving whole units.
    pop = {k(r): r for r in A + B}
    unkset = {k(r) for r in unk}
    comp, units = {}, []
    for s in sorted(unkset):
        if s in comp:
            continue
        st, u = [s], []
        comp[s] = len(units)
        while st:
            x = st.pop()
            u.append(x)
            for y in sorted(und[x]):
                if y in unkset and y not in comp:
                    comp[y] = len(units)
                    st.append(y)
        units.append(u)
    size = lambda kk: int(pop[kk]['size'])
    game_b = [b for b, _ in SEEDS]
    tot = lambda b: sum(size(x) for x in pop if batch[x] == b)
    target = sum(tot(b) for b in game_b) / len(game_b)

    def affinity(u, b):
        return sum(1 for x in u for y in und[x] if batch.get(y, lab.get(y)) == b)
    for _ in range(200):
        t = {b: tot(b) for b in game_b}
        hi = max(game_b, key=t.get)
        lo = min(game_b, key=t.get)
        if t[hi] - t[lo] < 0.06 * target:
            break
        movable = [u for u in units if batch[u[0]] == hi]
        gap = (t[hi] - t[lo]) / 2
        best = None
        for u in movable:
            us = sum(size(x) for x in u)
            if us > gap * 1.6:
                continue
            score = (affinity(u, hi) - affinity(u, lo), abs(gap - us))
            if best is None or score < best[0]:
                best = (score, u)
        if best is None:
            break
        for x in best[1]:
            batch[x] = lo
    return batch


def depth_order(members, edges, pop):
    """Leaf-first: topological over population-internal call edges (callees
    before callers), ties by inventory call_depth then address."""
    mem = set(members)
    indeg = {m: 0 for m in members}
    rev = collections.defaultdict(set)
    for m in members:
        for c in edges.get(m, ()):
            if c in mem:
                indeg[m] += 1        # m waits for its callee c
                rev[c].add(m)
    key = lambda m: (int(pop[m]['call_depth'] or 0), m[1])
    ready = sorted([m for m in members if indeg[m] == 0], key=key)
    out = []
    import heapq
    h = [(key(m), m) for m in ready]
    heapq.heapify(h)
    while h:
        _, m = heapq.heappop(h)
        out.append(m)
        for p in rev[m]:
            indeg[p] -= 1
            if indeg[p] == 0:
                heapq.heappush(h, (key(p), p))
    rest = sorted([m for m in members if m not in set(out)], key=key)   # recursion cycles
    return out + rest


# ------------------------------------------------------------------ main
def tok(c):
    st = c.get('status', '?')
    return '%s=%s:%s[%s]' % (c['kind'], c['path'], c['sym'], st)


def main():
    args = sys.argv[1:]
    check = '--no-check' not in args
    jobs_n = int(args[args.index('-j') + 1]) if '-j' in args else max(2, (os.cpu_count() or 4) - 2)
    rows = load_rows()
    A, B, skipped = population(rows)
    wanted = set()
    for r in A + B:
        wanted.update(names_of(r))
    print('indexing decomp C sources ...', flush=True)
    idx = index_sources(wanted)
    prov = json.load(open(os.path.join(DECOMP, 'cloud/work/frontier/provisional.json')))
    ghid = ghidra_index()
    for r in A + B:
        r['_cands'] = candidates(r, idx, prov, ghid)
    # checks
    jobs = []
    for r in A + B:
        for i, c in enumerate(r['_cands']):
            key = '%s_%d' % (r['addr'], i)
            c['key'] = key
            j = dict(c)
            if c['kind'] == 'ghidra':
                j['text'] = ghid[int(r['addr'], 16)]
            jobs.append(j)
    res = {}
    if check:
        os.makedirs(SCRATCH, exist_ok=True)
        print('checking %d candidates with %d workers ...' % (len(jobs), jobs_n), flush=True)
        with multiprocessing.Pool(jobs_n) as pool:
            for n, (key, st, why) in enumerate(pool.imap_unordered(check_one, jobs, chunksize=2)):
                res[key] = (st, why)
                if n % 100 == 0:
                    print('  %d/%d' % (n, len(jobs)), flush=True)
    for r in A + B:
        for c in r['_cands']:
            if c['key'] in res:
                c['status'], c['why'] = res[c['key']]
    print('call graph ...', flush=True)
    keys, edges = call_edges(rows)
    batch = make_batches(A, B, keys, edges)
    pop = {(r['image'], int(r['addr'], 16)): r for r in A + B}
    order = ['musyx'] + [b for b, _ in SEEDS]
    bdir = os.path.join(HERE, 'batches')
    os.makedirs(bdir, exist_ok=True)
    summary = []
    for b in order:
        mem = [m for m in pop if batch[m] == b]
        seq = depth_order(mem, edges, pop)
        lines = ['# wave-2 batch %s: %d functions, %d bytes. Leaf-first (population-internal callees before callers).' %
                 (b, len(seq), sum(int(pop[m]['size']) for m in seq)),
                 '# addr name size candidates...   candidate = kind=path:symbol[status]; path relative to SFRush2049-decomp/;',
                 '# status P = tools/port/port.py transforms the file as is (header shims only); S = transforms after the',
                 '# tools/port2 slice pre-pass (other bodies -> prototypes); p = parses, port.py refuses (reason: triage.json);',
                 '# x = does not parse; ? = not checked. "-" = no C source anywhere (needs an m2c run or hand C).']
        for m in seq:
            r = pop[m]
            cs = ' '.join(tok(c) for c in r['_cands']) or '-'
            lines.append('%s %s %s %s' % (r['addr'], r['name'], r['size'], cs))
        open(os.path.join(bdir, b + '.txt'), 'w').write('\n'.join(lines) + '\n')
        summary.append((b, seq))
    # json detail
    detail = []
    for b, seq in summary:
        for m in seq:
            r = pop[m]
            detail.append({'batch': b, 'image': r['image'], 'addr': r['addr'], 'name': r['name'],
                           'size': int(r['size']), 'subsystem': r['subsystem'], 'pop': r['_pop'],
                           'match_state': r['match_state'], 'gamecore_state': r['gamecore_state'],
                           'affinity': r.get('_affinity'), 'call_depth': r['call_depth'],
                           'n_attempt_files': r.get('_n_attempts', 0), 'candidates': r['_cands']})
    json.dump({'skipped_validated': [(r['addr'], r['name']) for r in skipped], 'functions': detail},
              open(os.path.join(HERE, 'triage.json'), 'w'), indent=1)
    write_triage(summary, pop, skipped, check)
    for b, seq in summary:
        print(b, len(seq), sum(int(pop[m]['size']) for m in seq))


def best_status(r):
    st = [c.get('status', '?') for c in r['_cands']]
    if not st:
        return 'none'
    if 'P' in st:
        return 'P'
    if 'S' in st:
        return 'S'
    if 'p' in st:
        return 'p'
    if 'x' in st:
        return 'x'
    return '?'


def write_triage(summary, pop, skipped, checked):
    L = []
    P = L.append
    allr = [pop[m] for _, s in summary for m in s]
    P('# tools/port2 — wave-2 triage (behavioural-identity port of non-matched + MusyX functions)')
    P('')
    P('GENERATED by `python3 -B tools/port2/triage.py` (re-run to refresh). Detail per candidate (incl. refusal reasons): `triage.json`. Batches: `batches/<name>.txt`.')
    P('')
    P('Bar: behavioural identity with the ROM ( A.2/B.4; references/boot-and-threads.md mipsi oracle), not byte-identical compilation. A non-matching body is accepted once the oracle shows identical 8 MB RDRAM + return vs the ROM code on real states. Candidate parse/transform status here is only an entry ticket: nothing in this file is validated.')
    P('')
    P('## Population')
    P('')
    a = [r for r in allr if r['_pop'] == 'a']
    b = [r for r in allr if r['_pop'] == 'b']
    P('| set | rule | functions | bytes |')
    P('|---|---|---|---|')
    P('| (a) | game image, match_state draft-c / provisional / unmatched, gamecore_state != validated | %d | %s |' % (len(a), f"{sum(int(r['size']) for r in a):,}"))
    P('| (b) | static image, subsystem audio (MusyX CPU engine), matched / matched-standalone / draft-c | %d | %s |' % (len(b), f"{sum(int(r['size']) for r in b):,}"))
    P('| skipped | game non-matched with gamecore_state validated (hand port is primary) | %d | %s |' % (len(skipped), f"{sum(int(r['size']) for r in skipped):,}"))
    P('')
    P('Skipped (validated hand ports): ' + ', '.join('%s %s' % (r['name'], r['addr']) for r in skipped) + '.')
    P('Kept despite a gamecore row: validated-partial, compiled-only, stub, t3-validated-paths, source-only, note, other, not-ported, validated(sub-block) (the STATUS row names an address inside the function, not the function).')
    P('Not in scope: static audio unmatched (181 fns, 65.8 KB; no C at all beyond m2c/ghidra), static non-audio, ovl1/ovl2.')
    P('')
    P('## Candidate sources, in priority order')
    P('')
    P('| kind | where | note |')
    P('|---|---|---|')
    P('| matched_c | inventory match_source (b only) | byte-matched C; same mechanical path as wave 1 |')
    P('| draft_c | decomp `src/` definition with the function name or an alt name (inventory match_source first) | non-matching draft |')
    P('| provisional | `cloud/work/frontier/provisional.json` evidence dir (group with stand-in callers) | strict MATCH only in an -O3 group; body is exact, callers are stand-ins |')
    P('| standalone | `cloud/matches/*.c` | score-0 standalone match not in the cartridge |')
    P('| attempt | `cloud/work/**`, `work/**` (best 3: file/dir named after the function first) | earlier per-function attempts, quality unknown; files can also hold stand-in copies of callees |')
    P('| m2c | `m2c_output/<romoff>.c` (static image only, 0x80000450-0x8000E8D0) | checked after a `?`->s32 + M2C_* macro prelude fixup (tools/port2 pre-pass) |')
    P('| ghidra | `ghidra_output/all_functions_clean.c` FUN_<addr> (static only) | parse-checked with a typedef/extern prelude; never port-attempted. Its FUN_ addresses past the static image are raw ROM bytes (8 coincidental hits on game starts) and are ignored |')
    P('')
    P('Status: **P** = clang parses (port.py flags, plus `-I` the file dir and `src/`) and `tools/port/port.py` transforms the symbol (`port.port(src, out, only=[sym])`, unmodified wave-1 transform) with header shims only (candidate staged in scratch with symlinked local headers, `#define __unaligned`, `<assert.h>` stub); **S** = transforms only after the tools/port2 *slice* pre-pass (every other function body in the file turned into a prototype, so same-file callees dispatch through pp_call; needed for catch-all drafts like `src/game/game.c` that do not parse as a whole); **p** = parses, port.py refuses; **x** = does not parse even sliced; **?** = not checked.' if checked else 'Checks were skipped (--no-check).')
    P('')
    P('## Batches')
    P('')
    P('Byte-balanced across the four game batches; MusyX has its own. Grouping: seeded by inventory subsystem; `unknown`-subsystem functions take the subsystem of their call-graph neighbourhood (label propagation over the whole jal graph, matched functions included; address-nearest neighbour when isolated), then whole population-internal call components are moved between game batches to balance bytes. Within a batch: leaf-first (callees in the batch before their callers).')
    P('')
    P('| batch | seeds | functions | bytes | best P | best S | p only | x only | no source | (a) | (b) |')
    P('|---|---|---|---|---|---|---|---|---|---|---|')
    seeds = dict(SEEDS)
    seeds['musyx'] = {'static audio (MusyX)', 'game audio'}
    for bn, seq in summary:
        rs = [pop[m] for m in seq]
        c = collections.Counter(best_status(r) for r in rs)
        P('| %s | %s | %d | %s | %d | %d | %d | %d | %d | %d | %d |' % (
            bn, ', '.join(sorted(seeds[bn])), len(rs), f"{sum(int(r['size']) for r in rs):,}",
            c['P'], c['S'], c['p'], c['x'], c['none'], sum(r['_pop'] == 'a' for r in rs), sum(r['_pop'] == 'b' for r in rs)))
    P('')
    P('### Batch composition by inventory subsystem (functions / bytes)')
    P('')
    for bn, seq in summary:
        c = collections.Counter()
        n = collections.Counter()
        for m in seq:
            r = pop[m]
            s = r['subsystem'] if r['subsystem'] != 'unknown' else 'unknown->%s' % r.get('_affinity')
            c[s] += int(r['size'])
            n[s] += 1
        P('- **%s**: ' % bn + ', '.join('%s %d/%s' % (s, n[s], f"{c[s]:,}") for s, _ in c.most_common()))
    P('')
    P('## Source availability')
    P('')
    kinds = ['matched_c', 'draft_c', 'provisional', 'standalone', 'attempt', 'm2c', 'ghidra']
    P('| set | ' + ' | '.join(kinds) + ' | none |')
    P('|---|' + '---|' * (len(kinds) + 1))
    for lbl, rs in (('(a)', a), ('(b)', b)):
        cells = []
        for k in kinds:
            have = [r for r in rs if any(c['kind'] == k for c in r['_cands'])]
            ok = [r for r in have if any(c['kind'] == k and c.get('status') in ('P', 'S') for c in r['_cands'])]
            cells.append('%d (%d P/S)' % (len(have), len(ok)))
        P('| %s | %s | %d |' % (lbl, ' | '.join(cells), sum(1 for r in rs if not r['_cands'])))
    P('')
    P('### match_state x best status')
    P('')
    P('| set | match_state | n | P | S | p | x | none |')
    P('|---|---|---|---|---|---|---|---|')
    grp = collections.defaultdict(list)
    for r in allr:
        grp[(r['_pop'], r['match_state'])].append(r)
    for (pp, ms), rs in sorted(grp.items()):
        c = collections.Counter(best_status(r) for r in rs)
        P('| (%s) | %s | %d | %d | %d | %d | %d | %d |' % (pp, ms, len(rs), c['P'], c['S'], c['p'], c['x'], c['none']))
    P('')
    P('### Most common refusal reasons (best candidate not P)')
    P('')
    why = collections.Counter()
    for r in allr:
        if best_status(r) in ('p', 'x'):
            c0 = next(c for c in r['_cands'] if c.get('status') in ('p', 'x'))
            w = re.sub(r'0x[0-9A-Fa-f]+|\b[DF]_[0-9A-Fa-f]+|"[^"]*"|\'[^\']*\'', '#', c0.get('why', ''))
            w = re.sub(r'symbol \w+', 'symbol #', w)
            why[w[:90]] += 1
    P('| n | reason (first non-P candidate) |')
    P('|---|---|')
    for w, n in why.most_common(15):
        P('| %d | %s |' % (n, w.replace('|', '/')))
    P('')
    P('### Functions with no P/S candidate')
    P('')
    P('| batch | addr | name | size | match_state | best | first reason |')
    P('|---|---|---|---|---|---|---|')
    for bn, seq in summary:
        for m in seq:
            r = pop[m]
            bs = best_status(r)
            if bs in ('P', 'S'):
                continue
            c0 = next((c for c in r['_cands'] if c.get('status') == bs), None)
            P('| %s | %s | %s | %s | %s | %s | %s |' % (bn, r['addr'], r['name'], r['size'], r['match_state'], bs,
                                                  (c0 or {}).get('why', 'no C definition found in decomp src/, cloud/, work/, m2c_output/')[:120].replace('|', '/')))
    P('')
    P('## Upstream (tools/port) fixes this triage implies')
    P('')
    P('Wave 1 owns tools/port; tools/port2 implements these as pre-passes in its own path (`stage()`, `slice_to()`, `m2c_fixup()`) and records them for upstream:')
    P('')
    P('1. **Local includes.** port.py copies the source to `$PP_SCRATCH/pp_<name>` and passes only `-I include`, so `#include "rom_tu.h"` (every `src/rom/*.c`, i.e. all MusyX matched C) and other dir-relative headers fail. Pre-pass: stage the file in a private scratch dir with the source dir\'s, `src/` and `src/rom/` headers symlinked next to it. Upstream: add `-I dirname(src)` (and `-I src`) to the clang command.')
    P('2. **`__unaligned`** (IDO qualifier, used by static matched C) is unknown to clang. Pre-pass: `#define __unaligned`. Upstream: same define on the command line.')
    P('3. **Anonymous struct/union members in included headers** (`include/boot_tail_audio_record.h`): port.py names anonymous tags only in the main file text, then fails on `declarator ::(anonymous ...)`. Pre-pass: inline quote-included headers that contain `struct {`/`union {`. Upstream: run the tag-naming pass on headers too (or name by source location).')
    P('4. **Catch-all drafts that do not parse as a whole** (`src/game/game.c`: one bad call `too few arguments ... pos` kills all 80+ functions in it). Pre-pass `slice_to`: keep all declarations, keep only the target body, turn other definitions into prototypes (dropping ones that then conflict with an earlier implicit declaration). Side benefit: same-file callees go through `pp_call` instead of being emitted as static copies, which is what wave 2 wants for attempt/group files whose other functions are stand-ins. Upstream: an `--extern-all` / `--slice` mode.')
    P('5. **Host libc headers** in attempts (`<stdio.h>`, `<string.h>`, `<assert.h>`, `<stdlib.h>`): no sysroot for `-target mips`. Pre-pass: tiny stubs. Upstream: a stub include dir.')
    P('6. **Globals without an address** (`num_active_cars`, `current_object`, `pause_active_flag`, ... used by drafts under names that are not in `symbol_addrs.us.txt`/`blob.ld`): port.py raises `no address for symbol`. Upstream: an alias table (draft name -> D_XXXXXXXX), filled per function by wave-2 workers from the asm `%hi/%lo` pairs.')
    P('7. **Duplicate string literals** (`"BUTTON_SELECT"` x3, `"BUTTON_TITLE"`): port.py resolves literals by searching the image and refuses ambiguous ones. Upstream: resolve via the function\'s own `%hi/%lo` references in the ROM words.')
    P('8. **m2c output** needs a `?`->s32 + `M2C_*` macro prelude (`m2c_fixup`); only static 0x80000450-0x8000E8D0 is covered, so it matters little for this population.')
    P('')
    P('## Per-function list')
    P('')
    P('One line per function in `batches/<batch>.txt`: `addr name size candidates...` (candidate = `kind=path:symbol[status]`, path relative to SFRush2049-decomp/).')


if __name__ == '__main__':
    main()
