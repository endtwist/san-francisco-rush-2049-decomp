#!/usr/bin/env python3
"""tools/native/audit_build.py -- builds tools/native/address_audit_d.tsv and the numbers of address_audit_d.md (lane S1-audit-d).

Inputs: the lexical scan of the slice (audit_scan.py), the hand-found findings (audit_manual.py), the first-touch run of the 22
sessions (data/uninit_trace.tsv.gz, data/site_counts_d.tsv.gz, data/ports_reached_d.tsv.gz: tools/native/uninit_run.py and
site_counts.py), and the committed recorder tables (tools/refactor/data/record_layouts.tsv, conflicts.tsv, site_trace*.tsv.gz,
access_trace.tsv.gz).  Nothing here changes game/.

  python3 tools/native/audit_build.py [--out tools/native/address_audit_d.tsv] [--summary FILE.json]"""
import argparse, collections, gzip, json, os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
G = os.path.join(ROOT, 'game')
sys.path.insert(0, HERE)
import audit_files, audit_scan, audit_templates, audit_manual

DATA = os.path.join(HERE, 'data')
SLICE = audit_files.SLICE
AGG = {'AV3', 'AV5', 'AV6', 'AV11', 'PA6', 'TP5', 'PC7', 'DM2', 'PA4'}       # mechanical or high-count: one row per function


def opener(p):
    return gzip.open(p, 'rt')


def in_slice(f):
    return f.split('/')[0] in SLICE


class FuncIndex:
    def __init__(self):
        self.cache = {}

    def funcs(self, rel):
        if rel not in self.cache:
            try:
                raw = open(G + '/' + rel, errors='replace').read()
            except OSError:
                self.cache[rel] = ([], [])
                return self.cache[rel]
            code = audit_scan.strip(raw)
            info = dict((m.group(1), m.group(2)) for m in re.finditer(r'pp_info_(\w+)\s*=\s*\{\s*"[^"]*"\s*,\s*(0x[0-9A-Fa-f]+)u?', raw))
            fl = []
            lines = raw.split('\n')
            for name, a, b in audit_scan.split_functions(code):
                fl.append((name, a, b, audit_scan.rom_of(lines, a, name, info)))
            self.cache[rel] = (fl, lines)
        return self.cache[rel]

    def at(self, rel, line):
        fl, _ = self.funcs(rel)
        for name, a, b, rom in fl:
            if a <= line <= b:
                return name, rom
        return '', ''

    def raw_lines(self, rel):
        return self.funcs(rel)[1]


def load_counts():
    sites, funcs = {}, collections.defaultdict(lambda: [0, 0])
    p = os.path.join(DATA, 'site_counts_d.tsv.gz')
    if os.path.exists(p):
        for l in list(opener(p))[1:]:
            f = l.rstrip('\n').split('\t')
            k = (f[0], int(f[1]))
            s = sites.setdefault(k, [0, 0])
            s[0] += int(f[4]); s[1] = max(s[1], int(f[5]))
            fc = funcs[(f[0], f[2])]
            fc[0] += int(f[4]); fc[1] = max(fc[1], int(f[5]))
    ports = {}
    p = os.path.join(DATA, 'ports_reached_d.tsv.gz')
    if os.path.exists(p):
        for l in list(opener(p))[1:]:
            f = l.rstrip('\n').split('\t')
            ports[f[0].upper().replace('0X', '0x')] = (int(f[1]), int(f[2]))
    old_ports = set()
    p = os.path.join(ROOT, 'tools/refactor/data/access_trace.tsv.gz')
    if os.path.exists(p):
        for l in list(opener(p))[1:]:
            old_ports.add(l.split('\t')[0])
    old_funcs = set()
    p = os.path.join(ROOT, 'tools/refactor/data/site_trace_raw.tsv.gz')
    if os.path.exists(p):
        for l in list(opener(p))[1:]:
            f = l.split('\t', 4)
            if len(f) > 3:
                old_funcs.add((f[0], f[3]))
    return sites, funcs, ports, old_ports, old_funcs


