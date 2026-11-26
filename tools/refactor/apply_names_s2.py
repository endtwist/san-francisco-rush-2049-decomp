#!/usr/bin/env python3
"""tools/refactor/apply_names_s2.py -- apply tools/refactor/names_s2.tsv (step 2 readability names) to the tree.

  python3 tools/refactor/apply_names_s2.py [--check] [--skip-touched BASE] [--skip FILE ...] [--verify DIR] [--list]

What is renamed (kind column of names_s2.tsv):
  record-type   rec_X -> rec_Y and its struct tag rec_X_s -> rec_Y_s: C/C++ sources and headers under game/ and tools/, and the struct
                column of tools/refactor/data/record_table.tsv
  record-field  Type.member: the member inside the records.h block of record type Type (the `/* Type */` comment up to the next blank
                line), and the field column of that type's rows in record_table.tsv
  state-type, state-macro, state-object, test-macro
                whole identifiers in the C sources under game/ and tools/, in the state tables tools/refactor/data/field_table.tsv and
                state_macros.tsv (the LD/ST rewrite templates paste obj##_t / obj##_base), in tools/refactor/gen_state_h.py (the generator
                writes LD_BAD / ST_BAD) and in tools/native/dc_headers.tsv
  model-field   Struct.member of the native model: the member in game/native/types.h (struct Struct), its offsetof / name string /
                _Static_assert in game/native/native_layout.c, its rows in tools/native/native_layout.tsv, native_raw.tsv, prune_used.tsv,
                its line in tools/native/heap_types.spec, and `.member` / `->member` in game/ C code (only when no other struct of types.h
                has a member of that name, so the access can only be this one)

Checks before anything is written (exit 2 on a failure, nothing written):
  * collision: a new name that already exists in the tree as an identifier while the old name still exists (per scope: the whole
    tree for global kinds, the struct block for record-field / model-field)
  * two old names mapping to one new name in the same scope, or a new name that is itself a placeholder (readability_gate NAME_RX)
Idempotent: a row whose old name is gone and whose new name is present is already applied; a second run changes nothing.

--skip-touched BASE  leave alone every file that a branch native/A2-*, native/S2-convert-* (native/A2-visual included) modified relative
                     to BASE (git diff --name-only BASE...branch); the skipped rows are listed, to be applied at the merge
--skip FILE          leave FILE alone as well (repeatable)
--check              report what would change, write nothing; exit 1 if anything is pending
--verify DIR         compile every changed .c file (and one translation unit per changed header) before and after with the game flags into
                     DIR, and compare the object files byte for byte; a header no .c includes is compiled on its own (syntax and
                     _Static_asserts). Exit 3 on a difference.
"""
import argparse, collections, os, re, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
MAP = os.path.join(HERE, 'names_s2.tsv')
sys.path.insert(0, os.path.join(ROOT, 'tools', 'native'))
import readability_gate as R  # noqa: E402

GLOBAL_KINDS = {'record-type', 'state-type', 'state-macro', 'state-object', 'test-macro', 'model-type', 'model-root', 'member', 'identifier'}
# kinds whose new name must not be visible at all in a unit that sees the old one (types, macros, globals); a member or a parameter
# name only must not be a macro there (a struct member, a local or a parameter of the same name is in another name space)
STRICT_KINDS = {'record-type', 'state-type', 'state-macro', 'state-object', 'test-macro', 'model-type', 'model-root'}
STATE_TABLES = ['tools/refactor/data/field_table.tsv', 'tools/refactor/data/state_macros.tsv', 'tools/refactor/gen_state_h.py',
                'tools/native/dc_headers.tsv']
