#!/usr/bin/env python3
"""tools/refactor/rec_fields.py -- merge the drafted record field names into one applied table.

Input:  names/rec_names_H1..H5.tsv   Haiku drafts (type, offset, width_kind, struct_name, field_name, c_type, confidence, evidence)
        names/rec_review.tsv         sample review of those drafts (verdict ok / wrong + fixed_name / unclear)
        data/record_field_map.tsv    existing named fields of linked types (reserved: no duplicate within a type)
        game/runtime/state.h         macro names (a field must not share a name with a macro)
Output: names/rec_fields.tsv   type, offset, width_kind, struct_name, field_name, c_type, confidence, source, guess

Rules (names/rec_review.tsv gives the measured error rates behind them):
  * offsets >= 0x80000000 are global-address indices (H1 batch 4), not fields: dropped.
  * one struct_name per type (the most common draft; ties to the first).
  * review: `wrong` takes fixed_name, `unclear` is demoted to unk_.
  * confidence low (and every unclear) is demoted to unk_<hex offset> (unk_neg_<hex> below 0); the drafted name goes to the
    guess column. high and medium names are kept (every lane's high+medium sampled error rate is below 15%).
  * valid C identifier; not a C keyword, a typedef name or a state.h macro (a trailing _ is added); unique within the
    struct and against the named fields record_field_map.tsv already has for the type: same-offset clashes get a width
    suffix (_u8, _s16, _f32), other clashes a _<hex offset> suffix on every member of the clash.

  python3 tools/refactor/rec_fields.py
"""
import collections, os, re

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
NAMES = os.path.join(HERE, 'names')
DATA = os.path.join(HERE, 'data')

KEYWORDS = set('''auto break case char const continue default do double else enum extern float for goto if inline int long
register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while _Bool _Complex
_Imaginary asm bool true false NULL s8 u8 s16 u16 s32 u32 s64 u64 f32 f64 size_t'''.split())
IDENT = re.compile(r'^[A-Za-z_][A-Za-z0-9_]*$')
DEFINE = re.compile(r'^\s*#\s*define\s+([A-Za-z_]\w*)')
KIND = {'u': 'u', 's': 's', 'f': 'f', 'ptr': 'p'}


def macros():
    out = set()
    for l in open(os.path.join(ROOT, 'game', 'runtime', 'state.h'), errors='replace'):
        m = DEFINE.match(l)
        if m:
            out.add(m.group(1))
    return out


def wsuffix(wk):
    w, _, k = wk.partition(':')
    return '%s%d' % (KIND.get(k, 'x'), 8 * int(w)) if w.isdigit() else wk.replace(':', '_')


def unk_name(off):
    return 'unk_%x' % off if off >= 0 else 'unk_neg_%x' % -off


def sanitize(n):
    n = re.sub(r'\W', '_', n.strip())
    if not n or n[0].isdigit():
        n = 'f_' + n
    return n


def load_drafts():
    rows = []
    for lane in range(1, 6):
        for l in open(os.path.join(NAMES, 'rec_names_H%d.tsv' % lane)):
            f = l.rstrip('\n').split('\t')
            if len(f) < 8 or f[0] == 'type':
                continue
            rows.append(dict(type=f[0], off=int(f[1]), wk=f[2], struct=f[3], name=f[4], ctype=f[5], conf=f[6],
                             lane='H%d' % lane, evidence=f[7]))
    return rows


def load_review():
    rv = {}
    for l in open(os.path.join(NAMES, 'rec_review.tsv')):
        f = l.rstrip('\n').split('\t')
        if l.startswith('#') or f[0] == 'type':
            continue
        rv[(f[0], int(f[1]), f[5])] = (f[2], f[3])
    return rv