class Trace:
    def __init__(self):
        self.sites, self.funcs, self.ports, self.old_ports, self.old_funcs = load_counts()

    def of(self, rel, func, rom, lines, prod):
        """-> (reached 'yes'|'func'|'no'|'n/a', text)"""
        if prod != 'yes':
            return 'n/a', 'not compiled into the production build'
        tot, ses = 0, 0
        for ln in lines:
            s = self.sites.get((rel, ln))
            if s:
                tot += s[0]; ses = max(ses, s[1])
        if tot:
            return 'yes', 'line executed: %d accesses at the listed line(s), up to %d of 22 sessions' % (tot, ses)
        fname = func.replace('macro ', '')
        fc = self.funcs.get((rel, fname))
        if fc and fc[0]:
            return 'func', 'function ran (%d accesses, %d of 22 sessions); no access recorded on the listed line(s)' % (fc[0], fc[1])
        if rom and rom in self.ports:
            return 'func', 'port %s ran (%d accesses, %d of 22 sessions)' % (rom, self.ports[rom][0], self.ports[rom][1])
        if (rel, fname) in self.old_funcs:
            return 'func', 'function appears in the committed recorder trace (site_trace_raw.tsv.gz), not in the fresh run'
        if rom and rom in self.old_ports:
            return 'func', 'port %s appears in the committed access trace (access_trace.tsv.gz)' % rom
        return 'no', 'not reached by any of the 22 sessions'


def code_of_cls(cls):
    return cls[0]


def short(s, n=150):
    return re.sub(r'\s+', ' ', s).strip()[:n]


STATS = {}