RECORD_TABLE = 'tools/refactor/data/record_table.tsv'
RECORDS_H = 'game/runtime/records.h'
TYPES_H = 'game/native/types.h'
LAYOUT_C = 'game/native/native_layout.c'
MODEL_TABLES = ['tools/native/native_layout.tsv', 'tools/native/native_raw.tsv', 'tools/native/prune_used.tsv']
# the tables the model is generated from and that record its names (gen_native.py reads heap_types.spec and names/rename.tsv; extra.tsv
# is where the size-named heap types came from; applied.tsv lists the names the model has): model-type / model-root / member rows
NAME_TABLES = ['tools/native/heap_types.spec', 'tools/native/names/extra.tsv', 'tools/native/names/rename.tsv', 'tools/native/names/applied.tsv']
NAME_COLS = {'tools/native/names/extra.tsv': 1, 'tools/native/names/rename.tsv': 2, 'tools/native/names/applied.tsv': 2}
MODEL_KINDS = {'model-type', 'model-root', 'member'}
HEAP_SPEC = 'tools/native/heap_types.spec'
CFLAGS = ['-O2', '-std=c11', '-ffp-contract=off', '-w']


def load_map():
    rows = []
    for l in open(MAP):
        if l.startswith('#') or l.startswith('old\t') or not l.strip():
            continue
        old, new, kind, ev = l.rstrip('\n').split('\t')[:4]
        rows.append((old, new, kind, ev))
    return rows


def c_files():
    out = []
    for top in ('game', 'tools'):
        for dp, dn, fn in os.walk(os.path.join(ROOT, top)):
            dn[:] = [d for d in dn if not d.startswith('.')]
            for f in fn:
                if f.endswith(('.c', '.h', '.inc')):
                    out.append(os.path.relpath(os.path.join(dp, f), ROOT))
    return sorted(out)


def read(rel):
    with open(os.path.join(ROOT, rel), errors='surrogateescape') as f:
        return f.read()


def write(rel, txt):
    with open(os.path.join(ROOT, rel), 'w', errors='surrogateescape') as f:
        f.write(txt)


def word_rx(names):
    names = sorted(names, key=len, reverse=True)
    return re.compile(r'(?<![A-Za-z0-9_])(' + '|'.join(re.escape(n) for n in names) + r')(?![A-Za-z0-9_])')


def touched_files(base):
    refs = subprocess.run(['git', '-C', ROOT, 'for-each-ref', '--format=%(refname:short)', 'refs/heads/native/'],
                          capture_output=True, text=True, check=True).stdout.split()
    br = sorted(r for r in refs if r.startswith('native/A2-') or r.startswith('native/S2-convert-'))
    out = set()
    for b in br:
        out |= set(subprocess.run(['git', '-C', ROOT, 'diff', '--name-only', base + '...' + b],
                                  capture_output=True, text=True, check=True).stdout.split())
    return out, br


def records_blocks(txt):
    """{record type key: (start, end) character span of its block in records.h}"""
    spans = {}
    for m in re.finditer(r'^/\* (\S+) \*/\n', txt, re.M):
        e = txt.find('\n\n', m.end())
        spans[m.group(1)] = (m.start(), e if e >= 0 else len(txt))
    return spans


def struct_block(txt, struct):
    m = re.search(r'^struct %s \{\n(.*?)^\};' % re.escape(struct), txt, re.M | re.S)
    return (m.start(1), m.end(1)) if m else None


def model_members(txt):
    """member name -> set of structs of types.h that have it"""
    by = collections.defaultdict(set)
    for m in re.finditer(r'^struct (\w+) \{\n(.*?)^\};', txt, re.M | re.S):
        for mm in re.finditer(r'\b([A-Za-z_]\w*)\s*(?:\[[^\]]*\])*\s*;', m.group(2)):
            by[mm.group(1)].add(m.group(1))
    return by


