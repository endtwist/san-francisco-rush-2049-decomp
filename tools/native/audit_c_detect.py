#!/usr/bin/env python3
"""tools/native/audit_c_detect.py -- candidate detectors over lane S1-audit-c (see audit_c_scan.py for the parser).

  python3 tools/native/audit_c_detect.py --out cand.json [--inv inv.json]

Detectors (field `det`): order eq diff mask (address variable used as a value), seg (segment / alignment mask literals),
lit (literal RDRAM address outside an accessor's address), rand, stack_escape, stack_read_unwritten, sp, pun_same_expr,
dma, alloc, stride_step, stride_index. Candidates are reviewed by hand; audit_c_build.py keeps only the reviewed ones.
"""
import argparse, glob, json, os, re, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from audit_c_scan import *  # noqa

BIGSTRIDES = {2056, 952, 152, 124, 120, 772, 80, 88, 68, 64, 56, 48, 44, 36, 60}
SEG_LITS = {'536870911': '0x1FFFFFFF', '2147483647': '0x7FFFFFFF', '2684354560': '0xA0000000', '2147483648': '0x80000000',
            '4278190080': '0xFF000000', '16777215': '0x00FFFFFF', '251658240': '0x0F000000', '4026531840': '0xF0000000',
            '3758096384': '0xE0000000', '3221225472': '0xC0000000', '1073741824': '0x40000000', '268435455': '0x0FFFFFFF',
            '4294967288': '& ~7', '4294967280': '& ~15', '4294967292': '& ~3', '4294967264': '& ~31', '4294967294': '& ~1'}
SEG_HEX = re.compile(r'\b0x(1FFFFFFF|7FFFFFFF|A0000000|80000000|FF000000|00FFFFFF|FFFFFF|0F000000|F000000|F0000000|E0000000|C0000000|0FFFFFFF|FFFFFFF8|FFFFFFF0|FFFFFFFC|FFFFFFE0)u?\b', re.I)
DMA_RE = re.compile(r'(DCache|ICache|Dma|DMA|PiStart|PiRaw|PiRead|PiWrite|osVirtualToPhysical|osPhysicalToVirt|osWriteback|osInval|segment|Segment|KSEG|SPSeg|gSPSeg|pp_dma|dma_|cache)')
ALLOC_RE = re.compile(r'\b(\w*(?:alloc|Alloc|free|Free|release|pool_|heap_|poison|reserve|arena)\w*)\s*\(')
FRAME_SLOT = re.compile(r'\b_?fp\s*\+\s*(\d+)')
SP_RE = re.compile(r'\bpp_sp\b')


def line_of_pos(func, pos, starts):
    lo, hi = 0, len(starts) - 1
    while lo < hi:
        mid = (lo + hi + 1) // 2
        if starts[mid] <= pos:
            lo = mid
        else:
            hi = mid - 1
    return func['body_start'] + lo


def operand_after(t, i):
    while i < len(t) and t[i] == ' ':
        i += 1
    d = 0
    j = i
    while j < len(t):
        c = t[j]
        if c in '([':
            d += 1
        elif c in ')]':
            if d == 0:
                break
            d -= 1
        elif d == 0 and (c in ';,?:' or t.startswith('&&', j) or t.startswith('||', j) or t.startswith('==', j) or t.startswith('!=', j)
                         or (c in '<>' and not t.startswith('<<', j) and not t.startswith('>>', j)) or c == '='):
            break
        j += 1
    return t[i:j].strip()


def operand_before(t, i):
    j = i
    while j > 0 and t[j - 1] == ' ':
        j -= 1
    e = j
    d = 0
    while j > 0:
        c = t[j - 1]
        if c in ')]':
            d += 1
        elif c in '([':
            if d == 0:
                break
            d -= 1
        elif d == 0 and (c in ';,?:=' or t.startswith('&&', j - 2) or t.startswith('||', j - 2) or t.startswith('==', j - 2)
                         or t.startswith('!=', j - 2) or c in '<>'):
            break
        j -= 1
    return t[j:e].strip()


def is_small_lit(x):
    x = x.strip().rstrip('uU')
    x = re.sub(r'^\(\s*(?:u32|s32|s16|u16|u8|s8)\s*\)', '', x).strip()
    try:
        return abs(int(x, 0)) < 0x10000
    except ValueError:
        return False


OPRE = re.compile(r'(<=|>=|<<|>>|==|!=|&&|\|\||<|>|-|\+|&|\||\^|%|/|\*)(?!=)')