def build():
    classes = audit_files.classify()
    fi = FuncIndex()
    tr = Trace()
    rows = []          # dicts

    def add(cat, sub, rel, func, rom, lines, snippet, src, relies=None, repl=None, n=None):
        prod = {'prod': 'yes', 'nonprod': 'no'}.get(classes.get(rel, ''), 'yes' if rel.startswith('runtime/') else 'no')
        func = '(file scope)' if func in ('?', '') else func
        t_rel, t_txt = tr.of(rel, func, rom, lines, prod)
        r0, r1 = audit_templates.lookup(sub)
        rows.append(dict(cat=cat, sub=sub, file=rel, func=func, rom=rom, line=lines[0], n=n if n is not None else len(lines), lines=lines,
                         prod=prod, relies=relies or r0, trace=t_rel, trace_txt=t_txt, repl=repl or r1, snippet=short(snippet), src=src))

    # ---- 1. lexical scan
    sc = audit_scan.Scan()
    sc.classes = dict(classes)
    INFRA = {'runtime/pp_rt.h', 'runtime/records.h', 'runtime/state.h', 'runtime/rom_calls.h'}
    for rel in sorted(classes):
        if classes[rel] == 'test' or rel in INFRA:
            continue
        sc.scan_file(rel)
    grouped = collections.OrderedDict()
    for (f, fn, rom, line, cat, sub, snip, cl) in sc.rows:
        code = sub.split(' ')[0]
        if f.startswith('runtime/') and f.split('/')[-1] in ('mipsi.c', 'oracle.c', 'pp_fallback_rom.c', 'survey.c', 'shim_oracle.c'):
            continue                                   # validation-only emulator pieces
        if code in AGG:
            k = (cat, sub, f, fn)
            g = grouped.setdefault(k, [rom, [], snip])
            g[1].append(line)
        else:
            add(cat, sub, f, fn, rom, [line], snip, 'scan')
    for (cat, sub, f, fn), (rom, lines, snip) in grouped.items():
        add(cat, sub, f, fn, rom, sorted(set(lines)), snip, 'scan')

    # ---- 2. findings found by reading
    for (f, anchor, cat, sub, relies, repl) in audit_manual.M:
        raw = fi.raw_lines(f) or open(G + '/' + f, errors='replace').read().split('\n')
        nth = 1
        m = re.match(r'(.*)@(\d+)$', anchor)
        if m:
            anchor, nth = m.group(1), int(m.group(2))
        hit = [i + 1 for i, l in enumerate(raw) if anchor in l]
        if len(hit) < nth:
            print('manual anchor not found: %s %r' % (f, anchor), file=sys.stderr)
            continue
        ln = hit[nth - 1]
        func, rom = fi.at(f, ln)
        add(cat, sub, f, func, rom, [ln], raw[ln - 1], 'manual', relies=relies, repl=repl)

    # ---- 3. first-touch run
    cls_map = {'G:never_written': ('PC1', 'PC1 never_written_static_read'), 'H:never_written': ('PC2', 'PC2 never_written_heap_read'),
               'H:stale_previous_occupant': ('PC2', 'PC2 stale_heap_read_previous_occupant'), 'K:never_written': ('PC3', 'PC3 never_written_frame_slot_read'),
               'K:stale_earlier_frame': ('PC3', 'PC3 stale_frame_slot_read'), 'F:use_after_free': ('PC4', 'PC4 read_after_free'),
               'O:outside_base_allocation': ('OR', 'OR2 access_outside_base_allocation')}
    dyn_total = collections.Counter()
    p = os.path.join(DATA, 'uninit_trace.tsv.gz')
    if os.path.exists(p):
        for l in list(opener(p))[1:]:
            f = l.rstrip('\n').split('\t')
            rel, line, text, cls, func, ports, reads, count, nz, sess, addr, value, alloc = f
            if cls not in cls_map or not in_slice(rel) or rel == '-':
                continue
            if func in ('memmove', 'pp_memmove', 'pp_memcpy', 'pp_memset', 'pp_bcopy', 'memcpy', 'memset', 'bcopy', 'pp_strcpy', 'pp_strncpy', 'pp_strcat'):
                dyn_total['copy-excluded'] += 1
                continue
            cat, sub = cls_map[cls]
            cat = cat[:2]
            func2, rom = fi.at(rel, int(line))
            if cls == 'O:outside_base_allocation':
                spec = 'offset %d from the base, %s' % (int(value, 16) if value != '-' else 0, alloc)
            else:
                allocd = alloc if alloc != '-' else 'static/stack address'
                spec = '%d of %d reads at this site hit unwritten bytes (%s; %d sessions), first at %s [%s]' % (int(count), int(reads), 'every one zero-valued' if nz == '0' else '%s of them nonzero' % nz, int(sess), addr, allocd)
            sess_i = int(sess)
            r0, r1 = audit_templates.lookup(sub)
            note = getattr(audit_manual, 'NOTES', {}).get((rel, func2 or func, code_of_cls(cls)), '')
            rows.append(dict(cat=cat, sub=sub, file=rel, func=func2 or func, rom=rom, line=int(line), n=1, lines=[int(line)],
                             prod={'prod': 'yes'}.get(classes.get(rel, ''), 'no'), relies=r0 + ' Observed: ' + spec + '.' + (' Triage: ' + note if note else ''),
                             trace='yes', trace_txt='observed in %d of 22 sessions (%d such reads of %d at this site)' % (sess_i, int(count), int(reads)),
                             repl=r1, snippet=short(text), src='trace'))
            dyn_total[sub] += 1

    # ---- 4. mixed-width / bit-pun candidates from the recorder's record layouts
    rl = os.path.join(ROOT, 'tools/refactor/data/record_layouts.tsv')
    bytype = collections.defaultdict(list)
    for l in open(rl):
        if l.startswith('#') or l.startswith('record_type'):
            continue
        f = l.rstrip('\n').split('\t')
        if len(f) < 5:
            continue
        w, k = f[2].split(':')
        bytype[f[0]].append((int(f[1]), int(w) if w.isdigit() else 4, k, f[4]))
    for t, L in sorted(bytype.items()):
        L.sort()
        cur, end = [], -1
        for e in L + [(10 ** 9, 0, '', '')]:
            if cur and e[0] >= end:
                ws = {(c[0], c[1]) for c in cur}
                sites = sorted({s for c in cur for s in c[3].split(',') if s and in_slice(s.split(':')[0])})
                if len(ws) > 1 and sites:
                    kinds = sorted({'%d@+%d %s' % (c[1], c[0], c[2]) for c in cur})
                    fs = collections.Counter(s.split(':')[0] for s in sites)
                    f0 = fs.most_common(1)[0][0]
                    s0 = [s for s in sites if s.startswith(f0 + ':')][0]
                    ln = int(s0.split(':')[1])
                    func, rom = fi.at(f0, ln)
                    r0, r1 = audit_templates.lookup('TP1')
                    prod = {'prod': 'yes'}.get(classes.get(f0, ''), 'no')
                    ok, txt = tr.of(f0, func, rom, [ln], prod)
                    rows.append(dict(cat='TP', sub='TP1 mixed_width_record_bytes', file=f0, func=func, rom=rom, line=ln, n=len(sites), lines=[ln],
                                     prod=prod, relies=r0 + ' Record type %s (recorder layout): accessed as %s.' % (t, '; '.join(kinds)),
                                     trace='yes', trace_txt='recorded layout of the 22 sessions: %d site(s) in the slice (%s)' % (len(sites), ', '.join(sites[:4])),
                                     repl=r1, snippet='record type %s, bytes +%d..+%d' % (t, cur[0][0], end), src='layout'))
                cur, end = [], -1
            if e[1] == 0:
                break
            cur.append(e)
            end = max(end, e[0] + e[1])
    # ---- 5. same address read with two widths / overlapping static fields (state-map conflicts)
    manifest = {}
    for l in open(G + '/runtime/manifest.tsv').read().split('\n')[1:]:
        f = l.split('\t')
        if len(f) > 6:
            manifest[f[0].upper().replace('0X', '0x')] = f[6]
    for l in open(os.path.join(ROOT, 'tools/refactor/data/conflicts.tsv')):
        if l.startswith('#') or l.startswith('kind'):
            continue
        f = l.rstrip('\n').split('\t')
        if len(f) < 4 or f[0] not in ('width', 'overlap'):
            continue
        hits = []
        for fn in f[3].split(';'):
            m = re.match(r'(.+)@(.+)$', fn)
            if not m:
                continue
            name, loc = m.group(1), m.group(2)
            src = manifest.get(loc, loc) if loc.startswith('0x') else loc
            src = src[5:] if src.startswith('game/') else src
            if in_slice(src) and src in classes:
                hits.append((name, src))
        if not hits:
            continue
        name, src = hits[0]
        fl, _ = fi.funcs(src)
        ln = 0
        for (nm, a, b, rom) in fl:
            if nm == name or nm == 'pp_' + name:
                ln = a
                break
        if not ln:
            continue
        rom = [x for (nm, a, b, x) in fl if a == ln][0]
        r0, r1 = audit_templates.lookup('TP1')
        what = 'same address read with two widths or kinds' if f[0] == 'width' else 'a field starts inside the field before it'
        prod = {'prod': 'yes'}.get(classes.get(src, ''), 'no')
        ok, txt = tr.of(src, name, rom, [ln], prod)
        rows.append(dict(cat='TP', sub='TP1 mixed_width_static_field', file=src, func=name, rom=rom, line=ln, n=len(hits), lines=[ln], prod=prod,
                         relies=r0 + ' State map: %s at %s (%s).' % (what, f[1], f[2]), trace=ok, trace_txt=txt, repl=r1,
                         snippet='%s %s' % (f[0], f[1]), src='statemap'))

    # ---- 6. offsets beyond the record stride (committed joined site trace; strides known for the types of record_strides.tsv)
    strides = {}
    for l in open(os.path.join(ROOT, 'tools/refactor/data/record_strides.tsv')).read().split('\n')[1:]:
        f = l.split('\t')
        if len(f) == 2:
            strides[f[0]] = int(f[1])
    stat = dict(or3_array_sites=0, or3_checked=0, or3_violations=0)
    for l in list(opener(os.path.join(ROOT, 'tools/refactor/data/site_trace.tsv.gz')))[1:]:
        f = l.rstrip('\n').split('\t')
        if len(f) < 15 or not in_slice(f[0]) or not f[14].startswith('array:'):
            continue
        stat['or3_array_sites'] += 1
        name = f[14][6:]
        m = re.match(r'(\w+?)(?:\+(\d+))?$', name)
        T = m.group(1) if m else name
        st = strides.get(name) or strides.get(T)
        if not st:
            continue
        try:
            far = int(m.group(2) or 0) + int(f[6]) + int(f[7])
        except (ValueError, AttributeError):
            continue
        stat['or3_checked'] += 1
        if far > st:
            stat['or3_violations'] += 1
            func, rom = fi.at(f[0], int(f[1]))
            r0, r1 = audit_templates.lookup('OR3')
            prod = {'prod': 'yes'}.get(classes.get(f[0], ''), 'no')
            rows.append(dict(cat='OR', sub='OR3 offset_beyond_record_stride', file=f[0], func=func or f[2], rom=rom, line=int(f[1]), n=1, lines=[int(f[1])], prod=prod,
                             relies=r0 + ' Recorded: array %s stride %d, base offset %s, access at +%s width %s reaches %d.' % (name, st, m.group(2) or 0, f[6], f[7], far),
                             trace='yes', trace_txt='recorded in the 22 sessions (%s accesses)' % f[10], repl=r1, snippet=f[3], src='layout'))
    STATS.update(stat)

    # ---- id and order
    order = {'AV': 0, 'PA': 1, 'OR': 2, 'TP': 3, 'PC': 4, 'DM': 5}
    rows.sort(key=lambda r: (order[r['cat']], r['sub'], r['file'], r['line']))
    for i, r in enumerate(rows):
        r['id'] = 'D%04d' % (i + 1)
    return rows, dyn_total, classes


