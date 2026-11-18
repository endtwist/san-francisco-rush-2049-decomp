#!/usr/bin/env python3
"""tools/native/audit_c_scan.py -- static scan for N64-address / memory-image dependence over lane S1-audit-c.

Slice: game/{physics,cars,ai,camera,render,track}/*.c and *.h (not test/, tools/, fixtures/, upstream/).
Produces candidate findings (file, function, line, detector, text) as JSON on stdout or --out, for the
review step (tools/native/audit_c_build.py), which turns the reviewed candidates into the audit tables.

Nothing here reads the ROM. The inputs are game/ source and the committed trace tables in tools/refactor/data.
"""
import argparse, glob, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
SLICE = ['physics', 'cars', 'ai', 'camera', 'render', 'track']

ACC_RE = re.compile(r'\b(pp_ld_(?:u8|s8|u16|s16|u32|s32|u64|s64|f32|f64)|pp_st_(?:u8|s8|u16|s16|u32|s32|u64|s64|f32|f64)|'
                    r'LDW|LDUW|LDH|LDUH|LDB|LDUB|LDF|STW|STH|STB|STF|RO_F32|RO_U32|RO_S32|RO_U16|RO_S16|RO_U8)\(')
ACC_INFO = {}
for t, w in (('u8', 1), ('s8', 1), ('u16', 2), ('s16', 2), ('u32', 4), ('s32', 4), ('u64', 8), ('s64', 8), ('f32', 4), ('f64', 8)):
    ACC_INFO['pp_ld_' + t] = (w, t[0] if t[0] != 'f' else 'f', 'R')
    ACC_INFO['pp_st_' + t] = (w, t[0] if t[0] != 'f' else 'f', 'W')
for n, t in (('LDW', 's32'), ('LDUW', 'u32'), ('LDH', 's16'), ('LDUH', 'u16'), ('LDB', 's8'), ('LDUB', 'u8'), ('LDF', 'f32'),
             ('RO_F32', 'f32'), ('RO_U32', 'u32'), ('RO_S32', 's32'), ('RO_U16', 'u16'), ('RO_S16', 's16'), ('RO_U8', 'u8')):
    ACC_INFO[n] = (ACC_INFO['pp_ld_' + t][0], ACC_INFO['pp_ld_' + t][1], 'R')
for n, t in (('STW', 's32'), ('STH', 's16'), ('STB', 's8'), ('STF', 'f32')):
    ACC_INFO[n] = (ACC_INFO['pp_st_' + t][0], ACC_INFO['pp_st_' + t][1], 'W')
REC_RE = re.compile(r'\b(LDR|STR|LDA|STA|LDR_IX|STR_IX)\(')
GLOB_RE = re.compile(r'\b(LD|ST|LDF|STF)\(')  # LD/ST of named state (LD, ST only; LDF/STF are accessor macros handled above)
LIT_ADDR = re.compile(r'\b0x8[0-9A-Fa-f]{7}u?\b')
LIT_DEC_ADDR = re.compile(r'\b(2[0-9]{9}|21[0-9]{8})u?\b')


def strip_comments(s):
    out = []
    i = 0
    n = len(s)
    while i < n:
        if s.startswith('/*', i):
            j = s.find('*/', i + 2)
            if j < 0:
                break
            out.append(' ' * (j + 2 - i - s[i:j + 2].count('\n')))
            out.append('\n' * s[i:j + 2].count('\n'))
            i = j + 2
        elif s.startswith('//', i):
            j = s.find('\n', i)
            if j < 0:
                j = n
            i = j
        else:
            out.append(s[i])
            i += 1
    return ''.join(out)


def balanced(s, i):
    """s[i] == '(' -> index after the matching ')'"""
    d = 0
    n = len(s)
    j = i
    while j < n:
        c = s[j]
        if c == '(':
            d += 1
        elif c == ')':
            d -= 1
            if d == 0:
                return j + 1
        j += 1
    return n


def split_args(s):
    args = []
    d = 0
    cur = []
    for c in s:
        if c in '([':
            d += 1
        elif c in ')]':
            d -= 1
        if c == ',' and d == 0:
            args.append(''.join(cur).strip())
            cur = []
        else:
            cur.append(c)
    if cur:
        args.append(''.join(cur).strip())
    return args


FUNC_HEAD = re.compile(r'^(?:[A-Za-z_][\w\s\*]*?)\b([A-Za-z_]\w*)\s*\(([^;{}]*)\)\s*$')