INC = ['game', 'game/core', 'game/runtime', 'game/native', 'game/runtime/shims', 'game/runtime/test', 'game/render']
# units that include state.h / records.h by name but are built with the merge base's copies (core_tests.sh puts them in the
# reference include directory, before game/runtime): the tree's names never reach them
FOREIGN_UNITS = {'tools/native/platform_ref.c'}
class Domains:
    """identifiers visible to the translation units that see a file (cc -E -dD of each unit, cached)"""
    def __init__(self, texts):
        self.texts = texts
        self.cache = {}
        self.macro_cache = {}
        self.units = {}
        self.cfiles = [f for f in texts if f.endswith('.c')]

    def units_of(self, f):
        if f not in self.units:
            if f.endswith('.c'):
                self.units[f] = [f]
            else:
                rx = re.compile(r'#\s*include\s*"(?:[^"]*/)?%s"' % re.escape(os.path.basename(f)))
                self.units[f] = [c for c in self.cfiles if c not in FOREIGN_UNITS and rx.search(self.texts[c])] or [f]
        return self.units[f]

    def pre(self, u):
        if u not in self.cache:
            src = os.path.join(ROOT, u)
            args = ['cc', '-E', '-dD', '-std=gnu11', '-w'] + ['-I' + os.path.join(ROOT, p) for p in INC] + ['-I' + os.path.dirname(src)]
            if u.endswith('.h'):
                args += ['-x', 'c']
            r = subprocess.run(args + [src], capture_output=True, text=True, errors='surrogateescape')
            t = r.stdout if r.returncode == 0 else self.texts.get(u, '')    # preprocessed: comments are gone, #defines kept (-dD)
            self.cache[u] = set(re.findall(r'[A-Za-z_]\w*', t))
            self.macro_cache[u] = set(re.findall(r'^\s*#\s*define\s+([A-Za-z_]\w*)', t, re.M))
        return self.cache[u]

    def macros(self, f):
        s = set()
        for u in self.units_of(f):
            self.pre(u)
            s |= self.macro_cache[u]
        return s

    def idents(self, f):
        s = set()
        for u in self.units_of(f):
            s |= self.pre(u)
        return s

    def why(self, f):
        return 'units ' + ', '.join(self.units_of(f)[:3])


