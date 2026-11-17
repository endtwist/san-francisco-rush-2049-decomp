#!/usr/bin/env python3
"""tools/refactor/carry_evidence.py -- re-stamp source-hash evidence for rewritten files, only where G-obj proves it.

Evidence is tied to source: the mutation archives (tools/port/data/mutation/*.json) record, per function, the file
it was measured on and a hash of that file (`src`, `src_sha`), and tools/port/data/mutation/hand_x.tsv the hash of
a function body (`src`, `cfunc`, `body_sha256`). Rewriting a file makes the entry stale and the function drops
from V3 (tools/port/report.py counts an entry only while the hash matches; this happened once, docs/138).

Rule of the readability refactor (phase 1): evidence carries over to a rewritten file ONLY when G-obj proves its
object code identical (checkpoint 1: syntax and comments) or identical modulo the rename map (checkpoint 2).
This tool is that rule. It reads a G-obj result (tools/refactor/gobj.py --json PROOF) and, for every archive
entry whose file changed between the base revision and the working tree:

  * the file is CLEARED when it is a production unit of the proof and every compile pair of that unit is SAME
    (and, with renames, the proof was made with the same rename map); only then is the hash re-stamped;
  * an entry whose hash already did not match the file AT THE BASE is left alone (it was stale before this phase:
    carrying it over would launder it);
  * a changed file that G-obj did not clear (different, error, unchecked, not a unit of the proof) is REFUSED:
    its entries stay stale and the tool exits 1 listing them.

Every decision is logged to --log (TSV: part, function, src, old/new path, old/new hash, decision, proof).

  carry_evidence.py --proof gobj.json --base-rev REV [--path-map TSV] [--cfunc-map TSV] [--log FILE]
                    [--proof-units FILE] [--apply]

Without --apply nothing is written (a dry run that prints the same table).
  --path-map   old<TAB>new tree-relative paths of files that were renamed (checkpoint 2): the entry's `src` follows
  --cfunc-map  old<TAB>new C function names (checkpoint 2): hand_x.tsv's cfunc follows
  --proof-units  write the proof's unit table (unit, kind, result) next to the log, for the repository
"""
import argparse, hashlib, glob, json, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, HERE)
ARCH = os.path.join(ROOT, 'tools', 'port', 'data', 'mutation')
TREE = 'game'


def sha_bytes(b):
    return hashlib.sha256(b).hexdigest()


def git_show(rev, path):
    p = subprocess.run(['git', '-C', ROOT, 'show', '%s:%s' % (rev, path)], capture_output=True)
    return p.stdout if p.returncode == 0 else None


def body_span(src, cfunc):
    m = re.search(r'^[A-Za-z_][\w \*]*\b%s\s*\([^;{]*\)\s*\{' % re.escape(cfunc), src, re.M)
    if not m:
        return None
    i = m.end()
    depth, j = 1, i
    while depth and j < len(src):
        c = src[j]
        depth += (c == '{') - (c == '}')
        j += 1
    return i, j - 1


def body_sha(text, cfunc):
    sp = body_span(text, cfunc)
    if not sp:
        return None
    return hashlib.sha256(text[sp[0]:sp[1]].encode()).hexdigest()[:16]


