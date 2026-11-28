#!/usr/bin/env python3
"""readability_gate.py ROOT [--list N] -- the readability gate, measured over EVERY .c and .h file under ROOT/game
(all directories, tests and the generated game/native files included, no sampling).

  1 names    placeholder identifiers in code and in comment text (string literals removed; a ` * ROM:` origin line is not read):
               unk_*, arr_<address>, heap_<address>_*, rec<digits>[_t], any name with an N64 address in it,
               names ending in an upper-case hex suffix of 3 to 8 digits (in_game_7C8, handle_48 is covered by 4),
               an offset glued on without an underscore (command00, activeFC0: placeholder_names.glued_suffix),
               model types and globals named by size or serial number (HeapRecord12864, queue_record_6: placeholder_names.SIZED_RX),
             and, from game/native/native_layout.c, every struct member whose name ends in its own N64 offset in hex (either case).
             `_pad_<offset>` members (bytes no code touches) are the one allowed form and are not counted.
  2 bridge   transition glue: pp_thunk_*, pp_info_*, PPArg, PPRet, n64_ptr*, pp_ld_* / pp_st_* (game state accessors by address)
  3 comments comment text that describes raw offsets or ROM addresses instead of fields: `+0x..`, `0x8........`, `offset 0x..`;
             a ` * ROM: 0x........ (N bytes)` origin line (one per function) is allowed and not counted
  4 goto     goto statements (every one is listed by --list; whether a loop or an if expresses it is a reading, not a count)

Prints the counts per class (prod / test / generated / other, by the same file classes as end_state_audit.py) and, with
--list N, the N files with most hits per criterion."""
import os, re, sys, collections

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import end_state_audit as A
import placeholder_names as P

NAME_RX = re.compile(r'\b(unk_\w+|arr_8[0-9A-Fa-f]{7}\w*|heap_8[0-9A-Fa-f]{7}\w*|rec\d+(?:_t)?|\w*(?<![0-9A-Za-z])8[0-9A-F]{7}\w*|[A-Za-z]\w*_[0-9A-F]{3,8})\b')
NAME_ADDR_RX = re.compile(r'(?:^|_)8[0-9A-F]{7}(?:_|$)')
BRIDGE_RX = re.compile(r'\b(pp_thunk_\w+|pp_info_\w+|PPArg|PPRet|n64_ptr\w*|pp_ld_\w+|pp_st_\w+)\b')
COMMENT_RX = re.compile(r'\+0x[0-9A-Fa-f]+|\b0x8[0-9A-Fa-f]{7}\b|\boffsets? 0x[0-9A-Fa-f]+', re.I)
ROM_LINE_RX = re.compile(r'^\s*(/\*+|\*|//)?\s*ROM:\s*0x8[0-9A-Fa-f]{7}')
GOTO_RX = re.compile(r'\bgoto\s+\w+')
STRIP_RX = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'')
LAYOUT_RX = re.compile(r'^\s*\{ (\d+), offsetof\((\w+), (\w+)\), [^"]*"(\w+)", \d+ \},', re.M)


def split_code_comments(text):
    """(code lines, comment lines): a line-oriented split with block comments carried across lines; strings are blanked in code"""
    code, com = [], []
    inblock = False
    for line in text.split('\n'):
        c, k, i = '', '', 0
        while i < len(line):
            if inblock:
                j = line.find('*/', i)
                if j < 0:
                    k += line[i:]; i = len(line)
                else:
                    k += line[i:j]; i = j + 2; inblock = False
            elif line.startswith('/*', i):
                inblock = True; i += 2
            elif line.startswith('//', i):
                k += line[i + 2:]; i = len(line)
            else:
                c += line[i]; i += 1
        code.append(STRIP_RX.sub('""', c)); com.append(k)
    return code, com


def layout_offset_names(path):
    """members whose name ends in their own N64 offset in hex (the placeholder_names.py 'offset' class, either case)"""
    hits = []
    try:
        t = open(path, errors='replace').read()
    except OSError:
        return hits
    for off, ty, mem, nm in LAYOUT_RX.findall(t):
        if nm.startswith('_pad_'):
            continue
        base, _, sfx = nm.rpartition('_')
        if base and len(sfx) > 1 and re.fullmatch(r'[0-9A-Fa-f]+', sfx) and int(sfx, 16) == int(off):
            hits.append((ty, nm, int(off)))
    return hits


IDENT_RX = re.compile(r'\b[A-Za-z_]\w*\b')


def line_names(ln):
    """the placeholder names of one line of code or comment text: NAME_RX, and the glued / sized forms of placeholder_names.py"""
    out, spans = [], set()
    for m in NAME_RX.finditer(ln):
        n = m.group(0)
        if '_pad_' in n or re.fullmatch(r'0?x?[0-9]+[uUlL]*|0x8[0-9A-F]{7}|8[0-9A-F]{7}', n):
            continue                                    # padding, or a number
        out.append(n); spans.add(m.start())
    for m in IDENT_RX.finditer(ln):
        if m.start() not in spans and P.extra_placeholder(m.group(0)):
            out.append(m.group(0))
    return out


def name_form(n):
    return P.extra_placeholder(n) or 'classic'


MEMBER_RX = re.compile(r'\b([A-Za-z_]\w*)(?:\[[^\]]*\])?\s*;')
TYPE_TAG = {'f32', 'u32', 's32', 'u16', 's16', 'u8', 's8', 'f64'}


