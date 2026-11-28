#!/usr/bin/env python3
"""tools/native/names_rewrite.py -- rewrite the sources to the names gen_native.py applied (tools/native/names/applied.tsv).

Every use of a name of game/native/types.h is found through libclang (tools/native/placeholder_refs.py: file, line, column of the identifier, the
declaration it resolves to), so a member `unk_14` of one struct is renamed and the `unk_14` of another struct is not. The use table has to be made against the
types.h from before the rename (`placeholder_refs.py --out REFS.json` with that types.h in place); `--old-types` is that file.

  python3 tools/native/names_rewrite.py --refs REFS.json --old-types OLD_types.h [--dry-run]

Steps
  1. the identifiers at the recorded positions (roots, types, struct ids, members); a position whose text is not the old name is reported, not edited;
  2. typedefs and macros that were already the name (`typedef heap_800992AC_5440 SndNode;`, `#define current_player unk_801543D4`) are deleted when they
     now name themselves, and their other spellings (`SndEventSlot`, `paint_colours`) become the new name;
  3. the remaining spellings of an old root, type or struct id (comments, text, code the compiler did not see) and of `<old root>.<old member>` in comments.
"""
import argparse, collections, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
APPLIED = os.path.join(HERE, 'names', 'applied.tsv')
GENERATED = {'game/native/types.h', 'game/native/native_layout.c', 'game/native/layout_callbacks.c', 'game/native/layout_callbacks.h'}
# text that records history or is keyed by the old names stays as it is
SKIP_PREFIX = ('tools/native/names/', 'tools/native/evidence/', 'tools/native/rounds/', 'tools/native/proof/', 'tools/refactor/', 'tools/native/naming_worklist', 'tools/native/prune_used',
               'tools/native/native_layout.tsv', 'tools/native/native_model.md', 'tools/native/heap_types.spec', 'tools/native/rest', 'plans/', 'tools/native/address_audit',
               'tools/native/names_rewrite.py', 'tools/native/names_merge.py', 'tools/native/gen_native.py', 'tools/native/placeholder_')
TEXT_EXT = ('.c', '.h', '.inc', '.md', '.tsv', '.py', '.sh', '.txt', '.mk', '.json', '.swift', '.spec')


def load_applied():
    m = {'root': {}, 'type': {}, 'field': {}, 'sid': {}}
    for l in open(APPLIED):
        if l.startswith('#') or l.startswith('kind\t') or not l.strip():
            continue
        k, o, n = l.rstrip('\n').split('\t')
        m[k][o] = n
    return m


def parse_old_types(path):
    """line number -> struct name for every member line; root name -> struct type name"""
    line_struct, root_type = {}, {}
    cur = None
    for no, l in enumerate(open(path), 1):
        m = re.match(r'struct (\w+) \{$', l)
        if m:
            cur = m.group(1)
            continue
        if cur is not None:
            if l.startswith('};'):
                cur = None
            else:
                line_struct[no] = cur
            continue
        m = re.match(r'extern (\w+) (\w+)(?:\[[^\]]*\])?;', l)
        if m:
            root_type[m.group(2)] = m.group(1)
    return line_struct, root_type


def tokens_at(text_lines, line, col, old):
    s = text_lines[line - 1]
    return s[col - 1:col - 1 + len(old)] == old and not re.match(r'\w', s[col - 1 + len(old):col + len(old)] or ' ') and (col == 1 or not re.match(r'\w', s[col - 2]))


MACRO_DEF = re.compile(r'^\s*#\s*define\s+(\w+)')


def source_files_text():
    for top in ('game', 'tools'):
        for dp, dn, fn in os.walk(os.path.join(ROOT, top)):
            dn[:] = [d for d in dn if d != '.git']
            for f in fn:
                if f.endswith(('.c', '.h', '.inc')):
                    rel = os.path.relpath(os.path.join(dp, f), ROOT)
                    if rel not in GENERATED and not rel.startswith(SKIP_PREFIX):
                        yield rel


class MacroIndex:
    """name -> [(file, first line, last line)] of every object-like or function-like macro of the sources"""

    def __init__(self, cache):
        self.defs = collections.defaultdict(list)
        self.cache = cache
        for rel in source_files_text():
            lines = self.lines(rel)
            i = 0
            while i < len(lines):
                m = MACRO_DEF.match(lines[i])
                if m:
                    j = i
                    while lines[j].rstrip().endswith('\\') and j + 1 < len(lines):
                        j += 1
                    self.defs[m.group(1)].append((rel, i, j))
                    i = j
                i += 1

    def lines(self, rel):
        if rel not in self.cache:
            self.cache[rel] = open(os.path.join(ROOT, rel), errors='surrogateescape').read().split('\n')
        return self.cache[rel]