class Plan:
    def __init__(self):
        self.new = {}          # rel -> new text
        self.changed = collections.Counter()
        self.pending_skipped = collections.defaultdict(set)   # rel -> old names it still holds

    def text(self, rel):
        return self.new[rel] if rel in self.new else read(rel)

    def put(self, rel, txt, n):
        if n:
            self.new[rel] = txt
            self.changed[rel] += n


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--check', action='store_true')
    ap.add_argument('--skip-touched')
    ap.add_argument('--skip', action='append', default=[])
    ap.add_argument('--verify')
    ap.add_argument('--list', action='store_true')
    a = ap.parse_args()
    rows = load_map()
    skip = set(a.skip)
    if a.skip_touched:
        t, br = touched_files(a.skip_touched)
        skip |= t
        print('skip-touched %s: %d branches, %d files modified by them' % (a.skip_touched, len(br), len(t)))

    # ---- map checks
    errs = []
    scope_new = collections.defaultdict(list)
    for old, new, kind, ev in rows:
        if R.NAME_RX.fullmatch(new) or not re.fullmatch(r'[A-Za-z_]\w*', new):
            errs.append('new name %r (for %s) is a placeholder or no identifier' % (new, old))
        sc = old.split('.')[0] if kind in ('record-field', 'model-field', 'member', 'state-field') else 'global'
        scope_new[(sc, new)].append(old)
    for (sc, new), olds in scope_new.items():
        if len(olds) > 1:
            errs.append('%s: %s all map to %s' % (sc, ', '.join(olds), new))

    files = c_files()
    texts = {f: read(f) for f in files}
    glob, strict = global_names(rows)
    model_toks = set(global_names([r for r in rows if r[2] in MODEL_KINDS])[0])
    rec_struct = record_struct_names(rows)
    # a new name that is another row's old name would be renamed again by the next run (not idempotent)
    for o, n in glob.items():
        if n in glob:
            errs.append('chain: %s -> %s, and %s is itself renamed (to %s)' % (o, n, n, glob[n]))
    # collision domain of a name: the translation units that can see it (every .c that has it, or includes a header that has it,
    # preprocessed with its #defines kept; a header no .c includes on its own), so a state.h view type may share its name with the
    # native type of the same object (they never meet in one unit) but not with anything a unit including state.h sees
    holders = collections.defaultdict(set)
    grx0 = word_rx(list(glob) + [n for n in glob.values()]) if glob else None
    tables = [f for f in [RECORD_TABLE] + STATE_TABLES + MODEL_TABLES + NAME_TABLES if os.path.exists(os.path.join(ROOT, f))]
    for f, t in list(texts.items()) + [(f, read(f)) for f in tables]:
        if grx0 is not None:
            for m in set(grx0.findall(t)):
                holders[m].add(f)
    dom = Domains(texts)
    for old, new in glob.items():
        if not holders.get(old):
            continue                                   # already applied (or nothing uses it)
        for f in sorted(x for x in holders[old] if x in texts):
            ids = dom.idents(f) if old in strict else dom.macros(f)
            if new in ids:
                errs.append('collision: %s -> %s, but %s is already %s in a unit that sees %s (%s)'
                            % (old, new, new, 'visible' if old in strict else 'a macro', f, dom.why(f)))
                break
    rtxt = texts.get(RECORDS_H, '')
    spans = records_blocks(rtxt)
    ttxt = texts.get(TYPES_H, '')
    members = model_members(ttxt)
    for old, new, kind, ev in rows:
        ty, _, mem = old.partition('.')
        if kind == 'record-field':
            sp = record_block(rtxt, ty, rec_struct)
            if not sp:
                errs.append('record-field %s: no records.h block for %s' % (old, ty)); continue
            blk = rtxt[sp[0]:sp[1]]
            if re.search(r'\b%s\b' % re.escape(mem), blk) and re.search(r'\b%s\b' % re.escape(new), blk):
                errs.append('collision: %s -> %s, but the block already has %s' % (old, new, new))
        elif kind == 'model-field':
            if ty in members.get(mem, ()) and ty in members.get(new, ()):
                errs.append('collision: %s -> %s, but %s already has %s' % (old, new, ty, new))
    # a member renamed as a token: every struct of types.h that has the member must have a row, all with the same new name, and
    # none may have the new name already
    by_tok = collections.defaultdict(dict)
    for old, new, kind, ev in rows:
        if kind == 'member':
            ty, _, mem = old.partition('.')
            by_tok[mem][ty] = new
    for mem, d in by_tok.items():
        if len(set(d.values())) > 1:
            errs.append('member %s: different new names %s' % (mem, d))
        held = members.get(mem, set())
        if held and held - set(d):
            errs.append('member %s: also a member of %s, which has no row' % (mem, sorted(held - set(d))))
        new = next(iter(d.values()))
        clash = set(d) & members.get(new, set())
        if clash and held:
            errs.append('collision: member %s -> %s, but %s already has %s' % (mem, new, sorted(clash), new))
    sf_errs = state_field_check(texts.get(STATE_H, ''), rows)
    errs += sf_errs
    if errs:
        for e in errs:
            print('ERROR', e)
        return 2

    # ---- plan. A name is renamed in every file that holds it or in none: a name held by a skipped file waits for the merge run, so
    # the tree always builds (state.h renamed while a skipped .c still uses the old name would not).
    P = Plan()
    held_skip = {n for n in glob if holders.get(n, set()) & skip}
    for n in sorted(held_skip):
        P.pending_skipped['(name) ' + n].update(sorted(holders[n] & skip))
    glob = {o: n for o, n in glob.items() if o not in held_skip}
    if any(f in skip for f in (RECORDS_H,)):
        rows = [r for r in rows if r[2] != 'record-field']
    grx = word_rx(glob) if glob else None
    for f in files:
        if f == RECORDS_H:
            continue                                   # below (fields first, then the global names)
        t = texts[f]
        if grx is None or not grx.search(t):
            continue
        if f in skip:
            P.pending_skipped[f] |= set(grx.findall(t)); continue
        nt, n = grx.subn(lambda m: glob[m.group(1)], t)
        P.put(f, nt, n)
    # state.h: the state-field rows inside their typedef, and the offset comments of the members
    if STATE_H in texts:
        st = P.text(STATE_H)
        st, k1 = apply_state_fields(st, rows)
        st, k2 = state_comments(st)
        if STATE_H in skip:
            if k1 + k2:
                P.pending_skipped[STATE_H].add('%d state fields / comments' % (k1 + k2))
        elif k1 + k2:
            P.new[STATE_H] = st
            P.changed[STATE_H] += k1 + k2
    # records.h: fields inside their block, then the global names
    if RECORDS_H in texts:
        t = rtxt
        nfields = 0
        for old, new, kind, ev in rows:
            if kind != 'record-field':
                continue
            ty, _, mem = old.partition('.')
            sp = record_block(t, ty, rec_struct)
            if not sp:
                continue
            s, e = sp
            blk, n = re.subn(r'(?<![A-Za-z0-9_])%s(?![A-Za-z0-9_])' % re.escape(mem), new, t[s:e])
            t = t[:s] + blk + t[e:]
            nfields += n
        n = 0
        if grx is not None:
            t, n = grx.subn(lambda m: glob[m.group(1)], t)
        t, k = drop_key_comments(t)
        n += k
        if RECORDS_H in skip:
            if nfields or n:
                P.pending_skipped[RECORDS_H].add('%d names' % (nfields + n))
        else:
            P.put(RECORDS_H, t, nfields + n)
    # tables
    tabs = tables
    fieldmap = {(o.split('.')[0], o.split('.')[1]): n for o, n, k, e in rows if k == 'record-field'}
    for f in tabs:
        if not os.path.exists(os.path.join(ROOT, f)):
            continue
        t = read(f)
        n = 0
        if f == RECORD_TABLE and fieldmap:
            out = []
            for l in t.split('\n'):
                c = l.split('\t')
                if len(c) > 2 and (c[0], c[2]) in fieldmap:
                    c[2] = fieldmap[(c[0], c[2])]; n += 1
                out.append('\t'.join(c))
            t = '\n'.join(out)
        if f in MODEL_TABLES + NAME_TABLES:
            # the model's tables carry only the model's names: model-type / model-root / member rows; in the naming tables only the
            # column of the name the model has now (the old-name column is the key gen_native.py matches the state map with)
            col = NAME_COLS.get(f)
            mg = {o: v for o, v in glob.items() if o in model_toks}
            mrx = word_rx(mg) if mg else None
            if mrx is not None:
                if col is None:
                    t, k = mrx.subn(lambda m: mg[m.group(1)], t)
                    n += k
                else:
                    out = []
                    for l in t.split('\n'):
                        c = l.split('\t')
                        if not l.startswith('#') and len(c) > col:
                            c[col], k = mrx.subn(lambda m: mg[m.group(1)], c[col])
                            n += k
                        out.append('\t'.join(c))
                    t = '\n'.join(out)
        elif grx is not None:
            t, k = grx.subn(lambda m: glob[m.group(1)], t)
            n += k
        if f in skip:
            if n:
                P.pending_skipped[f].add('%d names' % n)
        else:
            P.put(f, t, n)
    # model fields
    for old, new, kind, ev in rows:
        if kind != 'model-field':
            continue
        ty, _, mem = old.partition('.')
        edits = {}
        t = P.text(TYPES_H)
        sp = struct_block(t, ty)
        if sp:
            blk, k = re.subn(r'(?<![A-Za-z0-9_])%s(?![A-Za-z0-9_])' % re.escape(mem), new, t[sp[0]:sp[1]])
            if k:
                edits[TYPES_H] = (t[:sp[0]] + blk + t[sp[1]:], k)
        t = P.text(LAYOUT_C)
        t2, k1 = re.subn(r'offsetof\(%s, %s\)' % (re.escape(ty), re.escape(mem)), 'offsetof(%s, %s)' % (ty, new), t)
        t2, k2 = re.subn(r'"%s\.%s"' % (re.escape(ty), re.escape(mem)), '"%s.%s"' % (ty, new), t2)
        t2, k3 = re.subn(r'(offsetof\(%s, %s\), [^\n]*?)"%s"' % (re.escape(ty), re.escape(new), re.escape(mem)), r'\1"%s"' % new, t2)
        if k1 + k2 + k3:
            edits[LAYOUT_C] = (t2, k1 + k2 + k3)
        for f in MODEL_TABLES:
            if not os.path.exists(os.path.join(ROOT, f)):
                continue
            t = P.text(f)
            t2, k = re.subn(r'^((?:member|field)\t%s\t)%s(\t|$)' % (re.escape(ty), re.escape(mem)), r'\g<1>%s\2' % new, t, flags=re.M)
            if k:
                edits[f] = (t2, k)
        if os.path.exists(os.path.join(ROOT, HEAP_SPEC)):
            t = P.text(HEAP_SPEC)
            m = re.search(r'^struct %s\b[^\n]*\n(.*?)(?=^struct |\Z)' % re.escape(ty), t, re.M | re.S)
            if m:
                blk, k = re.subn(r'(?<![A-Za-z0-9_])%s(?![A-Za-z0-9_])' % re.escape(mem), new, m.group(1))
                if k:
                    edits[HEAP_SPEC] = (t[:m.start(1)] + blk + t[m.end(1):], k)
        if members.get(mem, set()) <= {ty}:
            acc = re.compile(r'(\.|->)%s(?![A-Za-z0-9_])' % re.escape(mem))
            for f in files:
                if not f.startswith('game/') or f in (TYPES_H, LAYOUT_C):
                    continue
                t = P.text(f)
                t2, k = acc.subn(lambda m: m.group(1) + new, t)
                if k:
                    edits[f] = (t2, k)
        else:
            print('note: %s is also a member of %s; its uses in code are not renamed' % (mem, sorted(members[mem] - {ty})))
        if any(f in skip for f in edits):              # all of the row's files or none
            for f in edits:
                P.pending_skipped[f].add(old)
            continue
        for f, (t2, k) in edits.items():
            P.put(f, t2, k)

    total = sum(P.changed.values())
    for f in sorted(P.changed):
        print('%6d  %s' % (P.changed[f], f))
    print('files changed: %d, replacements: %d' % (len(P.changed), total))
    if P.pending_skipped:
        print('left for the merge run (files other lanes modified, or --skip):')
        for f in sorted(P.pending_skipped):
            print('   %s: %s' % (f, ', '.join(sorted(P.pending_skipped[f]))[:200]))
    if a.check:
        return 1 if total else 0
    before = {}
    if a.verify:
        before = verify_build(a.verify, 'before', P.changed)
    for f, t in P.new.items():
        write(f, t)
    if a.verify:
        after = verify_build(a.verify, 'after', P.changed)
        bad = 0
        for k in sorted(before):
            b, c = before[k], after.get(k)
            if isinstance(b, str) or isinstance(c, str):
                st = 'NOT COMPILED with the verify flags (before: %s; after: %s)' % (b if isinstance(b, str) else 'ok', c if isinstance(c, str) else 'ok')
                if isinstance(c, str) and not isinstance(b, str):
                    st = 'BROKEN: ' + c; bad += 1
                elif isinstance(b, str) and isinstance(c, str) and b != c:
                    st += ' (the error changed)'; bad += 1
            elif b == c:
                st = 'identical'
            else:
                st = 'DIFFERENT'; bad += 1
            print('verify %-60s %s' % (k, st))
        if bad:
            return 3
    return 0


