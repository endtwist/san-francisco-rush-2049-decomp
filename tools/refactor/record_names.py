#!/usr/bin/env python3
"""tools/refactor/record_names.py -- link the proposed record types to the named structs of the state map, and the
work lists for naming the rest (plans/refactor.md, "Recorder v2 and pointer types").

Input:  data/record_layouts_sites.tsv.gz (pointer_types.py: record type, offset, width/kind, every site),
        data/pointer_types.tsv, data/site_trace.tsv.gz, data/arrays.tsv, state_map.tsv, the static scan (scan.py).
Step 1  data/record_struct_map.tsv: record type -> state-map struct (array element type: record 0 of the array;
        state struct or scalar: root at its lowest address), base offset, confidence, evidence.
        `T+N` (a pointer N bytes into T) shifts every field offset by N. `T+*` (the pointer walks sub-records, no one
        base) cannot be shifted by type: each of its sites is resolved from the base addresses the recorder saw
        (base + offset -> element offset -> field), a field row is resolved when the sites agree.
        data/record_field_map.tsv: every layout row with the inherited field (name, struct path, match, named) and the
        applied name from names/rec_fields.tsv (rec_fields.py: drafts + review; applied_* columns, blank when none).
Step 2  names/rec_worklist.tsv: every layout row NOT resolved to a named field (unlinked types, unnamed or
        uncovered fields of linked types), most sites first, with all accessors (ROM:name:file), up to 3 code
        excerpts, the record's allocation site / size and the pointer-field edge (the row's load feeds a variable
        that is typed T2). names/rec_batch_NN.tsv: ~60 fields each, grouped by record type.
Step 3  the coverage numbers (stdout).

  python3 tools/refactor/record_names.py [--scan FILE]
"""
import argparse, collections, gzip, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
DATA = os.path.join(HERE, 'data')
NAMES = os.path.join(HERE, 'names')
sys.path.insert(0, HERE)
import site_trace as st

ADDR = re.compile(r'^(0x[0-9A-Fa-f]+)(?:\+(0x[0-9A-Fa-f]+))?$')
LEAF = re.compile(r'\[[a-z0-9]+\]')
PLACE = re.compile(r'^([a-z]+):([^+]*)(?:\+(\d+))?$')
BATCH = 60


def opener(p):
    return gzip.open(p, 'rt') if p.endswith('.gz') else open(p)


def load_state_map():
    """-> rows [(addr, size, path, leaf, conf, root, isarr, evidence)] split by root"""
    roots = collections.defaultdict(list)
    for l in open(os.path.join(HERE, 'state_map.tsv')):
        if l.startswith('#') or l.startswith('addr\t'):
            continue
        f = l.rstrip('\n').split('\t')
        m = ADDR.match(f[0])
        if not m:
            continue
        a = int(m.group(1), 16)
        arr = m.group(2) is not None
        off = int(m.group(2), 16) if arr else 0
        path = f[5]
        root = LEAF.sub('', path.split('.')[0])
        leaf = LEAF.sub('', path.split('.')[-1])
        size = int(f[1]) if f[1].isdigit() else 0
        roots[root].append(dict(addr=a, off=off, size=size, path=path, leaf=leaf, conf=f[8], arr=arr, name=f[6]))
    return roots


class Linker:
    def __init__(self):
        self.roots = load_state_map()
        self.abs = sorted((r['addr'], r['size'], i, r) for i, rs in enumerate(self.roots.values()) for r in rs if not r['arr'])
        self.abs_keys = [x[0] for x in self.abs]
        self.regs = st.Regions()
        self.types = {}      # type name -> dict(root, base_lo, stride, kind, path, how)
        arr = {}
        for l in open(os.path.join(DATA, 'arrays.tsv')):
            if l.startswith('#') or l.startswith('base'):
                continue
            f = l.rstrip('\n').split('\t')
            arr[f[4] or f[3]] = (int(f[0], 16), int(f[1], 16), f[3])
        for t, (b, stride, path) in arr.items():
            if path in self.roots:
                self.types[t] = dict(root=path, lo=b, stride=stride, kind='array', how='curated array arrays.tsv')
        for (lo, hi, stride, n, k) in self.regs.r:
            if n in self.types:
                continue
            for cand in (n, n.rstrip('s')):
                if cand in self.roots:
                    self.types[n] = dict(root=cand, lo=lo, stride=stride, kind=k, how='state-map root %s' % cand)
                    break
        for t, d in self.types.items():
            rows = self.roots[d['root']]
            if d['kind'] == 'array' or d['stride']:
                d['rows'] = sorted([r for r in rows if r['arr']], key=lambda r: (r['off'], r['size']))
                for r in d['rows']:
                    r['eo'] = r['off']
            else:
                d['rows'] = None        # struct region: absolute addresses, every state-map row in the region
            d['named_root'] = any(r['conf'] for r in rows)

    def field_at(self, t, off, w):
        """-> (row, match) for the field of type t covering element offset off, width w"""
        d = self.types[t]
        best = None
        if d['rows'] is None:
            return self.abs_field(d['lo'] + off, w)
        for r in d['rows']:
            if r['eo'] == off and r['size'] == w:
                if r['conf'] or best is None or best[1] != 'exact':
                    best = (r, 'exact')
                if r['conf']:
                    return best
            elif r['eo'] == off and (best is None or best[1] not in ('exact',)):
                if best is None or (r['conf'] and not best[0]['conf']):
                    best = (r, 'start')
            elif r['eo'] < off < r['eo'] + max(r['size'], 1) and (best is None):
                best = (r, 'inside')
        return best if best else (None, 'none')


