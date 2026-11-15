#!/usr/bin/env python3
"""Resolve the standard batch-15 lane-merge conflicts in the coverage/evidence data (run from repo root during a
conflicted `git merge <branch>`). Code conflicts are NOT handled; they are listed and the script exits 1.
  lists   (hwonly.tsv, hwonly_proposed.tsv, noout.tsv, argmaps.txt, ipa_maps*.txt, equivalent_manual.tsv): union of
          both sides, then de-duplicated by key (hwonly: addr,branch,outcome; equivalent: function,mutant; else line)
  evidence.tsv: 3-way by (part,name); a row changed on both sides keeps the stronger level (printed)
  mutation/*.json: 3-way by function; both changed -> the record with more killed (printed)
  evidence.meta.json: ours.  generated (levels/gaps/reachmap*/thin_evidence/lane_evidence/dispatch/replaced): theirs,
  regenerated afterwards by the caller (lane_evidence.py, replaced.py, reachmap.py report; dispatch via make regcheck)
"""
import json, re, subprocess, sys

RANK = {'V3': 9, 'EMPTY': 9, 'NOMUT': 8, 'NOOUT': 8, 'V2': 6, 'V1': 5, 'VACUOUS': 3, 'UNTESTED': 2}
GEN = ('tools/coverage/data/levels.tsv', 'tools/coverage/data/gaps.tsv', 'tools/coverage/data/reachmap.json',
       'tools/coverage/data/reachmap.md', 'tools/coverage/data/thin_evidence.tsv', 'tools/coverage/data/lane_evidence.tsv',
       'tools/coverage/data/dispatch.tsv', 'tools/port/data/replaced.tsv', 'tools/coverage/data/attribution.tsv')


def git(*a):
    return subprocess.run(['git'] + list(a), capture_output=True, text=True, check=True).stdout


def stage(n, p):
    r = subprocess.run(['git', 'show', ':%d:%s' % (n, p)], capture_output=True, text=True)
    return r.stdout if r.returncode == 0 else None


def lines_union(p):
    o, t = stage(2, p) or '', stage(3, p) or ''
    seen, out = set(), []
    def key(l):
        c = l.rstrip('\n').split('\t')
        if 'hwonly' in p and l.startswith('0x') and len(c) >= 3:
            return ('hw', c[0].upper(), c[1].upper(), c[2])
        if 'equivalent_manual' in p and len(c) >= 2 and not l.startswith('#'):
            return ('eq', c[0], c[1])
        return ('l', l)
    out = list(o.splitlines(True))                      # ours in full, in order
    seen = {key(l) for l in out}
    for l in t.splitlines(True):                         # then each of theirs not already present (by key)
        k = key(l)
        if k not in seen:
            seen.add(k)
            out.append(l)
    final, kept = [], set()                              # de-duplicate keyed rows that were already doubled
    for l in out:
        k = key(l)
        if k[0] != 'l' and k in kept:
            continue
        kept.add(k)
        final.append(l)
    open(p, 'w').write(''.join(final))


def evidence(p):
    def load(n):
        ls = stage(n, p).splitlines(True)
        rows, order = {}, []
        for l in ls[1:]:
            c = l.rstrip('\n').split('\t')
            if len(c) < 2:
                continue
            rows[(c[0], c[1])] = l
            order.append((c[0], c[1]))
        return ls[0], ls[0].rstrip('\n').split('\t').index('level'), rows, order
    _, _, B, _ = load(1)
    ho, li, O, oo = load(2)
    ht, _, T, to = load(3)
    assert ho == ht, 'evidence header differs'
    out = dict(O)
    for k in set(O) | set(T):
        b, o, t = B.get(k), O.get(k), T.get(k)
        if o == t:
            continue
        if o == b:
            out[k] = t
        elif t != b:
            lo = o.split('\t')[li] if o else ''
            lt = t.split('\t')[li] if t else ''
            out[k] = t if RANK.get(lt, 0) > RANK.get(lo, 0) else o
            print('  evidence both-changed', k, 'ours', lo, 'theirs', lt, '->', 'theirs' if out[k] is t else 'ours')
        if out.get(k) is None:
            out.pop(k, None)
    order = oo + [k for k in to if k not in set(oo)]
    open(p, 'w').write(ho + ''.join(out[k] for k in order if k in out))


def mutjson(p):
    def ld(n):
        try:
            return json.loads(stage(n, p) or '{}')
        except ValueError:                      # a criss-cross merge's virtual base can hold conflict markers
            print('  (stage %d of %s unparseable: treated as empty base)' % (n, p))
            return {}
    b, o, t = ld(1), ld(2), ld(3)
    out = dict(o)
    for k in set(o) | set(t):
        if o.get(k) == t.get(k):
            continue
        if o.get(k) == b.get(k):
            if k in t: out[k] = t[k]
            else: out.pop(k, None)
        elif t.get(k) != b.get(k):
            ko, kt = (o.get(k) or {}).get('killed', -1), (t.get(k) or {}).get('killed', -1)
            out[k] = t[k] if (k in t and kt > ko) else o.get(k, t.get(k))
            print('  mutation both-changed', p.split('/')[-1], k, 'ours', ko, 'theirs', kt)
    json.dump(out, open(p, 'w'), indent=1, sort_keys=True)
    open(p, 'a').write('\n')


def main():
    files = [f for f in git('diff', '--name-only', '--diff-filter=U').split('\n') if f]
    code = []
    for f in files:
        if f in GEN:
            git('checkout', '--theirs', f)
        elif f.endswith('evidence.meta.json'):
            git('checkout', '--ours', f)
        elif f.endswith('evidence.tsv'):
            evidence(f)
        elif '/mutation/' in f and f.endswith('.json'):
            mutjson(f)
        elif re.search(r'(hwonly(_proposed)?\.tsv|noout\.tsv|argmaps\.txt|ipa_maps[^/]*\.txt|equivalent_manual\.tsv)$', f):
            lines_union(f)
        else:
            code.append(f)
            continue
        print('resolved', f)
    if code:
        print('UNRESOLVED (code, handle by hand):', ' '.join(code))
        sys.exit(1)


if __name__ == '__main__':
    main()