def rename_text(txt, records_h=False, state_h=False):
    """the generators' hook (gen_records_h.py, gen_state_h.py): the text they would write, with the names of names_s2.tsv; for records.h
    also the record-field rows inside their blocks and the placeholder key comments dropped; for state.h the state-field rows and the
    offset comments rewritten"""
    rows = load_map()
    glob, strict = global_names(rows)
    if records_h:
        rec_struct = record_struct_names(rows)
        for old, new, kind, ev in rows:
            if kind == 'record-field':
                ty, _, mem = old.partition('.')
                sp = record_block(txt, ty, rec_struct)
                if sp:
                    blk = re.sub(r'(?<![A-Za-z0-9_])%s(?![A-Za-z0-9_])' % re.escape(mem), new, txt[sp[0]:sp[1]])
                    txt = txt[:sp[0]] + blk + txt[sp[1]:]
    txt = word_rx(glob).sub(lambda m: glob[m.group(1)], txt) if glob else txt
    if records_h:
        txt = drop_key_comments(txt)[0]
    if state_h:
        txt = apply_state_fields(txt, rows)[0]
        txt = state_comments(txt)[0]
    return txt


STATE_H = 'game/runtime/state.h'


def global_names(rows):
    """{old token: new} of the kinds renamed as whole tokens, and the set of tokens checked strictly (see STRICT_KINDS)"""
    glob, strict = {}, set()
    for old, new, kind, ev in rows:
        if kind not in GLOBAL_KINDS:
            continue
        tok = old.split('.', 1)[1] if kind == 'member' else old
        glob[tok] = new
        extra = []
        if kind == 'record-type':
            extra = [(tok + '_s', new + '_s')]
        if kind == 'model-type':
            extra = [('NAT_SID_' + tok, 'NAT_SID_' + new)]
        for o, n in extra:
            glob[o] = n
        if kind in STRICT_KINDS:
            strict |= {tok} | {o for o, _ in extra}
    return glob, strict