def types_h_offset_members(path):
    """members of the generated structs whose name ends in a hex suffix of 2 to 4 digits (an optional trailing underscore) that has a
    digit and a letter or 3 digits: the shape of an offset (dt_634_, alpha_3c, pl_3a0). The suffix is not checked against the offset (the
    struct body has none): a type tag (_f32), a matrix cell (UV_00: two digits only) or an index below 100 is not a hit."""
    hits = []
    cur = None
    try:
        lines = open(path, errors='replace').read().split('\n')
    except OSError:
        return hits
    for ln in lines:
        m = re.match(r'struct (\w+) \{', ln)
        if m:
            cur = m.group(1); continue
        if ln.startswith('};'):
            cur = None; continue
        if not cur:
            continue
        for nm in MEMBER_RX.findall(ln):
            if nm.startswith('_pad_'):
                continue
            mm = re.fullmatch(r'(\w*?[A-Za-z0-9])_([0-9A-Fa-f]{2,4})_?', nm)
            if not mm or mm.group(2).lower() in TYPE_TAG or not re.search(r'\d', mm.group(2)):
                continue
            if re.search('[a-fA-F]', mm.group(2)) or len(mm.group(2)) >= 3:
                hits.append((cur, nm))
    return hits


def main():
    args = sys.argv[1:]
    root = args[0]
    nlist = int(args[args.index('--list') + 1]) if '--list' in args else 0
    A.init(root)
    G = os.path.join(root, 'game')
    crit = ['names', 'bridge', 'comments', 'goto']
    byk = collections.defaultdict(collections.Counter)
    byf = collections.defaultdict(collections.Counter)
    tokens = {c: collections.Counter() for c in crit}
    forms = collections.defaultdict(collections.Counter)
    nfiles = 0
    for dp, dn, fn in os.walk(G):
        for f in fn:
            if not f.endswith(('.c', '.h')):
                continue
            nfiles += 1
            p = os.path.join(dp, f); rel = os.path.relpath(p, root)
            k = 'generated' if rel in A.GENERATED else A.klass(rel)
            code, com = split_code_comments(open(p, errors='replace').read())
            for ln in code:
                for n in line_names(ln):
                    byk[k]['names'] += 1; byf['names'][rel] += 1; tokens['names'][n] += 1; forms[k][name_form(n)] += 1
                for m in BRIDGE_RX.finditer(ln):
                    byk[k]['bridge'] += 1; byf['bridge'][rel] += 1; tokens['bridge'][m.group(0)] += 1
                for m in GOTO_RX.finditer(ln):
                    byk[k]['goto'] += 1; byf['goto'][rel] += 1
            for ln in com:
                if ROM_LINE_RX.match(ln) or ROM_LINE_RX.match('* ' + ln.strip()):
                    continue
                for n in line_names(ln):
                    byk[k]['names'] += 1; byf['names'][rel] += 1; tokens['names'][n] += 1; forms[k]['comment'] += 1
                n = len(COMMENT_RX.findall(ln))
                if n:
                    byk[k]['comments'] += n; byf['comments'][rel] += n
    lay = layout_offset_names(os.path.join(G, 'native', 'native_layout.c'))
    th = types_h_offset_members(os.path.join(G, 'native', 'types.h'))
    seen = {(ty, nm) for ty, nm, _ in lay}
    th = [h for h in th if h not in seen]
    byk['generated']['names'] += len(lay) + len(th)
    byf['names']['game/native/native_layout.c (own-offset member names)'] += len(lay)
    byf['names']['game/native/types.h (hex-suffixed member names)'] += len(th)
    print('files scanned: %d' % nfiles)
    print('class'.ljust(12) + ''.join(c.rjust(10) for c in crit))
    tot = collections.Counter()
    for k in ['prod', 'header', 'runtime-other', 'other', 'generated', 'test']:
        print(k.ljust(12) + ''.join(str(byk[k][c]).rjust(10) for c in crit))
        for c in crit:
            tot[c] += byk[k][c]
    print('total'.ljust(12) + ''.join(str(tot[c]).rjust(10) for c in crit))
    nt = {c: sum(byk[k][c] for k in byk if k != 'test') for c in crit}
    print('non-test'.ljust(12) + ''.join(str(nt[c]).rjust(10) for c in crit))
    fl = ['classic', 'glued', 'sized', 'comment']
    print('\nnames by form'.ljust(13) + ''.join(f.rjust(10) for f in fl))
    for k in ['prod', 'header', 'runtime-other', 'other', 'generated', 'test']:
        print(k.ljust(12) + ''.join(str(forms[k][f]).rjust(10) for f in fl))
    if nlist:
        for c in crit:
            print('\n-- %s: top files' % c)
            for f, n in byf[c].most_common(nlist):
                print('%6d  %s' % (n, f))
            if tokens[c]:
                print('   top tokens: ' + ', '.join('%s %d' % t for t in tokens[c].most_common(12)))
        if lay or th:
            print('\n-- members named after their own offset / with a hex suffix:')
            for ty, nm, off in lay:
                print('   %s.%s (+0x%X)' % (ty, nm, off))
            for ty, nm in th:
                print('   %s.%s' % (ty, nm))


if __name__ == '__main__':
    main()