def macro_pass(miss, cache, dry):
    """a use of an old name inside a macro is recorded at the place the macro is used, not in its body: find the macro the identifier at that place is, and
    rewrite the old name in its body (and in the bodies of the macros that body uses)"""
    idx = MacroIndex(cache)
    done, unresolved = set(), []

    def fix(mname, old, new, rel_hint, depth, seen):
        hit = False
        for (rel, i, j) in sorted(idx.defs.get(mname, []), key=lambda d: (d[0] != rel_hint, d[0])):
            lines = idx.lines(rel)
            body = '\n'.join(lines[i:j + 1])
            hd = MACRO_DEF.match(lines[i])
            head_end = hd.end()
            if (rel, i, old) in done:
                hit = True
                continue
            seg = body[head_end - 0:]
            if re.search(r'(?<![\w.])' + re.escape(old) + r'\b', seg) or re.search(r'\b' + re.escape(old) + r'\b', seg):
                pat = re.compile(r'\b' + re.escape(old) + r'\b')
                nb = body[:head_end] + pat.sub(new, seg)
                lines[i:j + 1] = nb.split('\n')
                done.add((rel, i, old))
                hit = True
            elif depth < 4:
                for sub in set(re.findall(r'[A-Za-z_]\w*', seg)):
                    if sub in idx.defs and sub != mname and (sub, rel) not in seen:
                        seen.add((sub, rel))
                        hit = fix(sub, old, new, rel, depth + 1, seen) or hit
        return hit
    n = 0
    for (f, line, col, old, new, ident) in miss:
        if not ident or not fix(ident, old, new, f, 0, set()):
            unresolved.append((f, line, col, old, new, ident))
        else:
            n += 1
    print('macro pass: %d use sites resolved to a macro body (%d bodies edited), %d unresolved' % (n, len(done), len(unresolved)))
    for u in unresolved[:60]:
        print('  unresolved', u)
    miss[:] = unresolved


def alias_pass(ap_, dry):
    """step 2: typedefs and macros that gave a renamed type or global a name of its own. One that now names itself goes; another spelling of the same
    type or lower-case global (`SndEventSlot`, `paint_colours`) is replaced by the new name wherever it is used, and its definition goes"""
    types_new = {**{n: n for n in ap_['type'].values()}, **ap_['type']}
    roots_new = {**{n: n for n in ap_['root'].values()}, **ap_['root']}
    rx_td = re.compile(r'^\s*typedef\s+(?:struct\s+)?(\w+)\s+(\w+)\s*;\s*(?:/\*.*\*/)?\s*$')
    rx_df = re.compile(r'^\s*#\s*define\s+(\w+)\s+\(?\s*(\w+)\s*\)?\s*(?:/\*.*\*/)?\s*$')
    texts = {}
    for rel in source_files_text():
        texts[rel] = open(os.path.join(ROOT, rel), errors='surrogateescape').read().split('\n')
    remove = collections.defaultdict(list)     # file -> lines (0-based)
    repl = {}                                  # alias -> new name
    for rel, lines in texts.items():
        for i, l in enumerate(lines):
            m = rx_td.match(l)
            if m and m.group(1) in types_new:
                new = types_new[m.group(1)]
                remove[rel].append(i)
                if m.group(2) != new:
                    repl[m.group(2)] = new
                continue
            m = rx_df.match(l)
            if m and m.group(2) in roots_new and re.match(r'^[a-z][a-z0-9_]*$', m.group(1)):
                new = roots_new[m.group(2)]
                remove[rel].append(i)
                if m.group(1) != new:
                    repl[m.group(1)] = new
    if repl:
        rx = re.compile(r'\b(' + '|'.join(sorted(map(re.escape, repl), key=len, reverse=True)) + r')\b')
        for rel, lines in texts.items():
            for i, l in enumerate(lines):
                if i in remove.get(rel, ()):
                    continue
                if rx.search(l):
                    lines[i] = rx.sub(lambda m: repl[m.group(1)], l)
    n = 0
    for rel, idxs in remove.items():
        lines = texts[rel]
        for i in sorted(idxs, reverse=True):
            if dry:
                print('  remove %s:%d %s' % (rel, i + 1, lines[i].strip()[:100]))
            del lines[i]
            n += 1
    print('step 2: %d typedef / define lines removed, %d other spellings replaced: %s' % (n, len(repl), ', '.join('%s->%s' % kv for kv in sorted(repl.items()))))
    if not dry:
        w = 0
        for rel, lines in texts.items():
            path = os.path.join(ROOT, rel)
            text = '\n'.join(lines)
            if open(path, errors='surrogateescape').read() != text:
                open(path, 'w', errors='surrogateescape').write(text)
                w += 1
        print('files written: %d' % w)