def load_map(path):
    d = {}
    if path:
        for l in open(path):
            p = l.rstrip('\n').split('\t')
            if len(p) >= 2 and not l.startswith('#'):
                d[p[0]] = p[1]
    return d


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--proof', required=True)
    ap.add_argument('--base-rev', required=True)
    ap.add_argument('--path-map')
    ap.add_argument('--cfunc-map')
    ap.add_argument('--names', action='store_true', help='checkpoint 2: archive keys, hand_x names and logged text follow the function rename table (apply_names.py)')
    ap.add_argument('--log')
    ap.add_argument('--proof-units')
    ap.add_argument('--apply', action='store_true')
    a = ap.parse_args()

    proof = json.load(open(a.proof))
    proof_sha = sha_bytes(open(a.proof, 'rb').read())[:16]
    pmap = load_map(a.path_map)
    cmap = load_map(a.cfunc_map)
    rmap = {k: v for k, v in proof.get('renames', [])}
    N = None
    if a.names:
        import apply_names
        N = apply_names.Names()
        apply_names.load_plan_from_map()
        if not rmap:
            sys.exit('carry_evidence: --names needs a proof made with the symbol rename map (gobj.py --renames ...)')
    if cmap and {k: v for k, v in cmap.items()} != rmap:
        sys.exit('carry_evidence: the proof was made with another rename map than --cfunc-map '
                 '(rerun gobj.py --renames with the same table)')
    units = {}
    for u in proof['units']:
        units.setdefault(u['unit'], []).append(u)
    changed = set(proof.get('changed_files', []))
    only_one = set(proof.get('files_only_in_one_tree', []))

    def cleared(head_rel):
        """(ok, why) for the file at head_rel (tree-relative path in the working tree)"""
        us = units.get(head_rel)
        if not us:
            return False, 'not a unit of the G-obj proof'
        bad = [u for u in us if u['result'] != 'SAME']
        if bad:
            return False, 'G-obj %s' % '/'.join(sorted({u['result'] for u in bad}))
        return True, 'G-obj SAME x%d' % len(us)

    log = []   # rows
    refused = []
    nstale_base = 0
    changed_arch = {}   # path -> new data

    def new_name(n):
        """the name after the function rename (the key of an archive entry is the port's name)"""
        if N is None or n not in N.keys:
            return n
        if n in N.chain and n not in apply_names.PREFER_OLD:
            return n          # a chained name has no address here: the entry keeps it (listed by the caller)
        return N.keys[n]['proposed']

    def rename_text(x):
        """names inside the logged text (mutant labels, survivors)"""
        if N is None:
            return x
        rep = apply_names.Report()
        return apply_names.rep_line(N, x, 'data', 'archive', rep)

    def decide(part, name, src, old_sha, cur_text_getter):
        """-> (new_src, new_sha or None, decision) for an archive entry"""
        rel = src[len(TREE) + 1:] if src.startswith(TREE + '/') else src
        head_rel = pmap.get(rel, rel)
        head_path = os.path.join(ROOT, TREE, head_rel)
        base_bytes = git_show(a.base_rev, src)
        if base_bytes is None:
            return src, None, 'no base file'
        if sha_bytes(base_bytes) != old_sha:
            return src, None, 'STALE AT BASE (left)'
        if not os.path.exists(head_path):
            return src, None, 'REFUSED: file gone'
        head_bytes = open(head_path, 'rb').read()
        new_src = '%s/%s' % (TREE, head_rel)
        if sha_bytes(head_bytes) == old_sha and new_src == src:
            return src, None, 'unchanged'
        ok, why = cleared(head_rel)
        if not ok:
            return src, None, 'REFUSED: ' + why
        return new_src, sha_bytes(head_bytes), 'restamped (%s)' % why

    for fp in sorted(glob.glob(os.path.join(ARCH, '*.json'))):
        part = os.path.basename(fp)[:-5]
        d = json.load(open(fp))
        dirty = False
        out_d = {}
        for name in sorted(d):
            e = d[name]
            src = e.get('src')
            if not src or not e.get('src_sha'):
                out_d[new_name(name)] = e
                continue
            new_src, new_sha, dec = decide(part, name, src, e['src_sha'], None)
            nn = new_name(name)
            if dec == 'unchanged' and nn == name:
                out_d[name] = e
                continue
            log.append((part, name if nn == name else '%s -> %s' % (name, nn), src, new_src, e['src_sha'][:16],
                        (new_sha or '')[:16], dec, proof_sha))
            if dec.startswith('STALE AT BASE'):
                nstale_base += 1
                out_d[name] = e
            elif dec.startswith('REFUSED'):
                refused.append((part, name, src, dec))
                out_d[name] = e
            else:
                if N is not None and isinstance(e.get('log'), list):
                    e['log'] = [rename_text(x) if isinstance(x, str) else x for x in e['log']]   # before src: a final name is never renamed twice
                if new_sha:
                    e['src'], e['src_sha'] = new_src, new_sha
                out_d[nn] = e
                dirty = True
        if dirty:
            changed_arch[fp] = ('json', out_d)

    # hand_x.tsv: body hash of one function
    hx = os.path.join(ARCH, 'hand_x.tsv')
    if os.path.exists(hx):
        lines = open(hx).read().split('\n')
        cols = None
        out = []
        dirty = False
        for l in lines:
            if l.startswith('name\t'):
                cols = l.split('\t')
                out.append(l)
                continue
            if cols is None or l.startswith('#') or not l.strip():
                out.append(l)
                continue
            r = dict(zip(cols, l.split('\t')))
            src, cfunc, osha = r['src'], r['cfunc'], r['body_sha256']
            rel = src[len(TREE) + 1:]
            head_rel = pmap.get(rel, rel)
            base_bytes = git_show(a.base_rev, src)
            head_path = os.path.join(ROOT, TREE, head_rel)
            if base_bytes is None or not os.path.exists(head_path):
                out.append(l)
                continue
            base_text = base_bytes.decode('utf-8', 'replace')
            head_text = open(head_path, encoding='utf-8', errors='replace').read()
            part = 'hand_x'
            name = '%s/%s' % (r['name'], r['variant'])
            if body_sha(base_text, cfunc) != osha:
                log.append((part, name, src, src, osha, '', 'STALE AT BASE (left)', proof_sha))
                nstale_base += 1
                out.append(l)
                continue
            new_cfunc = cmap.get(cfunc, cfunc)
            nsha = body_sha(head_text, new_cfunc)
            if nsha == osha and head_rel == rel and new_cfunc == cfunc and new_name(r['name']) == r['name']:
                out.append(l)
                continue
            ok, why = cleared(head_rel)
            if not ok or nsha is None:
                dec = 'REFUSED: ' + (why if not ok else 'function not found')
                log.append((part, name, src, src, osha, '', dec, proof_sha))
                refused.append((part, name, src, dec))
                out.append(l)
                continue
            r['src'], r['cfunc'], r['body_sha256'] = 'game/' + head_rel, new_cfunc, nsha
            if N is not None:
                r['name'] = new_name(r['name'])
                for c in cols:
                    if c not in ('src', 'cfunc', 'body_sha256', 'name'):
                        r[c] = rename_text(r[c])
            log.append((part, name, src, r['src'], osha, nsha, 'restamped (%s)' % why, proof_sha))
            out.append('\t'.join(r[c] for c in cols))
            dirty = True
        if dirty:
            changed_arch[hx] = ('tsv', '\n'.join(out))

    # equivalent_manual.tsv: one row per surviving mutant owner decision, keyed by the function name
    em = os.path.join(ARCH, 'equivalent_manual.tsv')
    if N is not None and os.path.exists(em):
        out = []
        dirty = False
        for l in open(em).read().split('\n'):
            if not l or l.startswith('#') or l.startswith('function\t') or '\t' not in l:
                out.append(l)
                continue
            c = l.split('\t')
            c[0] = new_name(c[0])
            c[1:] = [rename_text(x) for x in c[1:]]
            n = '\t'.join(c)
            dirty = dirty or n != l
            out.append(n)
        if dirty:
            changed_arch[em] = ('tsv', '\n'.join(out))

    nre = sum(1 for r in log if r[6].startswith('restamped'))
    print('carry_evidence: proof %s (base %s, head %s): %d restamped, %d refused, %d stale at base (left)' % (
        proof_sha, proof.get('base_rev'), proof.get('head'), nre, len(refused), nstale_base))
    if a.log:
        with open(a.log, 'w') as f:
            f.write('# carry_evidence.py: every re-stamp of source-hash evidence and the G-obj proof behind it (proof = sha256 prefix of the gobj.py --json file)\n')
            f.write('part\tfunction\tsrc_old\tsrc_new\thash_old\thash_new\tdecision\tproof\n')
            for r in log:
                f.write('\t'.join(r) + '\n')
    if a.proof_units:
        with open(a.proof_units, 'w') as f:
            f.write('# gobj.py --json result behind %s: base %s, head %s, renames %d, changed files %d\n' % (
                proof_sha, proof.get('base_rev'), proof.get('head'), len(rmap), len(changed)))
            f.write('unit\tkind\tresult\n')
            for u in sorted(proof['units'], key=lambda u: (u['unit'], u['kind'])):
                f.write('%s\t%s\t%s\n' % (u['unit'], u['kind'], u['result']))
    if a.apply:
        for fp, (kind, d) in changed_arch.items():
            if kind == 'json':
                with open(fp, 'w') as f:
                    json.dump(d, f, indent=0, sort_keys=True)
            else:
                with open(fp, 'w') as f:
                    f.write(d)
        print('carry_evidence: wrote %s' % ', '.join(os.path.relpath(p, ROOT) for p in sorted(changed_arch)))
    for part, name, src, dec in refused:
        print('REFUSED %s %s %s: %s' % (part, name, src, dec), file=sys.stderr)
    sys.exit(1 if refused else 0)


if __name__ == '__main__':
    main()