def detect(rel, func):
    cands = []
    body = func['body']
    bs = func['body_start']
    text = '\n'.join(body)
    starts = [0]
    for ln in body[:-1]:
        starts.append(starts[-1] + len(ln) + 1)
    accs = accessors(func)
    bases = collect(func)
    pvars = {b for b in bases if not re.match(r'^[A-Z][A-Z0-9_]*$', b) and b not in ('fp', '_fp')}
    spans = []
    for a in accs:
        m = re.compile(r'\w+\(').match(text, a['pos'])
        if m:
            spans.append((m.end(), m.end() + len(a['arg0']) + 2))

    def inspan(pos):
        return any(s <= pos < e for s, e in spans)

    def add(det, line, txt, **kw):
        c = dict(file=rel, func=func['name'], line=line, det=det, text=re.sub(r'\s+', ' ', txt).strip()[:220])
        c.update(kw)
        cands.append(c)

    for v in sorted(pvars):
        for m in re.finditer(r'(?<![\w.])' + re.escape(v) + r'(?!\w)', text):
            pos = m.start()
            if inspan(pos):
                continue
            ln = line_of_pos(func, pos, starts)
            src = body[ln - bs]
            after = text[m.end():m.end() + 6].lstrip()
            mo = OPRE.match(after)
            if mo:
                op = mo.group(1)
                j = text.index(op, m.end())
                other = operand_after(text, j + len(op))
                if op in ('<', '>', '<=', '>=') and not is_small_lit(other):
                    add('order', ln, src, var=v, op=op, other=other[:60])
                elif op in ('==', '!=') and not is_small_lit(other):
                    add('eq', ln, src, var=v, op=op, other=other[:60])
                elif op == '-' and not is_small_lit(other):
                    add('diff', ln, src, var=v, op=op, other=other[:60])
                elif op in ('&', '|', '^', '<<', '>>', '%', '/'):
                    add('mask', ln, src, var=v, op=op, other=other[:60])
            pre = text[max(0, pos - 6):pos]
            pre_s = pre.rstrip()
            mb = re.search(r'(<=|>=|<<|>>|==|!=|<|>|-|&|\||\^|%|/)$', pre_s)
            if mb:
                op = mb.group(1)
                k = pos - (len(pre) - len(pre_s)) - len(op)
                other = operand_before(text, k)
                if op in ('<', '>', '<=', '>=') and not is_small_lit(other):
                    add('order', ln, src, var=v, op=op, other=other[:60], side='rhs')
                elif op in ('==', '!=') and not is_small_lit(other):
                    add('eq', ln, src, var=v, op=op, other=other[:60], side='rhs')
                elif op == '-' and not is_small_lit(other):
                    add('diff', ln, src, var=v, op=op, other=other[:60], side='rhs')
                elif op in ('&', '|', '^', '<<', '>>', '%', '/'):
                    add('mask', ln, src, var=v, op=op, other=other[:60], side='rhs')
    for i, ln in enumerate(body):
        hit = set()
        for m in re.finditer(r'\b(\d{9,10})u?\b', ln):
            if m.group(1) in SEG_LITS:
                hit.add(SEG_LITS[m.group(1)])
        for m in SEG_HEX.finditer(ln):
            hit.add(m.group(0))
        if hit:
            add('seg', bs + i, ln, lits=sorted(hit))
    seen = {}
    for m in LIT_ADDR.finditer(text):
        if inspan(m.start()):
            continue
        ln = line_of_pos(func, m.start(), starts)
        lit = '0x' + m.group(0).rstrip('uU')[2:].upper()
        seen.setdefault(lit, []).append(ln)
    for lit, lns in seen.items():
        add('lit', lns[0], body[lns[0] - bs], lit=lit, lines=lns)
    for i, ln in enumerate(body):
        if re.search(r'\brand\w*\(|pp_rand', ln):
            add('rand', bs + i, ln)
    slots_r, slots_w = {}, {}
    for a in accs:
        for m in FRAME_SLOT.finditer(a['arg0']):
            (slots_w if a['rw'] == 'W' else slots_r).setdefault(int(m.group(1)), []).append((a['line'], a['width']))
    for m in FRAME_SLOT.finditer(text):
        if not inspan(m.start()):
            ln = line_of_pos(func, m.start(), starts)
            add('stack_escape', ln, body[ln - bs], off=int(m.group(1)))
    for off, ls in slots_r.items():
        if off not in slots_w:
            add('stack_read_unwritten', ls[0][0], body[ls[0][0] - bs], off=off, width=ls[0][1])
    for m in SP_RE.finditer(text):
        ln = line_of_pos(func, m.start(), starts)
        add('sp', ln, body[ln - bs])
    groups = {}
    for a in accs:
        key = re.sub(r'\s+', '', a['arg0'])
        if 'rec' in a:
            continue
        groups.setdefault(key, set()).add((a['width'], a['kind'], a['line']))
    for key, st in groups.items():
        kinds = {(w, k) for w, k, l in st}
        if len({k for w, k in kinds}) > 1 or len({w for w, k in kinds}) > 1:
            lns = sorted({l for w, k, l in st})
            add('pun_same_expr', lns[0], body[lns[0] - bs], expr=key[:80], kinds=sorted(f'{w}{k}' for w, k in kinds), lines=lns)
    for i, ln in enumerate(body):
        if DMA_RE.search(ln):
            add('dma', bs + i, ln)
        for m in ALLOC_RE.finditer(ln):
            nm = m.group(1)
            if nm.startswith(('pp_ld', 'pp_st')):
                continue
            add('alloc', bs + i, ln, callee=nm)
    for i, ln in enumerate(body):
        n = bs + i
        for m in re.finditer(r'\b(\w+)\s*(\+=|-=)\s*(\d+)u?\b(?!\s*\*)', ln):
            if int(m.group(3)) in BIGSTRIDES and m.group(1) in pvars:
                add('stride_step', n, ln, var=m.group(1), stride=int(m.group(3)))
        for m in re.finditer(r'\b(\w+)\s*=\s*\1\s*\+\s*(\d+)u?\b(?!\s*\*)', ln):
            if int(m.group(2)) in BIGSTRIDES and m.group(1) in pvars:
                add('stride_step', n, ln, var=m.group(1), stride=int(m.group(2)))
        for m in re.finditer(r'\*\s*(\d+)u\b', ln):
            if int(m.group(1)) in BIGSTRIDES:
                add('stride_index', n, ln, stride=int(m.group(1)))
    # R16: overlapping accesses on the same base variable with constant offsets (sub-word / width puns inside one function)
    byb = {}
    for a in accs:
        if 'rec' in a:
            continue
        terms = [t.strip() for t in re.sub(r'\s+', ' ', CAST_RE.sub('', a['arg0'].strip())).split('+')]
        if not terms or not re.match(r'^\(?[A-Za-z_]\w*\)?$', terms[0]):
            continue
        off = 0
        ok = True
        for t in terms[1:]:
            t = t.strip().rstrip('uU')
            t = re.sub(r'\s*\*\s*1$', '', t)
            if re.match(r'^\d+$', t):
                off += int(t)
            else:
                ok = False
                break
        if ok:
            byb.setdefault(terms[0].strip('()'), []).append((off, a['width'], a['kind'], a['line']))
    for v, L in byb.items():
        if v in ('fp', '_fp', 'sp'):
            continue
        keys = {}
        for off, w, k, ln in L:
            keys.setdefault((off, w, k), ln)
        ks = sorted(keys)
        for i in range(len(ks)):
            for j in range(i + 1, len(ks)):
                x, y = ks[i], ks[j]
                if y[0] >= x[0] + x[1]:
                    break
                if (x[0], x[1]) == (y[0], y[1]) and ({x[2], y[2]} <= {'u', 's'}):
                    continue
                add('pun_overlap', keys[x], body[keys[x] - bs], base=v, a=x, b=y, line2=keys[y])
    # R13: values that are addresses stored to memory (pointer var or literal address as the stored value)
    for a in accs:
        if a['rw'] != 'W' or len(a['args']) < 2:
            continue
        v = a['args'][-1].strip()
        v0 = CAST_RE.sub('', v).strip()
        if re.match(r'^0x8[0-9A-Fa-f]{7}u?$', v0):
            add('store_lit_addr', a['line'], body[a['line'] - bs], target=a['arg0'][:70], value=v0)
        elif v0 in pvars or re.match(r'^(%s)\s*\+\s*\d+u?$' % '|'.join(map(re.escape, pvars)) if pvars else r'^$$', v0):
            add('store_ptr_var', a['line'], body[a['line'] - bs], target=a['arg0'][:70], value=v0)
    # R14: 32-bit loads compared against non-literals (identity / handle compares)
    for m in re.finditer(r'(pp_ld_(?:u32|s32)|LDW|LDUW)\(', text):
        e = balanced(text, m.end() - 1)
        after = text[e:e + 6].lstrip()
        mo = re.match(r'(==|!=|<=|>=|<|>)(?![=])', after)
        if mo:
            j = text.index(mo.group(1), e)
            other = operand_after(text, j + len(mo.group(1)))
            if not is_small_lit(other) and not other.strip().startswith(('0x', '(u32)0')):
                ln = line_of_pos(func, m.start(), starts)
                add('cmp32', ln, body[ln - bs], op=mo.group(1), lhs=text[m.start():e][:60], other=other[:60])
    # R15: calls through the registry by ROM address
    for i, ln in enumerate(body):
        for m in re.finditer(r'\b(pp_call_[a-z]|CALL[0-9N])\(\s*(0x8[0-9A-Fa-f]{7})u?', ln):
            add('call_rom', bs + i, ln, target=m.group(2))
    return cands


def run_all():
    allc, inv = [], []
    for d in SLICE:
        for p in sorted(glob.glob(os.path.join(ROOT, 'game', d, '*.c')) + glob.glob(os.path.join(ROOT, 'game', d, '*.h'))):
            fs, raw = parse_functions(p)
            rel = os.path.relpath(p, os.path.join(ROOT, 'game'))
            for f in fs:
                accs = accessors(f)
                inv.append(dict(file=rel, name=f['name'], start=f['start'], end=f['end'], params=f['params'], naccs=len(accs)))
                allc.extend(detect(rel, f))
    return inv, allc


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out')
    ap.add_argument('--inv')
    a = ap.parse_args()
    inv, c = run_all()
    if a.inv:
        json.dump(inv, open(a.inv, 'w'))
    json.dump(c, open(a.out, 'w') if a.out else sys.stdout)


if __name__ == '__main__':
    main()