def comment_pass(ap_, refs_files, root_type, dry):
    """step 3: the old spellings that are left in the comments of the files that use native/types.h: `<old global>[i].<old member>`, `<old struct>.<old member>`,
    then every old global, type and struct id name"""
    fmap = {}
    for k, n in ap_['field'].items():
        s_, m_ = k.split('.', 1)
        fmap[(s_, m_)] = n
    pairs = {}
    for r, st in root_type.items():
        if r in ap_['root'] or any(k[0] == st for k in fmap):
            pairs[r] = (ap_['root'].get(r, r), st)
    for st in {k[0] for k in fmap}:
        pairs.setdefault(st, (ap_['type'].get(st, st), st))
    names = {**ap_['root'], **ap_['type'], **ap_['sid']}
    rx_pair = re.compile(r'\b(' + '|'.join(sorted(map(re.escape, pairs), key=len, reverse=True)) + r')((?:\[[^\]]*\])?)(\.|->)(\w+)\b') if pairs else None
    rx_name = re.compile(r'\b(' + '|'.join(sorted(map(re.escape, names), key=len, reverse=True)) + r')\b')
    rx_com = re.compile(r'/\*.*?\*/|//[^\n]*', re.S)

    def fix(m):
        t = m.group(0)
        if rx_pair is not None:
            def pr(mm):
                new_owner, st = pairs[mm.group(1)]
                nm = fmap.get((st, mm.group(4)))
                return new_owner + mm.group(2) + mm.group(3) + (nm if nm else mm.group(4))
            t = rx_pair.sub(pr, t)
        return rx_name.sub(lambda mm: names[mm.group(1)], t)
    w = 0
    for rel in source_files_text():
        if rel in ('game/runtime/state.h', 'game/runtime/records.h'):
            continue
        path = os.path.join(ROOT, rel)
        text = open(path, errors='surrogateescape').read()
        if rel not in refs_files and not re.search(r'#\s*include\s+"(?:native/|n64_)', text):
            continue
        new = rx_com.sub(fix, text)
        if new != text:
            w += 1
            if not dry:
                open(path, 'w', errors='surrogateescape').write(new)
    print('step 3: comments rewritten in %d files' % w)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--refs', default='')
    ap.add_argument('--old-types', default='')
    ap.add_argument('--dry-run', action='store_true')
    ap.add_argument('--alias', action='store_true', help='step 2 (after step 1 was written)')
    ap.add_argument('--only-alias', action='store_true', help='step 2 only')
    ap.add_argument('--only-comments', action='store_true', help='step 3 only')
    args = ap.parse_args()
    ap_ = load_applied()
    if args.only_alias:
        alias_pass(ap_, args.dry_run)
        return 0
    if args.only_comments:
        refs = json.load(open(args.refs))
        files = {f for locs in refs['hits'].values() for f, l, c in locs}
        comment_pass(ap_, files, parse_old_types(args.old_types)[1], args.dry_run)
        return 0
    refs = json.load(open(args.refs))
    line_struct, root_type = parse_old_types(args.old_types)
    fmap = {}
    for k, n in ap_['field'].items():
        s, m = k.split('.', 1)
        fmap[(s, m)] = n
    edits = collections.defaultdict(dict)       # file -> {(line, col): (old, new)}
    miss = []
    stat = collections.Counter()
    for key, locs in refs['hits'].items():
        p = key.split('\t')
        if p[0] == 'field':
            ln, nm = int(p[1]), p[2]
            st = line_struct.get(ln)
            new = fmap.get((st, nm))
            kind = 'field'
        elif p[0] == 'root':
            nm, new, kind = p[1], ap_['root'].get(p[1]), 'root'
        elif p[0] == 'type':
            nm, new, kind = p[1], ap_['type'].get(p[1]), 'type'
        else:
            nm, new, kind = p[1], ap_['sid'].get(p[1]), 'sid'
        if new is None or new == nm:
            continue
        for f, line, col in locs:
            edits[f].setdefault((line, col), []).append((nm, new, kind))
    cache = {}
    for f, es in sorted(edits.items()):
        path = os.path.join(ROOT, f)
        if f in GENERATED:
            continue
        lines = open(path, errors='surrogateescape').read().split('\n')
        cache[f] = lines
        for (line, col), lst in sorted(es.items(), reverse=True):
            for (old, new, kind) in lst:
                if line <= len(lines) and tokens_at(lines, line, col, new):
                    continue                                   # done by an earlier run
                if line > len(lines) or not tokens_at(lines, line, col, old):
                    mm = re.match(r'[A-Za-z_]\w*', lines[line - 1][col - 1:]) if line <= len(lines) else None
                    miss.append((f, line, col, old, new, mm.group(0) if mm else ''))
                    continue
                s = lines[line - 1]
                lines[line - 1] = s[:col - 1] + new + s[col - 1 + len(old):]
                stat[kind] += 1
    macro_pass(miss, cache, args.dry_run)
    print('step 1: %d identifiers edited (%s) in %d files; %d positions did not hold the name' % (sum(stat.values()), ', '.join('%s %d' % kv for kv in sorted(stat.items())), len(cache), len(miss)))
    for m in miss[:40]:
        print('  miss', m)
    if not args.dry_run:
        nfiles = 0
        for f, lines in cache.items():
            path = os.path.join(ROOT, f)
            text = '\n'.join(lines)
            if open(path, errors='surrogateescape').read() != text:
                open(path, 'w', errors='surrogateescape').write(text)
                nfiles += 1
        print('files written: %d' % nfiles)
    alias_pass(ap_, args.dry_run) if args.alias else None
    return 0


if __name__ == '__main__':
    sys.exit(main())