def sname(key):
    return re.sub(r'[^A-Za-z0-9_]', lambda m: 'x' if m.group() == '*' else '_', key)


def record_struct_names(rows):
    """{record type key: [struct name before, struct name after]} for the record-field rows"""
    ren = {o: n for o, n, k, e in rows if k == 'record-type'}
    out = {}
    for o, n, k, e in rows:
        if k == 'record-field':
            key = o.split('.', 1)[0]
            old = 'rec_' + sname(key)
            out[key] = [old, ren.get(old, old)]
    return out


def record_block(txt, key, rec_struct):
    """the span of the records.h block of record type key: from its `/* key */` comment, or (once that is dropped) from its typedef
    line, to the next blank line"""
    sp = records_blocks(txt).get(key)
    if sp:
        return sp
    for name in rec_struct.get(key, ['rec_' + sname(key)]):
        m = re.search(r'^typedef struct __attribute__\(\(packed\)\) %s_s \{\n' % re.escape(name), txt, re.M)
        if m:
            e = txt.find('\n\n', m.end())
            return (m.start(), e if e >= 0 else len(txt))
    return None


def drop_key_comments(txt):
    """drop the `/* <record type key> */` line above a records.h struct when the key is a placeholder (unk_80042638, heap_..._1088,
    rec2+284): the struct carries the real name, names_s2.tsv the key"""
    n = [0]

    def f(m):
        if R.line_names(m.group(1)):
            n[0] += 1
            return ''
        return m.group(0)
    txt = re.sub(r'^/\* (\S+) \*/\n(?=typedef struct __attribute__\(\(packed\)\) rec_)', f, txt, flags=re.M)
    return txt, n[0]


