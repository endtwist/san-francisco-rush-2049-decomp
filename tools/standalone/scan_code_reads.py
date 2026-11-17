#!/usr/bin/env python3
"""tools/standalone/scan_code_reads.py [--manifest M] [--json OUT] — static half of the
references/rom-and-resources.md check "no ported / hand C reads instruction bytes from the mirror".

Scans every C source the game links (game/**, the app bridge) for memory READS
whose address expression contains a constant inside a code range of the resources
manifest (kinds text / ucode: the bytes the resources folder does not ship). Reads =
the first argument of pp_ld_* / pp_p / gc_r* / gc_ptr / gc_read*, the source argument
of pp_copy. Address-valued constants that are only passed or stored (function pointers,
OSTask ucode fields, pp_call targets) are not reads and are not reported.

Ranges shared by the two overlays: [0x8038A400, 0x80393B34) is code in both; a constant
in [0x80393B34, 0x803AF978) is code of overlay A but data of overlay B, so it is reported
as 'ovl_a-text/ovl_b-data' with the file, to be judged by which image the code runs with.

The dynamic half is the code guard (RUSH_GUARD_CODE=1, game/core) in
tools/gate/no_rom.sh. Exit 0 iff no unexplained CODE read is found; the known, shipped
exceptions (data sections inside code: manifest kind data) are not code and pass.
"""
import json, os, re, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
SCAN = ['game', 'Rush2049-Mac/Sources/GameCoreBridge']
SKIP_DIR = re.compile(r'/(test|tests|fixtures|tools|harness|upstream|coverage)(/|$)')
READ_FN = re.compile(r'\b(pp_ld_[usf](?:8|16|32|64)|pp_p|pp_p_slow|gc_r(?:s?(?:8|16|32|64)|f32|f64)|gc_ptr|gc_read|gc_read_words|gc_read_f32s|pp_copy)\s*\(')
WRITE_DST = re.compile(r'\b(memcpy|memset|fread)\(\s*$')
CALL_TARGET = re.compile(r'\bpp_call\w*\(\s*(0x[0-9A-Fa-f]{8}|[0-9]{10})[uU]?')
LIT = re.compile(r'\b(0x[0-9A-Fa-f]{8}|[0-9]{10})[uUlL]*\b')


def code_ranges(manifest):
    rs = []
    for ln in open(manifest):
        if ln.startswith('#'):
            continue
        c = ln.rstrip('\n').split('\t')
        if len(c) >= 10 and c[3] in ('text', 'ucode'):
            lo = int(c[6], 16)
            rs.append((lo, lo + int(c[4], 16), c[7], c[3]))
    return rs


def args_of(src, i):
    """src[i] is just past '(' : returns (list of top-level argument strings, end index)"""
    depth, start, out = 1, i, []
    while i < len(src) and depth:
        ch = src[i]
        if ch in '([{':
            depth += 1
        elif ch in ')]}':
            depth -= 1
            if depth == 0:
                out.append(src[start:i])
                break
        elif ch == ',' and depth == 1:
            out.append(src[start:i])
            start = i + 1
        i += 1
    return out, i


def blank(m):
    return re.sub(r'[^\n]', ' ', m.group(0))          # keep newlines: line numbers stay right


def strip_comments(s):
    s = re.sub(r'/\*.*?\*/', blank, s, flags=re.S)
    s = re.sub(r'//[^\n]*', blank, s)
    return re.sub(r'"(\\.|[^"\\])*"', blank, s)


def classify(v, ranges):
    hits = [r for r in ranges if r[0] <= v < r[1]]
    if not hits:
        return None
    imgs = {h[2] for h in hits}
    if imgs == {'ovl_a'}:
        return 'ovl_a-text/ovl_b-data'
    return 'CODE(%s %s)' % ('/'.join(sorted(imgs)), hits[0][3])


def main(argv):
    man = os.path.join(ROOT, 'Rush2049-Mac/Resources/data/MANIFEST.txt')
    if '--manifest' in argv:
        man = argv[argv.index('--manifest') + 1]
    ranges = code_ranges(man)
    found = []
    nfiles = 0
    for top in SCAN:
        for dp, dn, fn in os.walk(os.path.join(ROOT, top)):
            if SKIP_DIR.search(dp.replace(ROOT, '')):
                continue
            for f in fn:
                if not f.endswith(('.c', '.h')) or f.startswith('test_'):
                    continue
                p = os.path.join(dp, f)
                nfiles += 1
                raw = open(p, errors='replace').read()
                s = strip_comments(raw)
                for m in READ_FN.finditer(s):
                    if m.group(1) in ('pp_p', 'gc_ptr') and WRITE_DST.search(s[max(0, m.start() - 12):m.start()]):
                        continue                       # memcpy / memset / fread destination: a write
                    args, end = args_of(s, m.end())
                    if not args:
                        continue
                    a = args[1] if m.group(1) == 'pp_copy' and len(args) > 1 else args[0]
                    a = CALL_TARGET.sub(' ', a)                # pp_call targets are addresses, not reads
                    for lm in LIT.finditer(a):
                        v = int(lm.group(1), 0) if lm.group(1).startswith('0x') else int(lm.group(1))
                        if not 0x80000000 <= v < 0x80800000:
                            continue
                        c = classify(v, ranges)
                        if c:
                            line = s.count('\n', 0, m.start()) + 1
                            found.append(dict(file=os.path.relpath(p, ROOT), line=line, addr='0x%08X' % v,
                                              call=m.group(1), cls=c, expr=re.sub(r'\s+', ' ', a.strip())[:120]))
    code = [x for x in found if x['cls'].startswith('CODE')]
    amb = [x for x in found if not x['cls'].startswith('CODE')]
    print('scan_code_reads: %d files, %d code ranges from %s' % (nfiles, len(ranges), os.path.relpath(man, ROOT)))
    for x in code + amb:
        print('%-26s %s:%d  %s(%s)  [%s]' % (x['cls'], x['file'], x['line'], x['call'], x['expr'], x['addr']))
    print('scan_code_reads: %d CODE reads, %d ovl_a-text/ovl_b-data constants to judge' % (len(code), len(amb)))
    if '--json' in argv:
        json.dump(found, open(argv[argv.index('--json') + 1], 'w'), indent=1)
    return 1 if code else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