def parse_functions(path):
    """-> list of dict(name, start, end, params, rom, body (comment-stripped text), lines) for top-level function definitions."""
    raw = open(path, errors='replace').read()
    code = strip_comments(raw)
    lines = code.split('\n')
    rawlines = raw.split('\n')
    funcs = []
    i = 0
    n = len(lines)
    roms = re.findall(r'ROM:\s*(0x[0-9A-Fa-f]{8})\s*\((\d+) bytes\)\s*(\w*)', raw)
    while i < n:
        ln = lines[i]
        if ln and not ln[0].isspace() and not ln.startswith(('#', '}', '{')) and not ln.rstrip().endswith(';'):
            # find '{' at column 0 on this or next lines (handles wrapped params)
            j = i
            head = ln
            while j + 1 < n and '{' not in lines[j] and j - i < 6 and not lines[j].rstrip().endswith(';'):
                j += 1
                head += ' ' + lines[j].strip()
            if j < n and (lines[j].strip() == '{' or lines[j].rstrip().endswith('{')):
                hh = head.replace('{', '').strip()
                m = FUNC_HEAD.match(hh)
                if m and m.group(1) not in ('if', 'while', 'for', 'switch', 'sizeof') and not hh.startswith(('typedef', 'struct', 'enum', 'union', 'static const', 'const')) and '=' not in hh.split('(')[0]:
                    # find the closing brace at column 0
                    k = j + 1
                    while k < n and not lines[k].startswith('}'):
                        k += 1
                    name = m.group(1)
                    funcs.append(dict(name=name, start=i + 1, end=k + 1, params=m.group(2).strip(), body=lines[j:k + 1], body_start=j + 1))
                    i = k + 1
                    continue
        i += 1
    return funcs, raw


def parse_params(ps):
    out = []
    if not ps or ps.strip() == 'void':
        return out
    for p in split_args(ps):
        m = re.match(r'(.*?)(\w+)\s*(\[.*\])?$', p.strip())
        if m:
            out.append((m.group(2), m.group(1).strip()))
    return out


def accessors(func):
    """every ld/st accessor call in the function: dict(line, acc, width, kind, rw, arg0, args)"""
    res = []
    text = '\n'.join(func['body'])
    # line starts
    starts = [0]
    for ln in func['body'][:-1]:
        starts.append(starts[-1] + len(ln) + 1)

    def lineno(pos):
        lo, hi = 0, len(starts) - 1
        while lo < hi:
            mid = (lo + hi + 1) // 2
            if starts[mid] <= pos:
                lo = mid
            else:
                hi = mid - 1
        return func['body_start'] + lo
    for m in ACC_RE.finditer(text):
        name = m.group(1)
        e = balanced(text, m.end() - 1)
        args = split_args(text[m.end():e - 1])
        w, k, rw = ACC_INFO[name]
        res.append(dict(line=lineno(m.start()), acc=name, width=w, kind=k, rw=rw, arg0=args[0] if args else '', args=args, pos=m.start()))
    for m in REC_RE.finditer(text):
        name = m.group(1)
        e = balanced(text, m.end() - 1)
        args = split_args(text[m.end():e - 1])
        res.append(dict(line=lineno(m.start()), acc=name, width=0, kind='?', rw='W' if name.startswith('ST') else 'R', arg0=args[1] if len(args) > 1 else '', args=args, pos=m.start(), rec=args[0] if args else ''))
    res.sort(key=lambda a: a['pos'])
    return res


CAST_RE = re.compile(r'^(?:\(\s*(?:u32|s32|s16|u16|s8|u8|int|unsigned|PPAddr)\s*\)\s*)+')


def base_of(arg0):
    """first identifier of an address expression (after casts and parens), or None"""
    s = arg0.strip()
    while True:
        s0 = s
        s = CAST_RE.sub('', s).lstrip()
        if s.startswith('(') and balanced(s, 0) == len(s):
            s = s[1:-1].strip()
        if s == s0:
            break
    m = re.match(r'\(*\s*(?:\(\s*(?:u32|s32)\s*\)\s*)?([A-Za-z_]\w*)', s)
    if m:
        return m.group(1)
    return None


def collect(func):
    """pointer-ish variables: names used as the first term of an address expression"""
    bases = {}
    for a in accessors(func):
        b = base_of(a['arg0'])
        if b and not b.startswith(('pp_', 'PP_', 'sizeof')):
            bases.setdefault(b, []).append(a['line'])
    return bases