def state_block(txt, ty):
    """the span of the state.h typedef `ty` with its asserts and macros (to the next blank line)"""
    i = txt.find('\n} %s;\n' % ty)
    if i < 0:
        return None
    s = txt.rfind('typedef struct {', 0, i)
    e = txt.find('\n\n', i)
    return (s, e if e >= 0 else len(txt))


def state_field_check(txt, rows):
    errs = []
    for old, new, kind, ev in rows:
        if kind != 'state-field':
            continue
        ty, _, mem = old.partition('.')
        sp = state_block(txt, ty)
        if not sp:
            errs.append('state-field %s: no state.h typedef %s' % (old, ty)); continue
        blk = txt[sp[0]:sp[1]]
        if re.search(r'\b%s\b' % re.escape(mem), blk) and re.search(r'\b%s\b' % re.escape(new), blk):
            errs.append('collision: %s -> %s, but %s already has %s' % (old, new, ty, new))
    return errs


def apply_state_fields(txt, rows):
    n = 0
    for old, new, kind, ev in rows:
        if kind != 'state-field':
            continue
        ty, _, mem = old.partition('.')
        sp = state_block(txt, ty)
        if sp:
            blk, k = re.subn(r'(?<![A-Za-z0-9_])%s(?![A-Za-z0-9_])' % re.escape(mem), new, txt[sp[0]:sp[1]])
            txt = txt[:sp[0]] + blk + txt[sp[1]:]
            n += k
    return txt, n


_STATE_DESC = {}