def main():
    rows = load_drafts()
    review = load_review()
    stats = collections.Counter()
    seen, kept = set(), []
    for r in rows:
        if r['off'] >= 0x80000000:
            stats['dropped_global_address'] += 1
            continue
        k = (r['type'], r['off'], r['wk'])
        if k in seen:
            stats['dropped_duplicate_row'] += 1
            continue
        seen.add(k)
        kept.append(r)
    # one struct_name per type
    votes = collections.defaultdict(collections.Counter)
    first = {}
    for r in kept:
        votes[r['type']][r['struct']] += 1
        first.setdefault((r['type'], r['struct']), len(first))
    sname = {t: sorted(c, key=lambda s: (-c[s], first[(t, s)]))[0] for t, c in votes.items()}
    stats['types_with_struct_name_conflict'] = sum(1 for t, c in votes.items() if len(c) > 1)
    out = []
    for r in kept:
        name, conf, src, guess = sanitize(r['name']), r['conf'], r['lane'], ''
        verdict, fixed = review.get((r['type'], r['off'], r['wk']), ('', ''))
        if verdict == 'wrong' and fixed:
            name, src = sanitize(fixed), src + '+review-fixed'
            stats['review_fixed'] += 1
        elif verdict == 'unclear':
            guess, name, conf, src = name, unk_name(r['off']), 'low', src + '+review-unclear'
            stats['review_unclear_demoted'] += 1
        elif conf == 'low' and not name.startswith('unk_'):
            guess, name, src = name, unk_name(r['off']), src + '+low-demoted'
            stats['low_demoted'] += 1
        elif verdict == 'ok':
            src += '+review-ok'
        if name.startswith('unk_'):
            conf = 'low'
        out.append(dict(type=r['type'], off=r['off'], wk=r['wk'], struct=sname[r['type']], name=name, ctype=r['ctype'],
                        conf=conf, src=src, guess=guess))
    # reserved names: macros, keywords, existing named fields of the type
    reserved = macros() | KEYWORDS
    existing = collections.defaultdict(dict)   # type -> name -> offset
    for l in open(os.path.join(DATA, 'record_field_map.tsv')):
        f = l.rstrip('\n').split('\t')
        if l.startswith('#') or f[0] == 'record_type' or len(f) < 9 or f[8] != 'yes':
            continue
        existing[f[0]].setdefault(f[5], int(f[1]))
    for r in out:
        while r['name'] in reserved:
            r['name'] += '_'
            stats['reserved_name_suffixed'] += 1
    for _ in range(4):
        groups = collections.defaultdict(list)
        for r in out:
            groups[(r['type'], r['name'])].append(r)
        changed = False
        for (t, n), g in groups.items():
            clash_existing = n in existing[t] and any(r['off'] != existing[t][n] for r in g)
            if len(g) < 2 and not clash_existing:
                continue
            changed = True
            if len({r['off'] for r in g}) == 1 and not clash_existing:
                for r in g:
                    r['name'] = '%s_%s' % (n, wsuffix(r['wk']))
                stats['dup_width_suffixed'] += len(g)
            else:
                for r in g:
                    r['name'] = '%s_%s' % (n, ('%x' % r['off']) if r['off'] >= 0 else 'neg%x' % -r['off'])
                    if len(g) > 1 and len({x['off'] for x in g}) < len(g):
                        r['name'] += '_' + wsuffix(r['wk'])
                stats['dup_offset_suffixed'] += len(g)
        if not changed:
            break
    bad = [r for r in out if not IDENT.match(r['name'])]
    assert not bad, bad[:3]
    assert len({(r['type'], r['name']) for r in out}) == len(out)
    assert not any(r['name'] in reserved for r in out)
    out.sort(key=lambda r: (r['type'], r['off'], r['wk']))
    with open(os.path.join(NAMES, 'rec_fields.tsv'), 'w') as w:
        w.write('# GENERATED by tools/refactor/rec_fields.py from names/rec_names_H1..H5.tsv and names/rec_review.tsv: the applied record field names. '
                'source = draft lane + review outcome; guess = drafted name of a demoted row (unk_ in field_name).\n')
        w.write('type\toffset\twidth_kind\tstruct_name\tfield_name\tc_type\tconfidence\tsource\tguess\n')
        for r in out:
            w.write('\t'.join([r['type'], str(r['off']), r['wk'], r['struct'], r['name'], r['ctype'], r['conf'], r['src'], r['guess']]) + '\n')
    named = sum(1 for r in out if not r['name'].startswith('unk_'))
    print('draft rows %d -> applied %d (%d named, %d unk_ with guess); %s' % (
        len(rows), len(out), named, len(out) - named, ', '.join('%s %d' % kv for kv in sorted(stats.items()))))


if __name__ == '__main__':
    main()