def _abs_field(self, a, w):
    """state-map row (any root) at absolute address a, width w -> (row, match)"""
    import bisect
    i = bisect.bisect_left(self.abs_keys, a)
    best = None
    j = i
    while j < len(self.abs) and self.abs[j][0] == a:
        r = self.abs[j][3]
        if r['size'] == w and (best is None or best[1] != 'exact' or (r['conf'] and not best[0]['conf'])):
            best = (r, 'exact')
        elif best is None or (best[1] == 'start' and r['conf'] and not best[0]['conf']):
            best = (r, 'start')
        j += 1
    if best:
        return best
    for k in range(i - 1, max(-1, i - 8), -1):
        r = self.abs[k][3]
        if r['addr'] < a < r['addr'] + r['size']:
            return (r, 'inside')
    return (None, 'none')


Linker.abs_field = _abs_field


def width(wk):
    try:
        return int(wk.split(':')[0])
    except ValueError:
        return 0


def parse_bases(s):
    """site_trace bases column -> [(base address, count, kind, record)]"""
    out = []
    for e in s.split(',') if s else []:
        if e.startswith('addr:'):
            continue
        p = e.split(':', 3)
        if len(p) == 4 and p[0].startswith('0x'):
            try:
                out.append((int(p[0], 16), int(p[1]), p[2], p[3]))
            except ValueError:
                pass
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--scan')
    o = ap.parse_args()
    scan = o.scan
    if not scan:
        scan = os.path.join(os.environ.get('TMPDIR', '/tmp'), 'rn_scan.tsv')
        subprocess.run([sys.executable, os.path.join(HERE, 'scan.py'), '--out', scan], check=True, stdout=subprocess.DEVNULL)

    # --- functions: ROM and name of every site
    rom = {}
    site_fn = {}
    for l in open(scan):
        f = l.rstrip('\n').split('\t')
        if len(f) > 4 and f[4] == 'sig' and f[3]:
            rom[(f[0], f[2])] = f[3]
        elif len(f) > 4 and f[4] in ('ld', 'st'):
            site_fn.setdefault((f[0], f[1].split(':')[0].split('.')[0]), set()).add(f[2])
    trace = collections.defaultdict(list)       # (file, line) -> rows
    for l in opener(os.path.join(DATA, 'site_trace.tsv.gz')):
        if l.startswith('file\t'):
            continue
        f = l.rstrip('\n').split('\t')
        site_fn.setdefault((f[0], f[1]), set()).add(f[2])
        trace[(f[0], f[1])].append(f)
    ptype = {}
    for l in open(os.path.join(DATA, 'pointer_types.tsv')):
        if l.startswith('#') or l.startswith('function\t'):
            continue
        f = l.rstrip('\n').split('\t')
        ptype[(f[1], f[0], f[2])] = f[3]

    def fn_label(file, name):
        return '%s:%s:%s' % (rom.get((file, name), ''), name, file)

    L = Linker()

    # --- applied names (names/rec_fields.tsv, built by rec_fields.py)
    applied = {}
    af = os.path.join(NAMES, 'rec_fields.tsv')
    if os.path.exists(af):
        for l in open(af):
            f = l.rstrip('\n').split('\t')
            if l.startswith('#') or f[0] == 'type':
                continue
            applied[(f[0], int(f[1]), f[2])] = f

    # --- layout rows
    rows = []
    for l in opener(os.path.join(DATA, 'record_layouts_sites.tsv.gz')):
        if l.startswith('record_type\t'):
            continue
        f = l.rstrip('\n').split('\t')
        rows.append(dict(type=f[0], off=int(f[1]), wk=f[2], n=int(f[3]), ns=int(f[4]), sites=f[5].split(',')))
    types = collections.Counter()
    for r in rows:
        types[r['type']] += r['ns']

    # --- step 1: type -> struct
    smap = {}
    for t in types:
        base, _, shift = t.partition('+')
        if base not in L.types:
            continue
        d = L.types[base]
        if shift == '*':
            conf, sh = 'low', None
            ev = 'interior base varies: sites resolved from recorded base addresses; %s' % d['how']
        else:
            sh = int(shift) if shift else 0
            conf = 'high' if d['kind'] == 'array' and not shift else 'medium'
            ev = d['how']
        if not d['named_root']:
            conf, ev = 'low', 'root has no named field; ' + ev
        smap[t] = (base, d['root'], sh, conf, ev, d)
    # field resolution
    for r in rows:
        r['struct'] = r['field'] = r['path'] = r['named'] = ''
        r['match'] = 'unlinked'
        r['resolved'] = 0     # sites resolved to a named field
        t = r['type']
        if t not in smap:
            continue
        base, root, sh, conf, ev, d = smap[t]
        w = width(r['wk'])
        if sh is not None:
            row, m = L.field_at(base, sh + r['off'], w)
            r['struct'], r['match'] = d['root'], m
            if row:
                r['struct'] = LEAF.sub('', row['path'].split('.')[0])
                r['field'], r['path'], r['named'] = row['leaf'], row['path'], 'yes' if row['conf'] else ''
                if r['named']:
                    r['resolved'] = r['ns']
            continue
        # T+*: resolve each site from the base addresses the recorder saw
        votes = collections.Counter()
        res_sites = 0
        for s in r['sites']:
            file, _, ln = s.rpartition(':')
            sv = collections.Counter()
            for tf in trace.get((file, ln), []):
                try:
                    toff = int(tf[6].replace('+idx', ''))
                except ValueError:
                    continue
                if tf[6].endswith('+idx') or toff != r['off']:
                    continue
                for (b, c, kind, rec) in parse_bases(tf[13]):
                    if kind not in ('array', 'struct'):
                        continue
                    reg = L.regs.find(b)
                    if not reg or reg[3] != base:
                        continue
                    lo, hi, stride, n, k = reg
                    if stride:
                        row, m = L.field_at(base, ((b - lo) % stride + r['off']) % stride, w)
                    else:
                        row, m = L.abs_field(b + r['off'], w)
                    if row and row['conf'] and m in ('exact', 'start', 'inside'):
                        sv[row['path']] += c
                    else:
                        sv['-'] += c
            if sv:
                top, c = sv.most_common(1)[0]
                if top != '-' and c * 5 >= sum(sv.values()) * 4:
                    votes[top] += 1
                    res_sites += 1
        r['struct'] = d['root']
        if votes:
            top, c = votes.most_common(1)[0]
            r['path'] = top
            r['field'] = LEAF.sub('', top.split('.')[-1])
            r['named'] = 'yes'
            r['match'] = 'trace-addr' if len(votes) == 1 else 'trace-addr-mixed'
            r['resolved'] = res_sites
            if len(votes) > 1:
                r['field'] = '/'.join(LEAF.sub('', k.split('.')[-1]) for k, _ in votes.most_common(3))
        else:
            r['match'] = 'interior'

    # --- write the struct map and the field map
    os.makedirs(NAMES, exist_ok=True)
    tot_sites = sum(r['ns'] for r in rows)
    res_sites = sum(r['resolved'] for r in rows)
    per_type = collections.defaultdict(lambda: [0, 0, 0])
    for r in rows:
        p = per_type[r['type']]
        p[0] += 1
        p[1] += r['ns']
        p[2] += r['resolved']
    with open(os.path.join(DATA, 'record_struct_map.tsv'), 'w') as w:
        w.write('# GENERATED by tools/refactor/record_names.py: PROPOSED link of each record type (pointer_types.py) to a named struct of state_map.tsv.\n')
        w.write('# base_offset = bytes the typed pointer sits inside the struct (T+N); `*` = varies (T+*, resolved per site from recorded bases). '
                'confidence: high = element of a curated array at its start, medium = state struct or interior shift, low = T+*.\n')
        w.write('# fields/sites = layout rows and field sites of the type; named_sites = sites that resolve to a named field.\n')
        w.write('record_type\tstruct\tstruct_root\tbase_offset\tconfidence\tfields\tsites\tnamed_sites\tevidence\n')
        for t in sorted(smap, key=lambda t: -types[t]):
            base, root, sh, conf, ev, d = smap[t]
            w.write('%s\t%s\t%s\t%s\t%s\t%d\t%d\t%d\t%s\n' % (
                t, base, root, '*' if sh is None else sh, conf, per_type[t][0], per_type[t][1], per_type[t][2],
                '%s; array 0x%08X stride 0x%X' % (ev, d['lo'], d['stride']) if d['kind'] == 'array' else '%s; base 0x%08X' % (ev, d['lo'])))
    with open(os.path.join(DATA, 'record_field_map.tsv'), 'w') as w:
        w.write('# GENERATED by tools/refactor/record_names.py: every layout row of data/record_layouts.tsv and the state-map field it inherits.\n')
        w.write('# match: exact (same offset and width), start (same offset, other width), inside (within a larger field), none, interior (T+* unresolved), '
                'trace-addr (T+* from recorded addresses), unlinked. named_sites = sites on a named field. '
                'applied_* = the name from names/rec_fields.tsv (applied_field starting unk_ = not yet named).\n')
        w.write('record_type\toffset\twidth_kind\tsites\tstruct\tfield\tstruct_path\tmatch\tnamed\tnamed_sites\t'
                'applied_struct\tapplied_field\tapplied_confidence\tapplied_source\n')
        for r in sorted(rows, key=lambda r: (r['type'], r['off'], r['wk'])):
            a = applied.get((r['type'], r['off'], r['wk']))
            r['applied'] = a
            w.write('%s\t%d\t%s\t%d\t%s\t%s\t%s\t%s\t%s\t%d\t%s\n' % (
                r['type'], r['off'], r['wk'], r['ns'], r['struct'], r['field'], r['path'], r['match'], r['named'], r['resolved'],
                '\t'.join([a[3], a[4], a[6], a[7]]) if a else '\t\t\t'))

    # --- step 2: work lists
    src_cache = {}

    def line_text(file, ln):
        if file not in src_cache:
            try:
                src_cache[file] = open(os.path.join(ROOT, 'game', file), errors='replace').read().split('\n')
            except OSError:
                src_cache[file] = []
        try:
            return ' '.join(src_cache[file][int(ln) - 1].split())
        except (IndexError, ValueError):
            return ''

    ASSIGN = re.compile(r'(?:^|[;{}\s])(?:[\w\s\*]*?[\s\*])?(\w+)\s*=\s*(?:\([^()]*\)\s*)?(?:pp_ld_\w+|LD\w*)\s*\(')

    def alloc(t):
        m = re.match(r'^heap_([0-9A-Fa-f]+)_(\d+)', t)
        if m:
            a = '0x' + m.group(1)
            names = sorted(n for (f, n), r in rom.items() if r.upper() == a.upper())
            return '%s %s, %s bytes' % (a, names[0] if names else '?', m.group(2))
        base = t.split('+')[0]
        if base in L.types:
            d = L.types[base]
            return 'static %s 0x%08X%s' % (d['kind'], d['lo'], ' stride 0x%X' % d['stride'] if d['stride'] else '')
        return ''

    work = [r for r in rows if r['resolved'] < r['ns'] or not r['named']]
    work = [r for r in work if r['resolved'] == 0]
    out = []
    for r in work:
        fns, ex, edge = [], [], collections.Counter()
        seen_fn = set()
        for s in r['sites']:
            file, _, ln = s.rpartition(':')
            names = sorted(site_fn.get((file, ln), []))
            for n in names:
                lab = fn_label(file, n)
                if lab not in fns:
                    fns.append(lab)
            txt = line_text(file, ln)
            m = ASSIGN.search(txt)
            if m:
                for n in names:
                    pt = ptype.get((file, n, m.group(1)))
                    if pt and pt != 'stack' and pt != '-':
                        edge[pt] += 1
            key = names[0] if names else s
            if txt and len(ex) < 3 and key not in seen_fn:
                seen_fn.add(key)
                ex.append('%s:%s %s' % (os.path.basename(file), ln, txt)[:160])
        out.append(dict(r, fns=fns, ex=ex, edge=', '.join('%s x%d' % kv for kv in edge.most_common(2)), alloc=alloc(r['type'])))
    out.sort(key=lambda r: (-r['ns'], r['type'], r['off']))
    hdr = 'type\toffset\twidth_kind\tsites\taccesses\tstatus\tlinked_struct\tallocation\tpointer_edge\tnfunctions\taccessors\texcerpts\n'
    cols = lambda r: '%s\t%d\t%s\t%d\t%d\t%s\t%s\t%s\t%s\t%d\t%s\t%s\n' % (
        r['type'], r['off'], r['wk'], r['ns'], r['n'], 'unlinked' if r['match'] == 'unlinked' else r['match'],
        r['struct'], r['alloc'], r['edge'], len(r['fns']), ';'.join(r['fns']), ' || '.join(r['ex']))
    with open(os.path.join(NAMES, 'rec_worklist.tsv'), 'w') as w:
        w.write('# GENERATED by tools/refactor/record_names.py: layout rows (record type, offset, width/kind) with no named field, most source sites first. '
                'status: unlinked = record type has no state-map struct; else the match against the linked struct (none/interior/start/inside/exact = field unnamed or absent). '
                'accessors = ROM:name:file; excerpts = up to 3 source lines (file:line text); pointer_edge = type of a variable this load is assigned to.\n')
        w.write(hdr)
        for r in out:
            w.write(cols(r))
    for f in os.listdir(NAMES):
        if re.match(r'rec_batch_\d+\.tsv$', f):
            os.remove(os.path.join(NAMES, f))
    bytype = collections.defaultdict(list)
    for r in out:
        bytype[r['type']].append(r)
    order = sorted(bytype, key=lambda t: -sum(r['ns'] for r in bytype[t]))
    batches, cur = [], []
    for t in order:
        rs = sorted(bytype[t], key=lambda r: r['off'])
        while rs:
            room = BATCH - len(cur)
            if cur and len(rs) > room and len(rs) <= BATCH:
                batches.append(cur)
                cur = []
                continue
            take, rs = rs[:max(room, 1)], rs[max(room, 1):]
            cur += take
            if len(cur) >= BATCH:
                batches.append(cur)
                cur = []
    if cur:
        batches.append(cur)
    for i, b in enumerate(batches, 1):
        with open(os.path.join(NAMES, 'rec_batch_%02d.tsv' % i), 'w') as w:
            w.write('# batch %d: %d fields of %d record types; name each (type, offset): a C field name + one-line meaning, from the excerpts.\n' % (
                i, len(b), len({r['type'] for r in b})))
            w.write(hdr)
            for r in b:
                w.write(cols(r))

    # --- step 3: numbers
    linked_t = len(smap)
    named_rows = sum(1 for r in rows if r['resolved'])
    wtypes = len(bytype)
    print('record types in layouts: %d; linked to a state-map struct: %d (%d sites of %d, %.1f%%)' % (
        len(types), linked_t, sum(types[t] for t in smap), tot_sites, 100.0 * sum(types[t] for t in smap) / tot_sites))
    print('layout field sites: %d; resolved to a NAMED field: %d (%.1f%%); field rows %d, with a named field %d' % (
        tot_sites, res_sites, 100.0 * res_sites / tot_sites, len(rows), named_rows))
    ap_named = [r for r in rows if r.get('applied') and not r['applied'][4].startswith('unk_')]
    ap_new = [r for r in ap_named if not r['named']]
    print('applied names (rec_fields.tsv): %d rows named (%d sites), of which %d rows (%d sites) had no named field before; '
          'record field rows with any name: %d of %d' % (
              len(ap_named), sum(r['ns'] for r in ap_named), len(ap_new), sum(r['ns'] for r in ap_new),
              sum(1 for r in rows if r['named'] or (r.get('applied') and not r['applied'][4].startswith('unk_'))), len(rows)))
    for t in sorted(smap, key=lambda t: -types[t])[:10]:
        print('  %-14s -> %-14s %5d sites, %5d named' % (t, smap[t][1], per_type[t][1], per_type[t][2]))
    print('work list: %d record types, %d fields, %d sites; %d batches' % (
        wtypes, len(out), sum(r['ns'] for r in out), len(batches)))
    print('  of which unlinked types: %d types, %d fields, %d sites' % (
        len({r['type'] for r in out if r['match'] == 'unlinked'}), sum(1 for r in out if r['match'] == 'unlinked'),
        sum(r['ns'] for r in out if r['match'] == 'unlinked')))


if __name__ == '__main__':
    main()