COLS = ['id', 'category', 'subcategory', 'file', 'function', 'line', 'rom', 'n_sites', 'other_lines', 'production', 'relies_on',
        'in_22_sessions', 'trace_evidence', 'native_replacement', 'snippet', 'source']


def write_tsv(rows, path):
    with open(path, 'w') as o:
        o.write('\t'.join(COLS) + '\n')
        for r in rows:
            o.write('\t'.join([r['id'], r['cat'], r['sub'], r['file'], r['func'], str(r['line']), r['rom'], str(r['n']),
                               ','.join(str(x) for x in r['lines'][1:9]) + ('...' if len(r['lines']) > 9 else ''), r['prod'],
                               r['relies'].replace('\t', ' '), r['trace'], r['trace_txt'], r['repl'].replace('\t', ' '),
                               r['snippet'].replace('\t', ' '), r['src']]) + '\n')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=os.path.join(HERE, 'address_audit_d.tsv'))
    ap.add_argument('--summary')
    a = ap.parse_args()
    rows, dyn, classes = build()
    write_tsv(rows, a.out)
    json.dump(STATS, open(os.path.splitext(a.out)[0] + '_stats.json', 'w'), indent=1)
    summ = collections.OrderedDict()
    for r in rows:
        k = r['sub']
        s = summ.setdefault(k, dict(rows=0, sites=0, prod=0, yes=0, func=0, no=0, na=0, cat=r['cat']))
        s['rows'] += 1
        s['sites'] += r['n']
        if r['prod'] == 'yes':
            s['prod'] += 1
            s[{'yes': 'yes', 'func': 'func', 'no': 'no', 'n/a': 'na'}[r['trace']]] += 1
    out = dict(rows=len(rows), by_sub=summ, dyn=dict(dyn),
               files={c: sum(1 for v in classes.values() if v == c) for c in ('prod', 'nonprod', 'test')})
    if a.summary:
        json.dump(out, open(a.summary, 'w'), indent=1)
    print('rows', len(rows))
    cc = collections.Counter(r['cat'] for r in rows)
    print(dict(cc))


if __name__ == '__main__':
    main()