def state_descriptions():
    """{address: description} from the quoted notes of tools/refactor/state_map.tsv (evidence column), where the note says what the
    field is and carries no address or offset"""
    if not _STATE_DESC:
        for l in open(os.path.join(HERE, 'state_map.tsv'), errors='replace'):
            if l.startswith('#') or l.startswith('addr\t'):
                continue
            c = l.rstrip('\n').split('\t')
            if len(c) < 10:
                continue
            a = c[0].split('+')
            try:
                addr = int(a[0], 16) + (int(a[1], 16) if len(a) > 1 else 0)
            except ValueError:
                continue
            m = re.search(r'"([^"]+)"', c[9])
            if not m:
                continue
            d = m.group(1).strip()
            if re.search(r'0x|\+0|\b8[0-9A-Fa-f]{7}\b', d) or R.line_names(d) or len(d.split()) < 2 or '*/' in d:
                continue
            _STATE_DESC.setdefault(addr, d)
    return _STATE_DESC


def state_comments(txt):
    """the `/* +0x.. */` comment of each state.h struct member: the state map's note on the field where it has one, otherwise dropped
    (the offset is what the _Static_assert below the struct already states)"""
    desc = state_descriptions()
    n = 0
    out = []
    lines = txt.split('\n')
    # the base address of each typedef: the _base or view macro after it
    base_at = {}
    cur = []
    for i, l in enumerate(lines):
        if l.startswith('typedef struct {'):
            cur.append(i)
        m = re.match(r'#define (\w+?)(_base)? (?:\(\*\(\w+ \*\))?(0x[0-9A-F]{8})u\)?$', l)
        if m and cur:
            for j in cur:
                base_at[j] = int(m.group(3), 16)
            cur = []
        elif l == '' and cur:
            cur = []
    base = None
    for i, l in enumerate(lines):
        if i in base_at:
            base = base_at[i]
        m = re.match(r'^(\s+.*?;)  /\* \+0x([0-9A-F]+) \*/$', l)
        if m:
            n += 1
            d = desc.get(base + int(m.group(2), 16)) if base is not None else None
            l = '%s  /* %s */' % (m.group(1), d) if d else m.group(1)
        out.append(l)
    return '\n'.join(out), n


def includers(changed):
    """the .c files to compile for the changed files: changed .c files, and for a changed header every .c of game/ and tools/ that
    includes it by name; a header nobody includes gets its own one-line translation unit"""
    units = set(f for f in changed if f.endswith('.c'))
    alone = []
    cfiles = [f for f in c_files() if f.endswith('.c')]
    for h in (f for f in changed if f.endswith('.h')):
        base = os.path.basename(h)
        rx = re.compile(r'#\s*include\s*"(?:[^"]*/)?%s"' % re.escape(base))
        hit = [c for c in cfiles if c not in FOREIGN_UNITS and rx.search(read(c))]
        units |= set(hit)
        if not hit:
            alone.append(h)
    return sorted(units), alone


def verify_build(d, tag, changed):
    """compile the units into d/tag; -> {unit: object bytes or 'compile error: ...'}"""
    units, alone = includers(changed)
    out = {}
    od = os.path.join(d, tag)
    shutil.rmtree(od, ignore_errors=True)
    os.makedirs(od)
    inc = ['-I' + os.path.join(ROOT, p) for p in INC]
    for u in units + ['<alone>' + h for h in alone]:
        if u.startswith('<alone>'):
            h = u[7:]
            src = os.path.join(od, os.path.basename(h) + '.tu.c')
            open(src, 'w').write('#include "%s"\n' % os.path.join(ROOT, h))
        else:
            src = os.path.join(ROOT, u)
        obj = os.path.join(od, u.replace('/', '__').replace('<alone>', 'alone_') + '.o')
        r = subprocess.run(['cc'] + CFLAGS + inc + ['-I' + os.path.dirname(src), '-c', src, '-o', obj], capture_output=True, text=True)
        out[u] = open(obj, 'rb').read() if r.returncode == 0 else 'compile error: ' + r.stderr.strip().split('\n')[0][:200]
    return out


if __name__ == '__main__':
    sys.exit(main())
