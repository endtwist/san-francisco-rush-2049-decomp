#!/usr/bin/env python3
"""tools/native/rest3_plan.py -- plan of the third round of the rest of the native conversion (code only).

    python3 tools/native/rest3_plan.py [--lanes 16]        (from the repo root; writes tools/native/rest3_plan.json)

Measures, over every non-test, non-generated source of game/ (classes of tools/native/end_state_audit.py: prod, header, other,
runtime-other):
  1. hits   the addr / cpu / dispatch / image hits of end_state_audit.py (same patterns, same raw-line counting, so the totals
            reconcile with its table) per file and per function; the registry-macro call sites (macrocall) and the bridge forms
            (nat_map_n64 / nat_map_host / nat_local_* ...) are counted the same way. A function is a function definition, a
            `#define` (header macros), or "(file scope)" / "(file scope NAME)" for tables and declarations. `code` is the same
            count with comments and string literals blanked.
  2. rom    every ROM / overlay function the game reaches through the registry or by address and the C definition it has:
            reached = a rom_calls.h macro used by non-test code, a literal address of pp_call_* / CI / CV / fe_t3_*, a static or
            observed target of a computed call (tools/native/dispatch_*.tsv, callgraph_dynamic.tsv); served = a PPPortInfo
            registration (generated, hand, overlay, boot, shim) in non-test code, or the shim table of runtime/shims/shims.c.
            The ROM function inventory (tools/coverage/data/functions.csv, minus dead.tsv) gives the live functions that no
            registration serves: those have no C definition.
  3. iface  every function that still takes or returns an N64 address: an integer parameter (u32/s32/int...) used as an address
            (argument of pp_ld_* / pp_st_* / pp_p / pp_copy / nat_mem_* / nat_map_host / gc_r* ...), or an integer return that is
            a nat_map_n64 (or a variable assigned from one), with its callers (direct calls by name, registry macro uses and
            literal pp_call addresses of its ROM address) by file.
  4. lanes  at most --lanes lanes of whole files: files joined by an address-interface callee and its callers are one unit
            (the callee and all its callers change in one lane); units balanced by weight.
"""
import argparse, collections, csv, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
if '--root' in sys.argv:                # measure another tree (a `git archive` export of a commit) with these tools
    ROOT = os.path.abspath(sys.argv[sys.argv.index('--root') + 1])
sys.path.insert(0, HERE)
os.chdir(ROOT)
import end_state_audit as E

CATS_REQUESTED = ('addr', 'cpu', 'dispatch', 'image')
CATS = CATS_REQUESTED + ('macrocall', 'bridge')
INT_TYPES = re.compile(r'^(?:const\s+)?(?:volatile\s+)?(?:u8|u16|u32|s8|s16|s32|int|unsigned|unsigned int|long|unsigned long|uintptr_t|intptr_t|size_t)$')
ADDR_USERS = re.compile(r'\b(pp_ld_[us](?:8|16|32)|pp_st_[us](?:8|16|32)|pp_ld_f|pp_st_f|pp_p|pp_copy|pp_zero|pp_mem\w*|nat_mem_\w+|nat_map_host|nat_ptr\w*|nat_obj_at|nat_alias\w*|'
                        r'gc_r(?:s?8|s?16|32|f32|f64)|gc_w(?:8|16|32|f32|f64)|gc_read|gc_write|gc_copy|gc_zero|fe_[rw](?:8|16|32))\s*\(')
ADDR_MAKERS = re.compile(r'\b(nat_map_n64|nat_alias_n64|nat_obj_n64|nat_addr\w*|nat_local_addr)\s*\(')


# ---------------------------------------------------------------------------------------------------------- source parsing
def blank(t):
    """comments, string and character literals blanked (newlines kept), so braces and names inside them do not count"""
    out = []
    i, n = 0, len(t)
    while i < n:
        c = t[i]
        if c == '/' and i + 1 < n and t[i + 1] == '*':
            j = t.find('*/', i + 2)
            j = n if j < 0 else j + 2
            out.append(re.sub(r'[^\n]', ' ', t[i:j]))
            i = j
        elif c == '/' and i + 1 < n and t[i + 1] == '/':
            j = t.find('\n', i)
            j = n if j < 0 else j
            out.append(' ' * (j - i))
            i = j
        elif c == '"' or c == "'":
            j = i + 1
            while j < n and t[j] != c and t[j] != '\n':
                j += 2 if t[j] == '\\' else 1
            j = min(j + 1, n)
            out.append(c + re.sub(r'[^\n]', ' ', t[i + 1:j - 1]) + (c if j - 1 > i else ''))
            i = j
        else:
            out.append(c)
            i += 1
    return ''.join(out)


def split_top(s, sep=','):
    parts, depth, cur = [], 0, []
    for ch in s:
        if ch in '([{':
            depth += 1
        elif ch in ')]}':
            depth -= 1
        if ch == sep and depth == 0:
            parts.append(''.join(cur))
            cur = []
        else:
            cur.append(ch)
    parts.append(''.join(cur))
    return parts


def parse_params(s):
    s = s.strip()
    if not s or s == 'void':
        return []
    res = []
    for p in split_top(s):
        p = p.strip()
        if p == '...':
            res.append(('...', ''))
            continue
        m = re.match(r'^(.*?)(\w+)\s*(\[[^\]]*\])?\s*$', p, re.S)
        if not m or not m.group(1).strip():
            res.append((p, ''))
            continue
        ty = (m.group(1) + (m.group(3) or '')).strip()
        res.append((' '.join(ty.split()), m.group(2)))
    return res


def parse_units(text):
    """-> list of units {kind: func|define|data|scope, name, start, end, ret, params, bodystart, bodyend} with 1-based inclusive line numbers
    over the original text; `code` is the blanked text with preprocessor lines cut out"""
    b = blank(text)
    lines = b.split('\n')
    units = []
    # preprocessor lines (with continuations): #define units, then blanked out of the code text
    code_lines = list(lines)
    i = 0
    while i < len(lines):
        if re.match(r'\s*#', lines[i]):
            j = i
            while lines[j].rstrip().endswith('\\') and j + 1 < len(lines):
                j += 1
            m = re.match(r'\s*#\s*define\s+(\w+)', lines[i])
            if m:
                units.append({'kind': 'define', 'name': '#define ' + m.group(1), 'start': i + 1, 'end': j + 1})
            for k in range(i, j + 1):
                code_lines[k] = ''
            i = j + 1
        else:
            i += 1
    code = '\n'.join(code_lines)
    nl = [-1] + [m.start() for m in re.finditer('\n', code)]
    import bisect
    def line_of(pos):
        return bisect.bisect_left(nl, pos)      # 1-based line of the character at pos
    depth, last, pos, n = 0, 0, 0, len(code)
    open_at = None
    while pos < n:
        c = code[pos]
        if c == '{':
            if depth == 0:
                open_at = pos
                hdr = code[last:pos]
            depth += 1
        elif c == '}':
            depth -= 1
            if depth == 0:
                end = pos
                h = hdr.strip()
                u = {'start': line_of(last + (len(hdr) - len(hdr.lstrip()))) if h else line_of(open_at), 'end': line_of(end),
                     'bodystart': line_of(open_at), 'bodyend': line_of(end)}
                hs = re.sub(r'__attribute__\s*\(\(.*?\)\)', '', h, flags=re.S).rstrip()
                if hs.endswith(')') and '=' not in split_top(hs, '(')[0] and not re.match(r'^(typedef|struct|union|enum)\b[^(]*$', hs):
                    # function: the last balanced group
                    d, k = 0, len(hs) - 1
                    while k >= 0:
                        if hs[k] == ')':
                            d += 1
                        elif hs[k] == '(':
                            d -= 1
                            if d == 0:
                                break
                        k -= 1
                    pre = hs[:k].rstrip()
                    m = re.search(r'(\w+)\s*$', pre)
                    if m:
                        ret = pre[:m.start()]
                        ret = re.sub(r'\b(static|inline|extern|__inline__|NORETURN|__attribute__)\b', '', ret)
                        u.update(kind='func', name=m.group(1), ret=' '.join(ret.split()), params=parse_params(hs[k + 1:-1]), static=bool(re.search(r'\bstatic\b', pre[:m.start()])))
                        units.append(u)
                else:
                    m = re.search(r'(\w+)\s*(\[[^\]]*\])*\s*=\s*$', hs) or re.search(r'(\w+)\s*(\[[^\]]*\])+\s*$', hs)
                    if m:
                        u.update(kind='data', name='(file scope %s)' % m.group(1))
                    else:
                        m = re.match(r'^(?:typedef\s+)?(?:struct|union|enum)\s+(\w+)', hs)
                        u.update(kind='data', name='(file scope %s)' % (m.group(1) if m else 'declaration'))
                    units.append(u)
                last = pos + 1
        elif c == ';' and depth == 0:
            last = pos + 1
        pos += 1
    units.sort(key=lambda u: (u['start'], u['end']))
    return b, units


def unit_at(units, ln):
    """the function / define / data unit holding line ln, else None (file scope); define units win over nothing, funcs over defines"""
    best = None
    for u in units:
        if u['start'] <= ln <= u['end']:
            if best is None or (u['end'] - u['start']) < (best['end'] - best['start']):
                best = u
    return best


def call_args(body, m_end):
    """text of the balanced argument list starting right after the '(' at m_end-1"""
    d, i = 1, m_end
    while i < len(body) and d:
        if body[i] == '(':
            d += 1
        elif body[i] == ')':
            d -= 1
        i += 1
    return body[m_end:i - 1]


# ------------------------------------------------------------------------------------------------------------------ the scan
def load_files():
    E.init('.')
    files = {}
    for dp, dn, fn in os.walk('game'):
        for f in fn:
            if f.endswith(('.c', '.h')):
                p = os.path.join(dp, f)
                k = 'generated' if p in E.GENERATED else E.klass(p)
                files[p] = k
    return files


def measure(files):
    """per file: class, counts per category (raw lines, audit-equal), per-unit counts, units"""
    out = {}
    for p, k in files.items():
        if k in ('test', 'generated'):
            continue
        text = open(p, errors='replace').read()
        b, units = parse_units(text)
        raw = text.split('\n')
        bl = b.split('\n')
        per = collections.defaultdict(lambda: collections.Counter())
        per_code = collections.defaultdict(lambda: collections.Counter())
        tot = collections.Counter()
        for i, line in enumerate(raw):
            ln = i + 1
            hit = None
            for cat in CATS:
                rx = E.PAT[cat]
                n = len(rx.findall(line))
                if n:
                    if hit is None:
                        u = unit_at(units, ln)
                        hit = u['name'] if u else '(file scope)'
                    per[hit][cat] += n
                    tot[cat] += n
                    c = len(rx.findall(bl[i])) if i < len(bl) else 0
                    if c:
                        per_code[hit][cat] += c
        out[p] = {'class': k, 'tot': tot, 'per': per, 'per_code': per_code, 'units': units, 'text': text, 'blank': b}
    return out


# ------------------------------------------------------------------------------------------------------------ ROM functions
PORTINFO = re.compile(r'0x(80[0-9A-Fa-f]{6})[uU]?\s*,\s*"[^"]*"\s*,\s*\'.\'')
SHIM_ROW = re.compile(r'\{\s*0x(80[0-9A-Fa-f]{6})u,\s*"(\w+)",\s*(?:NULL|"[^"]*"),\s*\'(.)\',\s*(&?\w+|NULL),\s*(\w+)\s*\}')
SHIMS = 'game/runtime/shims/shims.c'


def rom_calls_macros():
    mac = {}
    for l in open('game/runtime/rom_calls.h'):
        m = re.match(r'#define (\w+)\(.*?pp_call_\w+\((0x[0-9A-Fa-f]+)u?, "([^"]*)", "([^"]*)"', l)
        if m:
            mac[m.group(1)] = (int(m.group(2), 16), m.group(4))
    return mac


def rom_section(files, meas):
    """served addresses, reached addresses, live ROM functions without a registration"""
    served = collections.defaultdict(set)          # address -> files with a registration
    for p, k in files.items():
        if k in ('test', 'generated'):
            continue
        t = open(p, errors='replace').read()
        for m in PORTINFO.finditer(t):
            served[int(m.group(1), 16)].add(p)
    shim = {}
    for m in SHIM_ROW.finditer(open(SHIMS).read()):
        a = int(m.group(1), 16)
        shim[a] = {'name': m.group(2), 'klass': m.group(3), 'info': m.group(4), 'vfn': m.group(5)}
        served[a].add(SHIMS)
    mac = rom_calls_macros()
    mrx = re.compile(r'(?<![\w.>#])(' + '|'.join(sorted(map(re.escape, mac), key=len, reverse=True)) + r')\s*\(')
    reached = collections.defaultdict(lambda: {'macro_sites': 0, 'literal_sites': 0, 'computed': 0, 'observed_calls': 0, 'files': set()})
    callx = re.compile(r'\b(pp_call_[a-z]|pp_call|CI|CV|fe_t3_call|fe_t3_enter|fe_ext|pp_unported_call)\s*\(\s*([^,)]*)')
    computed = []
    for p, d in meas.items():
        if p.endswith('runtime/rom_calls.h'):
            continue
        for ln, line in enumerate(d['blank'].split('\n'), 1):
            if re.match(r'\s*#\s*define\s+(CI|CV)\b', line):
                continue
            for m in mrx.finditer(line):
                a = mac[m.group(1)][0]
                reached[a]['macro_sites'] += 1
                reached[a]['files'].add(p)
            for m in callx.finditer(line):
                arg = m.group(2).strip()
                mm = re.fullmatch(r'(?:\(u32\))?\s*0x(80[0-9A-Fa-f]{6})[uU]?', arg)
                if mm:
                    a = int(mm.group(1), 16)
                    reached[a]['literal_sites'] += 1
                    reached[a]['files'].add(p)
                else:
                    computed.append({'file': p, 'line': ln, 'call': m.group(1), 'target': arg})
    # computed calls: static target sets (hand analysis) and the observed targets
    for l in list(open('tools/native/dispatch_targets.tsv'))[1:]:
        f = l.rstrip('\n').split('\t')
        for a in f[3].split(','):
            if a.strip().startswith('0x'):
                reached[int(a, 16)]['computed'] += 1
    for l in list(open('tools/native/dispatch_sites.tsv'))[1:]:
        f = l.rstrip('\n').split('\t')
        if len(f) > 6:
            for a in f[6].split(','):
                if a.strip().startswith('0x'):
                    reached[int(a, 16)]['computed'] += 1
    for l in list(open('tools/native/callgraph_dynamic.tsv'))[1:]:
        f, t, c = l.split()
        reached[int(t, 16)]['observed_calls'] += int(c)
    unserved = sorted(a for a in reached if a not in served)
    # the live ROM function inventory
    imap = {'static': 'main', 'game': 'main', 'ovl1': 'A', 'ovl2': 'B'}
    ship = set()
    for l in open('tools/coverage/data/shipped_ports.tsv'):
        if l.startswith('#') or l.startswith('addr'):
            continue
        a = l.split('\t')
        ship.add((a[1], int(a[0], 16)))
    ship |= {('main', a) for a in served}
    dead = set()
    for fn in ('dead.tsv', 'dead_extra.tsv'):
        for l in open('tools/coverage/data/' + fn):
            if l.startswith('#') or l.startswith('image'):
                continue
            a = l.split('\t')
            dead.add((a[0], int(a[1], 16)))
    inv = list(csv.DictReader(open('tools/coverage/data/functions.csv')))
    live = [r for r in inv if (r['image'], int(r['addr'], 16)) not in dead]
    nodef = [r for r in live if (imap[r['image']], int(r['addr'], 16)) not in ship]
    # the inside-another-function rows of tools/coverage/data/shipped.tsv have their C inside the parent's definition
    inside = {}
    for l in open('tools/coverage/data/shipped.tsv'):
        f = l.rstrip('\n').split('\t')
        if f[0] == 'REVIEWED_INSIDE':
            inside[(f[1], int(f[2], 16))] = f[6][:160]
    txt = {p: d['text'] for p, d in meas.items()}
    rows = []
    for r in nodef:
        a = int(r['addr'], 16)
        hexa = r['addr'][2:]
        mentions = sorted(p for p, t in txt.items() if re.search(hexa, t, re.I))
        namehits = sorted(p for p, t in txt.items() if re.search(r'\b' + re.escape(r['name']) + r'\b', t))
        ri = reached.get(a)
        rows.append({'image': r['image'], 'addr': r['addr'], 'name': r['name'], 'size': int(r['size']), 'subsystem': r['subsystem'],
                     'reach': r['reach'], 'inside_parent': inside.get((r['image'], a)),
                     'reached_by_game_code': bool(ri and (ri['macro_sites'] or ri['literal_sites'] or ri['computed'] or ri['observed_calls'])),
                     'mentioned_in': mentions[:6], 'named_in': namehits[:6]})
    return {'served': served, 'reached': reached, 'reached_unserved': unserved, 'shim': shim, 'computed_sites': computed,
            'inventory': len(inv), 'dead': len(dead), 'live': len(live), 'live_without_registration': rows, 'macro_map': mac}


# --------------------------------------------------------------------------------------- address-interface callees (iface)
SKIP_FUNC = re.compile(r'^(pp_thunk_|hand_\w+_register$|fe_t3_)')


def functions_of(meas):
    out = []
    for p, d in meas.items():
        bl = d['blank'].split('\n')
        for u in d['units']:
            if u['kind'] == 'func':
                body = '\n'.join(bl[u['bodystart'] - 1:u['bodyend']])
                out.append((p, u, body))
    return out


def is_base(arg, name):
    """the argument is the parameter or the parameter plus / minus an offset: an address built on it (NAT_AT(tbl, name) is an index: no)"""
    a = re.sub(r'\s+', '', arg)
    prev = None
    while a != prev:
        prev = a
        a = re.sub(r'^\((?:u32|s32|int|unsigned|uintptr_t)\)', '', a)
        if len(a) > 2 and a[0] == '(' and a[-1] == ')' and len(split_top(a[1:-1], ')')) == 1:
            a = a[1:-1]
    return a == name or a.startswith(name + '+') or a.startswith(name + '-')


def is_int(ty):
    t = re.sub(r'\bconst\b|\bvolatile\b', '', ty).strip()
    return bool(INT_TYPES.match(t)) and '*' not in ty and '[' not in ty


def iface_section(meas, rom):
    funcs = functions_of(meas)
    # the local accessor macros of a file (#define LD(a) pp_ld_u32(a) ...) are address users like the primitives they wrap
    users = {}
    for p, d in meas.items():
        bl = d['blank'].split('\n')
        wrap = []
        for u in d['units']:
            if u['kind'] == 'define' and ADDR_USERS.search(' '.join(bl[u['start'] - 1:u['end']])) and re.match(r'#define \w+$', u['name']):
                wrap.append(u['name'].split()[1])
        users[p] = re.compile(r'\b(' + '|'.join([ADDR_USERS.pattern[3:-6]] + wrap) + r')\s*\(') if wrap else ADDR_USERS
    by_name = collections.defaultdict(list)
    for p, u, body in funcs:
        by_name[u['name']].append((p, u, body))
    addr_params = collections.defaultdict(set)      # function name -> indexes of address parameters
    addr_ret = set()
    evidence = collections.defaultdict(dict)
    # direct evidence
    for p, u, body in funcs:
        if SKIP_FUNC.match(u['name']) or meas[p]['class'] == 'header' and False:
            continue
        names = {n: i for i, (t, n) in enumerate(u['params']) if n and is_int(t)}
        if names:
            for m in users[p].finditer(body):
                nargs = 2 if m.group(1) in ('pp_copy', 'nat_mem_copy', 'gc_copy') else 1
                args = split_top(call_args(body, m.end()))[:nargs]
                for n, i in names.items():
                    if any(is_base(a, n) for a in args):
                        addr_params[u['name']].add(i)
                        evidence[u['name']].setdefault('params', {})[n] = m.group(1)
        if is_int(u['ret']):
            made = set()
            for m in re.finditer(r'\b(\w+)\s*=\s*[^;=]*?' + ADDR_MAKERS.pattern, body):
                made.add(m.group(1))
            hit = False
            for m in re.finditer(r'\breturn\b([^;]*);', body):
                e = m.group(1)
                if ADDR_MAKERS.search(e) or (e.strip() in made):
                    hit = True
            if hit:
                addr_ret.add(u['name'])
                evidence[u['name']]['ret'] = True
    # propagation: a parameter passed bare to an address parameter of another function, a return of an address-returning call
    for _ in range(4):
        grew = False
        for p, u, body in funcs:
            if SKIP_FUNC.match(u['name']):
                continue
            names = {n: i for i, (t, n) in enumerate(u['params']) if n and is_int(t)}
            for m in re.finditer(r'\b(\w+)\s*\(', body):
                callee = m.group(1)
                if callee not in addr_params or callee == u['name']:
                    continue
                args = split_top(call_args(body, m.end()))
                for i in addr_params[callee]:
                    if i < len(args):
                        a = args[i].strip()
                        a = re.sub(r'^\(\s*(?:u32|s32|int)\s*\)\s*', '', a)
                        if a in names and names[a] not in addr_params[u['name']]:
                            addr_params[u['name']].add(names[a])
                            evidence[u['name']].setdefault('params', {})[a] = 'passed to ' + callee
                            grew = True
        if not grew:
            break
    # the ROM address of a function: its registration names a thunk, the thunk's body calls the function (or the function is the thunk)
    regs = {}                                       # thunk / function name -> (rom name, address)
    for p, d in meas.items():
        for m in REG_STRUCT.finditer(d['text']):
            regs.setdefault(m.group(3), (m.group(1), int(m.group(2), 16)))
        for m in REG_E.finditer(d['text']):
            regs.setdefault(m.group(3), (m.group(1), int(m.group(2), 16)))
    fn_rom = {}
    for thunk, (rname, addr) in regs.items():
        for p, u, body in by_name.get(thunk, []):
            fn_rom.setdefault(thunk, (rname, addr))
            for m in re.finditer(r'\b(\w+)\s*\(', body):
                c = m.group(1)
                if c in by_name and c != thunk and not re.match(r'^(sizeof|RET0|AI|AF|AD|AL|I|F|D|L|PP_\w+|A)$', c):
                    fn_rom.setdefault(c, (rname, addr))
    by_rom_name = {}                                 # a function named like its registration (pp_NAME for NAME)
    for thunk, (rname, addr) in regs.items():
        by_rom_name.setdefault(rname, addr)
    for name in by_name:
        if name not in fn_rom:
            for rn in (name, re.sub(r'^pp_', '', name)):
                if rn in by_rom_name:
                    fn_rom[name] = (rn, by_rom_name[rn])
                    break
    typed = typed_alternatives()
    # callers
    tokens = {}
    for p, d in meas.items():
        c = collections.Counter(re.findall(r'\b([A-Za-z_]\w*)\s*\(', d['blank']))
        tokens[p] = c
    rows = []
    for name in sorted(set(addr_params) | addr_ret):
        for p, u, body in by_name.get(name, []):
            params = [{'index': i, 'type': u['params'][i][0], 'name': u['params'][i][1], 'why': evidence[name].get('params', {}).get(u['params'][i][1], '')}
                      for i in sorted(addr_params.get(name, ())) if i < len(u['params'])]
            callers = {}
            for q, c in tokens.items():
                if u.get('static') and p.endswith('.c') and q != p:
                    continue                  # a static function of a .c file is called from that file only (a same-named static elsewhere is another function)
                n = c.get(name, 0) - (1 if q == p else 0)
                if n > 0:
                    callers[q] = n
            rname, addr = fn_rom.get(name, (None, None))
            reg_files, reg_sites = [], 0
            if addr is not None and addr in rom['reached']:
                r = rom['reached'][addr]
                reg_sites = r['macro_sites'] + r['literal_sites']
                reg_files = sorted(r['files'])
            base = re.sub(r'^(pp_shim_|pp_|k_|bl_|bi_|bp_|bsp_|nat_)', '', name)
            alt = sorted({x for x in (name, base, rname or '', 'nat_' + base) if x in typed})
            rows.append({'function': name, 'file': p, 'class': meas[p]['class'], 'ret': u['ret'], 'params': params, 'returns_address': name in addr_ret,
                         'rom_name': rname, 'rom_address': ('0x%08X' % addr) if addr is not None else None, 'callers': callers,
                         'registry_sites': reg_sites, 'registry_files': reg_files, 'lines': [u['start'], u['end']],
                         'typed_alternative': alt})
    return rows


REG_STRUCT = re.compile(r'"(\w+)"\s*,\s*0x(80[0-9A-Fa-f]{6})[uU]?\s*,\s*"[^"]*"\s*,\s*\'.\'\s*,\s*(?:\d+\s*,\s*)?(\w+)')
REG_E = re.compile(r'\bE\(\s*(\w+)\s*,\s*0x(80[0-9A-Fa-f]{6})[uU]?\s*,\s*"[^"]*"\s*,\s*\'.\'\s*,\s*(\w+)\s*\)')
LIBC = {'memcpy', 'memset', 'memmove', 'memchr', 'strlen', 'strcpy', 'strcmp', 'sprintf', 'snprintf', 'bzero', 'bcopy', 'bcmp', 'sinf', 'cosf',
        'sqrtf', 'modff', 'modf', 'vsprintf', 'fcvt'}


def typed_alternatives():
    """names of the functions game/native/*.h declares with pointer parameters (the typed interfaces that exist, function-pointer
    parameters included), plus the C library"""
    names = set(LIBC)
    for f in os.listdir('game/native'):
        if f.endswith('.h'):
            b = blank(open(os.path.join('game/native', f), errors='replace').read())
            # one level of nested parentheses is allowed in the parameter list (function-pointer parameters: osCreateThread(..., void (*entry)(void *), ...))
            for m in re.finditer(r'\b(\w+)\s*\(((?:[^()]|\([^()]*\))*\*(?:[^()]|\([^()]*\))*)\)\s*[;{]', b):
                if m.group(1) in ('if', 'while', 'for', 'switch', 'sizeof', 'return', 'defined'):
                    continue
                names.add(m.group(1))
                names.add(re.sub(r'^nat_', '', m.group(1)))
    return names


# ------------------------------------------------------------------------------------------------------------------- lanes
def weight(t):
    """what a file costs the lane that converts it: address / dispatch / image hits 3, registry macro sites 2, bridge forms 1/2"""
    return 3 * t['addr'] + 3 * t['dispatch'] + 3 * t['image'] + 2 * t['macrocall'] + t['bridge'] / 2


DELETED = {'game/runtime/rom_calls.h', 'game/runtime/registry_prod.c', 'game/runtime/pp_registry.c', 'game/runtime/hand_discovered.c',
           'game/runtime/pp_fallback_stub.c'}


def seed_of(p):
    """the thematic lane a file is bound to: 'final' (address view, registry, platform link-in: after every other lane), 'kernel' (boot and
    kernel objects), 'handports' (hand ports on core memory), else None"""
    if p.startswith(('game/runtime/', 'game/core/', 'game/native/')):
        return 'final'
    if p.startswith('game/boot/') or p in ('game/audio/audio_thread.c', 'game/audio/audio_thread.h', 'game/race/race_load.c') or p.startswith('game/libultra/'):
        return 'kernel'
    if (p.startswith(('game/input/', 'game/debugmenu/', 'game/modes/')) or p in ('game/objects/texanim.c', 'game/objects/anim_path.c', 'game/physics/helpers.c',
                                                                               'game/physics/physics_host.c', 'game/physics/ai_driver.c')):
        return 'handports'
    return None


DIR_ORDER = ['frontend', 'hud', 'camera', 'render', 'track', 'objects', 'physics', 'race', 'battle', 'cars', 'ai', 'audio', 'save', 'memory', 'inflate',
             'libc', 'math', 'crash', 'unlocks', 'libultra', 'input', 'debugmenu', 'modes', 'boot', 'core', 'native', 'runtime']


# files that one lane must hold together although no callee joins them: the open fault of the runs (race.txt dies in race_road_length through
# road_data_load and gate_cross_indices_update) and the display-list / mixer image consumers
TOGETHER = [
    ('game/race/race.c', 'game/audio/gate_cross_indices_update.c', 'game/audio/road_data_load.c'),
    ('game/render/rdl_live.c', 'game/render/rdl_interp.c', 'game/render/rdl_tmem.c', 'game/render/rdl_blend.c', 'game/render/rdl_driver.c',
     'game/render/rdl_live.h', 'game/render/rdl_internal.h', 'game/render/rdl.h'),
    ('game/audio/mixer.c', 'game/audio/mixer.h', 'game/audio/audio_out.c'),
]
# the display-list reader and its consumers outside game/: the Mac bridge (the display-list task copy, the pad stage, the audio sink) and the Swift
# files that still name the removed hand-physics step flag; one lane owns them with the rdl_* files
IMAGE_FILES = {'game/render/rdl_live.c', 'game/render/rdl_interp.c'}
EXTRA_FILES = {
    'image': ['Rush2049-Mac/Sources/GameCoreBridge/gcb.c', 'Rush2049-Mac/Sources/GameCoreBridge/gcb_unlock_all.h',
              'Rush2049-Mac/Sources/GameCoreBridge/include', 'Rush2049-Mac/Sources/Game/GameCore.swift',
              'Rush2049-Mac/Sources/Game/Game.swift', 'Rush2049-Mac/Sources/Game/SelfTest.swift',
              'Rush2049-Mac/Tests/Rush2049Tests/GameCoreTests.swift', 'Rush2049-Mac/Sources/RenderHLE'],
    'final': ['game/tests (the oracle registries: oracle/registry.c, oracle_ui/registry*.c, oracle_vehicle/registry.c, oracle_musyx/registry.c, oracle_loop/registry.c, oracle_world, and their test_prod / regcheck / loopdiff / covtool / oracle3 drivers)',
              'game/physics/test/oracle_physai.c', 'game/runtime/test/oracle.c', 'tools/objects/mutants.sh'],
}


SOUND_LOCK = re.compile(r'80142728|NAT_LOCK_SOUND|nat_snd_lock_(?:take|release)|nat_snd_lock\b')


def sound_lock_group(meas, scope):
    """the sound lock (0x80142728) is two queues at this state: the registry queue boot_gfx creates and the host queue of nat_host.c. Every non-final
    file that takes it must move to the one native lock together, so they are one unit"""
    fl = sorted(p for p in scope if seed_of(p) != 'final' and SOUND_LOCK.search(meas[p]['blank']))
    return [tuple(fl)] if len(fl) > 1 else []


def components(meas, rows, scope):
    par = {}

    def find(x):
        while par.setdefault(x, x) != x:
            par[x] = par[par[x]]
            x = par[x]
        return x
    for x in rows:
        if x['typed_alternative'] or seed_of(x['file']) == 'final':
            continue                         # a typed interface exists (callers move one by one) or the callee is the address view itself
        for q in list(x['callers']) + list(x['registry_files']):
            if q in meas and seed_of(q) != 'final':
                par[find(x['file'])] = find(q)
    for grp in TOGETHER + sound_lock_group(meas, scope):
        for q in grp[1:]:
            if grp[0] in scope and q in scope:
                par[find(grp[0])] = find(q)
    comp = collections.defaultdict(list)
    for p in scope:
        comp[find(p)].append(p)
    return list(comp.values())


def make_lanes(meas, rows, nlanes):
    wt = {p: (1.0 if p in DELETED else weight(d['tot'])) + 8 * sum(1 for x in rows if x['file'] == p) for p, d in meas.items()}
    scope = {p for p, d in meas.items() if sum(d['tot'][c] for c in CATS) > 0 or any(x['file'] == p for x in rows)}
    atoms = []
    for c in components(meas, rows, scope):
        seeds = sorted({seed_of(p) for p in c if seed_of(p)})
        atoms.append({'files': sorted(c), 'w': sum(wt[p] for p in c), 'seeds': seeds})
    return wt, scope, atoms


def pack(atoms, wt, nlanes):
    """lane assembly (16 lanes): L01 the hub component (callee interfaces of many callers; it holds the boot kernel files through osPiStartDma, the
    sound lock users and the hub callees), L02 boot_pfs.c, L03 the other kernel-seed files (race_load group, audio_thread, small boot files,
    game/libultra) plus the ROM functions that have no C definition, L04 the display-list / Mac bridge / hand input lane (rdl_*, input, modes,
    gcb.c and the Swift files that name the removed paths), L05.. directory lanes in directory order, L16 the final lane"""
    avg = sum(a['w'] for a in atoms if 'final' not in a['seeds']) / (nlanes - 1)
    hub = [a for a in atoms if a['w'] > 2.5 * avg]
    rest = [a for a in atoms if a not in hub]
    final = [a for a in rest if 'final' in a['seeds']]
    pfs = [a for a in rest if a['files'] == ['game/boot/boot_pfs.c']]
    kernel = [a for a in rest if 'kernel' in a['seeds'] and 'final' not in a['seeds'] and a not in pfs]
    image = [a for a in rest if a not in final and (any(f in IMAGE_FILES for f in a['files']) or
                                                     ('handports' in a['seeds'] and 'kernel' not in a['seeds']))]
    free = [a for a in rest if a not in final and a not in kernel and a not in pfs and a not in image]
    lanes = []
    lanes.append({'theme': 'hub', 'atoms': hub})
    lanes.append({'theme': 'pfs', 'atoms': pfs})
    lanes.append({'theme': 'kernel', 'atoms': kernel})
    lanes.append({'theme': 'image', 'atoms': image})

    def key(a):
        d = a['files'][0].split('/')[1]
        return (DIR_ORDER.index(d) if d in DIR_ORDER else 99, a['files'][0])
    free.sort(key=key)
    nfree = nlanes - len(lanes) - 1
    target = sum(a['w'] for a in free) / nfree
    cur, cw = [], 0.0
    groups = []
    for a in free:
        if cur and cw + a['w'] / 2 > target and len(groups) < nfree - 1:
            groups.append(cur)
            cur, cw = [], 0.0
        cur.append(a)
        cw += a['w']
    groups.append(cur)
    for g in groups:
        lanes.append({'theme': 'dir', 'atoms': g})
    lanes.append({'theme': 'final', 'atoms': final})
    return lanes


# ------------------------------------------------------------------------------------------------------------ the report
def hits_section(meas):
    by_file, macro = [], []
    for p in sorted(meas):
        d = meas[p]
        t = d['tot']
        lines = {}
        for u in d['units']:
            lines.setdefault(u['name'], [u['start'], u['end']])
        fns = []
        for name, c in sorted(d['per'].items(), key=lambda kv: (lines.get(kv[0], [0])[0], kv[0])):
            if any(c[k] for k in CATS_REQUESTED):
                cc = d['per_code'].get(name, {})
                fns.append({'function': name, 'lines': lines.get(name), **{k: c[k] for k in CATS_REQUESTED if c[k]},
                            'code': {k: cc[k] for k in CATS_REQUESTED if cc.get(k)}})
        if any(t[k] for k in CATS_REQUESTED):
            by_file.append({'file': p, 'class': d['class'], **{k: t[k] for k in CATS_REQUESTED}, 'macrocall': t['macrocall'], 'bridge': t['bridge'],
                            'functions': fns})
        mf = [[name, c['macrocall']] for name, c in d['per'].items() if c['macrocall']]
        if mf:
            macro.append({'file': p, 'class': d['class'], 'macrocall': t['macrocall'], 'functions': sorted(mf, key=lambda x: -x[1])})
    return by_file, macro


def link_words(meas, top=400):
    cnt = collections.Counter()
    where = collections.defaultdict(set)
    rx = re.compile(r'\b(nat_map_host|nat_ptr\w*)\s*\(')
    for p, d in meas.items():
        b = d['blank']
        for m in rx.finditer(b):
            arg = split_top(call_args(b, m.end()))[0].strip()
            mm = re.findall(r'(?:\.|->)\s*(\w+)', arg)
            if mm:
                key = mm[-1]
            else:
                k = re.match(r'\w+', arg)
                key = k.group(0) if k else arg[:30]
            cnt[key] += 1
            where[key].add(p)
    return [{'member': k, 'sites': n, 'files': len(where[k])} for k, n in cnt.most_common(top)], sum(cnt.values())


NODEF_CLASS = {'__udivdi3': 'c-operator', '__ashldi3': 'c-operator', '__muldi3': 'c-operator', '__floatundisf': 'c-operator'}


def nodef_rows(rom):
    out = []
    for r in rom['live_without_registration']:
        if r['inside_parent']:
            kind = 'inside-parent'
            note = 'its C is inside the definition of the parent function (tools/coverage/data/shipped.tsv REVIEWED_INSIDE)'
        elif r['name'] in NODEF_CLASS:
            kind = 'c-operator'
            note = 'compiler support routine: the native build uses the C operator, no function is needed (decision row in design_decisions.tsv)'
        elif r['mentioned_in'] and all(f.startswith(('game/boot/', 'game/runtime/shims/')) for f in r['mentioned_in']):
            kind = 'folded'
            note = 'its address or name is cited only by the hand kernel / shim sources: its work is inside another function there; give it its own typed C definition'
        else:
            kind = 'write'
            note = 'no C anywhere: write it in C from the ROM disassembly (tools/dc), typed over the platform state of nat_platform.h'
        out.append({**r, 'disposition': kind, 'note': note})
    return out


COMMON_RULES = [
    'Code phase: write all the code first; the only check is that the game library, the native library and the runner link build (-j2, build dir /tmp/<branch>, deleted afterwards) and that files including native/types.h pass -fsyntax-only. No diffcheck, mutation, G-ram, run_all.sh, playthrough or other suites until the Test phase.',
    'The code must be behaviour-identical to the original: it is verified per function at the end.',
    'End state per function: native structs, typed pointers, real locals, structured control flow; no pp_ld_* / pp_st_* / pp_p / pp_copy / pp_zero, no nat_mem_*, no registry call (pp_call_*, CI/CV, rom_* macros, fe_t3_*), no read of gc_rdram or the residue image.',
    'A callee whose interface takes or returns an N64 address gets a typed native interface in the lane that owns it and every caller in that lane changes with it (the `iface` rows with an empty typed_alternative are inside one lane with all their callers; rows with a typed_alternative are replaced by that function at each caller, and the old callee is deleted by the final lane).',
    'rushtherock is names and facts only; never commit ROM-derived data; no downloads, no push; no sub-agents; commit often; no attribution lines.',
]

LEFT_MAP = [
    ('addr outside the test class that is game/boot (boot_pfs, boot_inflate, boot_spine, boot_os, boot_libultra, boot_online): the kernel, boot spine, PFS and inflate emulation on kernel objects at fixed addresses; nat_platform.c defines the same names as core/os_shim.c and is not linked',
     'L01 holds boot_os, boot_libultra, boot_spine, boot_inflate, boot_online, boot_gfx, boot_res, boot_sched (typed OSMesgQueue / OSThread / OSPiHandle objects of nat_platform.h, typed spec roots for the kernel objects); L02 boot_pfs.c; L03 the ROM functions that have no C definition (game/libultra); L16 deletes core/os_shim.c and runtime/shims and links nat_platform.c'),
    ('addr in race_load.c: the loader words (setup-done byte 0x80143A10, ghost header and list tables) have no spec root or record type, and no typed res_request',
     'L03 (race_load.c with res_chunks_init.c and res_slot_fixup.c): spec roots and record types, then native members'),
    ('addr that is the view itself (pp_rt.h, shims.c, core.c, native_ser.c, state.h, records.h, about 40 files with a few hits)',
     'every lane removes its own uses; L16 deletes the view after every other lane (core/core.c, runtime/pp_rt.h, native/native_ser.c address functions, state.h, records.h, shims.c, the residue, gc_mem_ops, nat_attach / nat_boot_import as address space)'),
    ('dispatch: 709 of the 809 are the macro definitions of rom_calls.h; 866+ files include rom_calls.h',
     'each lane replaces the registry macro sites and literal pp_call sites of its files by direct calls (hits.macro_sites_by_file); L16 deletes rom_calls.h, records.h, state.h, registry_prod.c, pp_registry.c, hand_*.c, pp_call_*'),
    ('image: the display-list reader (rdl*.h, rdl_live.c, rdl_interp.c) needs a native display-list input and a change to gcb.c and the Swift renderer; the rest is core, native_ser.c, pp_registry.c and the battle / track memory mirrors',
     'L04 (rdl_*, gcb.c, GameCore / Game / SelfTest / GameCoreTests.swift, RenderHLE); the battle / track mirrors are in the directory lanes that hold battle/ and track/; core, native_ser.c, pp_registry.c in L16'),
    ('The sound lock (0x80142728) is split across two queues: the registry queue boot_gfx creates and the host queue of the audio files and NAT_LOCK_SOUND',
     'L01 holds every non-final file that takes the lock (`sound_lock.files`); they use NAT_LOCK_SOUND only and boot_gfx stops creating the registry queue'),
    ('converted.tsv, callee_interfaces.tsv, schedule.* (they depend on the Test phase; the tools give nonsense at this state)', 'the Test phase after every lane is merged'),
    ('The oracle registries under game/tests and game/physics/test (their own pp_registry_count, phys_phase_* signatures) and tools/objects/mutants.sh are not rebuilt', 'L16 (`extra_files`)'),
    ('The legacy gcb_step(GCB_STEP_INPUT) path of the Mac bridge no longer injects host pads (no pad_read stage); GameCore.swift and SelfTest.swift still mention useHandPhysics, a no-op',
     'L04 (gcb.c pad_read stage, the removal of GCB_STEP_HANDPHYS / useHandPhysics in the four Swift files)'),
    ('A registry call to an address with no registration: crash_detect 0x800E0B20 (called as rom_crash_detect from physics/sym.c) has C (crash/crash_detect.c) and no pp_info / registry entry since L15 removed it; the macro runs the loud stub and returns 0',
     'the lane that holds physics/sym.c replaces the call by crash_detect(car) (`rom.reached_without_any_registration`)'),
]


def unserved_detail(rom, meas, lane_of):
    """the addresses that game code reaches (macro, literal, computed or observed) and that no registration serves: a call to such an address
    runs the loud stub (returns 0). Each with its C definition by name, if the ROM name has one, and its call sites"""
    out = []
    mac_by_addr = collections.defaultdict(list)
    for mname, (a, lab) in rom['macro_map'].items():
        mac_by_addr[a].append(mname)
    names = {int(r['addr'], 16): r['name'] for r in csv.DictReader(open('tools/coverage/data/functions.csv'))}
    for a in rom['reached_unserved']:
        nm = names.get(a)
        sites = []
        for m in mac_by_addr.get(a, []):
            rx = re.compile(r'(?<![\w.>#])' + re.escape(m) + r'\s*\(')
            for p, d in meas.items():
                if p.endswith('runtime/rom_calls.h'):
                    continue
                for ln, line in enumerate(d['blank'].split('\n'), 1):
                    if rx.search(line) and not re.match(r'\s*#\s*(define|undef)', line):
                        sites.append('%s:%d' % (p, ln))
        defs = []
        if nm:
            for p, d in meas.items():
                for u in d['units']:
                    if u['kind'] == 'func' and u['name'] == nm:
                        defs.append('%s:%d' % (p, u['start']))
        out.append({'address': '0x%08X' % a, 'name': nm, 'c_definitions': defs, 'macro_call_sites': sites, 'computed': rom['reached'][a]['computed'],
                    'observed_calls': rom['reached'][a]['observed_calls'], 'lanes_of_sites': sorted({lane_of.get(s.rsplit(':', 1)[0]) for s in sites} - {None}),
                    'fix': 'give the function its registry entry (pp_info / thunk) or, with the registry removed, call it directly: %s' % (nm or '?')})
    return out


def outside_game():
    """the audit patterns over the app bridge sources outside game/ (the Mac bridge reads and writes the memory image directly)"""
    out = []
    for p in ('Rush2049-Mac/Sources/GameCoreBridge/gcb.c', 'Rush2049-Mac/Sources/GameCoreBridge/gcb_unlock_all.h'):
        if not os.path.exists(p):
            continue
        t = open(p, errors='replace').read()
        c = {cat: len(E.PAT[cat].findall(t)) for cat in ('addr', 'cpu', 'dispatch', 'image', 'bridge') if cat in E.PAT}
        c['gc_rdram_lines'] = sum(1 for l in t.split('\n') if 'gc_rdram' in l)
        out.append({'file': p, **c})
    return out


def residual_stubs(meas, lane_of):
    """loud-stub sites in production sources: GC_STUB, the 'STUB:' prints, unwired hooks"""
    rx = re.compile(r'GC_STUB\s*\(|"STUB:|gc_stub_note\s*\(|not decompiled|not wired')
    out = []
    for p, d in sorted(meas.items()):
        if d['class'] == 'test':
            continue
        for ln, line in enumerate(d['text'].split('\n'), 1):
            st = line.strip()
            if rx.search(line) and not st.startswith(('*', '/*', '//')) and p not in ('game/core/core.c', 'game/core/core.h', 'game/runtime/pp_fallback_stub.c'):
                out.append({'file': p, 'line': ln, 'class': d['class'], 'compiled': p in E.PROD, 'lane': lane_of.get(p), 'text': st[:160]})
    return out


def build(args):
    files = load_files()
    meas = measure(files)
    rom = rom_section(files, meas)
    rows = iface_section(meas, rom)
    wt, scope, atoms = make_lanes(meas, rows, args.lanes)
    lanes = pack(atoms, wt, args.lanes)
    import io, contextlib
    buf = io.StringIO()
    argv = sys.argv
    sys.argv = ['end_state_audit.py', '.']
    with contextlib.redirect_stdout(buf):
        E.main()
    sys.argv = argv
    audit_text = buf.getvalue()
    summary = json.load(open(os.path.join(HERE, 'audit_summary.json')))
    by_file, macro = hits_section(meas)
    lw, lw_total = link_words(meas)
    nodef = nodef_rows(rom)
    lane_of = {}
    out_lanes = []
    for i, l in enumerate(lanes, 1):
        for a in l['atoms']:
            for p in a['files']:
                lane_of[p] = 'L%02d' % i
    for i, l in enumerate(lanes, 1):
        lid = 'L%02d' % i
        fl = sorted(p for a in l['atoms'] for p in a['files'])
        tot = collections.Counter()
        for p in fl:
            tot.update(meas[p]['tot'])
        frows = []
        for p in fl:
            t = meas[p]['tot']
            frows.append({'file': p, 'class': meas[p]['class'], 'weight': round(wt[p], 1), **{k: t[k] for k in CATS}, 'iface_callees': sum(1 for x in rows if x['file'] == p)})
        ic = []
        for x in rows:
            if lane_of.get(x['file']) == lid:
                allc = set(x['callers']) | set(x['registry_files'])
                ic.append({**{k: x[k] for k in ('function', 'file', 'params', 'returns_address', 'ret', 'rom_name', 'rom_address', 'typed_alternative', 'registry_sites')},
                           'callers': x['callers'] if len(x['callers']) <= 40 else {'files': len(x['callers']), 'sites': sum(x['callers'].values())},
                           'registry_files': len(x['registry_files']),
                           'callers_outside_lane': sorted(q for q in allc if q in lane_of and lane_of[q] != lid and seed_of(q) != 'final')[:20] if (not x['typed_alternative'] and l['theme'] != 'final') else []})
        out_lanes.append({'id': lid, 'theme': l['theme'], 'weight': round(sum(wt[p] for p in fl), 1), 'file_count': len(fl), 'totals': {k: tot[k] for k in CATS},
                          'files': frows, 'iface_callees': ic})
    # descriptions
    for ln in out_lanes:
        dirs = collections.Counter(f['file'].split('/')[1] for f in ln['files'])
        ln['directories'] = dict(dirs.most_common())
        t = ln['totals']
        ln['tasks'] = [
            'Convert every function of `hits.by_file` in these files (addr %d, dispatch %d, image %d): native structs, typed pointers, real locals; no pp_ld_/pp_st_/pp_copy/pp_zero/pp_p, no nat_mem_*, no read of the residue image.' % (t['addr'], t['dispatch'], t['image']),
            'Replace the %d registry macro sites (rom_calls.h macros) and every literal pp_call_* / CI / CV site in these files by direct calls with typed arguments.' % t['macrocall'],
            'Retype the u32 link words behind the %d bridge sites (nat_map_host / nat_map_n64 / nat_local_* / nb_* / lk_*): the members of `link_words` used in these files become typed pointers in heap_types.spec; the sites vanish.' % t['bridge'],
            'The %d address-interface callees listed in `iface_callees` get typed interfaces; the callers of those without a typed alternative are all in this lane.' % len(ln['iface_callees']),
        ]
    kernel = [ln for ln in out_lanes if ln['theme'] == 'kernel'][0]
    nwrite = sum(1 for r in nodef if r['disposition'] in ('write', 'folded'))
    kernel['no_c_functions'] = [r['addr'] + ' ' + r['name'] + ' (' + r['disposition'] + ')' for r in nodef if r['disposition'] in ('write', 'folded', 'c-operator')]
    kernel['weight'] = round(kernel['weight'] + 8 * nwrite, 1)
    kernel['weight_note'] = 'file weight + 8 per function to write (%d)' % nwrite
    kernel['tasks'] += [
        'Write the %d ROM functions that have no C definition (`rom.no_c_definition`, dispositions write and folded: the libultra / libgcc routines of the kernel: dispatcher, thread queues, SP / PI / SI device access, TLB, cause / status registers) in C from the ROM disassembly (tools/dc), end-state style, typed over the OSThread / OSMesgQueue / OSPiHandle state of nat_platform.h, in new files under game/libultra/; record the %d compiler-support rows (__udivdi3, __ashldi3, __muldi3, __floatundisf: the C operator) as decisions in design_decisions.tsv.' % (nwrite, sum(1 for r in nodef if r['disposition'] == 'c-operator')),
        'race_load.c: the loader words (setup-done byte at 0x80143A10, the ghost header and list tables) and the typed res_request get spec roots and record types in heap_types.spec; race_load, res_chunks_init and res_slot_fixup read them as native members.',
        'audio_thread.c and sound_cmd_thread.c: the audio thread and the sound command thread run on typed OSThread / OSMesgQueue objects; the task hand-off is nat_audio_task_submit.',
    ]
    pfs = [ln for ln in out_lanes if ln['theme'] == 'pfs'][0]
    pfs['tasks'] += ['boot_pfs.c (186 address uses, 34 interface callees: m_copy, m_zero, pf_ram_read, pf_rw_inode ...): the Controller Pak file system works on the typed OSPfs, OSPfsState and the 32 KB pak image of nat_platform.h; every pf_* function takes OSPfs * / typed buffers; the registry entries of the osPfs* functions (pf_allocate_file, pf_delete_file, pf_file_state, pf_free_blocks, pf_init_pak, pf_motor_*, pf_read_write_file, pf_repair_id) are replaced by the typed osPfs* functions that nat_platform.c defines, and their callers (save/pak_*) switch to them.']
    image = [ln for ln in out_lanes if ln['theme'] == 'image'][0]
    image['extra_files'] = EXTRA_FILES['image']
    image['tasks'] += [
        'Display-list reader (rdl_live.c, rdl_interp.c, rdl_tmem.c, rdl_blend.c, rdl_driver.c, rdl*.h): reads a native display-list command array (GBI commands as native structs) instead of an RDRAM image; `Rush2049-Mac/Sources/GameCoreBridge/gcb.c` hands the renderer that array (gcb_hle_build / gcb_hle_build_ex take the array, not an 8 MB copy) and the Swift renderer (RenderHLE) reads it.',
        'Hand input and modes (input/, modes/): pad state is a native PadState; `gcb_step(GCB_STEP_INPUT)` gets a pad_read stage that injects the host pads (the host input of the Mac bridge lost it when the hand input port was removed); GCB_STEP_HANDPHYS and `useHandPhysics` (GameCore.swift, Game.swift, SelfTest.swift, GameCoreTests.swift) are removed with the hand physics ports; modes/stunt.c and modes/pak.c are not built: delete them or move them under modes/test/.',
        'The audio sink: gcb.c registers nat_audio_set_sink so the mixer reads the native AudioBlocks that hw_task_submit hands to nat_audio_task_submit (gc_mixer_render_task of audio/mixer.c, audio_out.c is in the lane that holds those two files).',
    ]
    hub = [ln for ln in out_lanes if ln['theme'] == 'hub']
    sl = sound_lock_group(meas, scope)
    sound_lock_files = list(sl[0]) if sl else []
    boot_all = sum(d['tot']['addr'] for p, d in meas.items() if p.startswith('game/boot/'))
    boot_hub = sum(meas[f['file']]['tot']['addr'] for ln in hub for f in ln['files'] if f['file'].startswith('game/boot/'))
    for ln in hub:
        ln['tasks'] += ['Hub callees (no typed alternative, many callers): %s. Each gets a typed interface (pointers / records instead of N64 address words) and all its callers change in this lane.' % ', '.join(sorted({x['function'] for x in ln['iface_callees'] if (x['callers']['files'] if 'sites' in x['callers'] and 'files' in x['callers'] else len(x['callers'])) > 8})),
                         'Sound lock (0x80142728): the registry queue boot_gfx creates and the host queue of nat_host.c are two queues; all %d files that take it (listed in `sound_lock.files`) are in this lane and use nat_lock_take / nat_lock_give(NAT_LOCK_SOUND) only; boot_gfx stops creating the registry queue.' % len(sound_lock_files),
                         'Boot kernel files in this lane (boot_os, boot_libultra, boot_spine, boot_inflate, boot_online, boot_gfx, boot_res, boot_sched, boot_vi ...; %d of the %d address uses of game/boot): the queues, threads, timers and the PI device are the typed objects of nat_platform.h (osCreateThread, osSendMesg, osRecvMesg, osCreateMesgQueue, osSetTimer ...); osPiStartDma and the PI reads of inflate_io_wait.c, dma_list_next.c and boot_inflate.c are replaced by the typed resource loaders of nat_res.h (nat_res_fill / nat_res_decode); boot_os.c / core/os_shim.c are then unreferenced for the final lane to delete.' % (boot_hub, boot_all)]
    final = [ln for ln in out_lanes if ln['theme'] == 'final'][0]
    final['after'] = [ln['id'] for ln in out_lanes if ln is not final]
    final['extra_files'] = EXTRA_FILES['final']
    final['tasks'] += [
        'Rebuild the oracle registries against the final signatures (`extra_files`: game/tests/*/registry*.c and their drivers, game/physics/test/oracle_physai.c with its phys_phase_* signatures, game/runtime/test/oracle.c) and tools/objects/mutants.sh; they are test-class and are not part of the audit.',
        'Runs after every other lane is merged. Delete the address view (core/core.c accessors, runtime/pp_rt.h pp_ld_/pp_st_/pp_p/pp_copy/pp_zero, native/native_ser.c nat_mem_* / nat_attach / nat_boot_import as address space / the residue / gc_mem_ops), the registry (runtime/rom_calls.h, records.h, state.h, registry_prod.c, pp_registry.c, hand_adapters.c, hand_discovered.c, pp_fallback_stub.c, the adapter lanes), core/os_shim.c and runtime/shims (link nat_platform.c in the game library), and every bridge helper no caller uses any more (nat_map_*, nat_local_*, nb_*, lk_*).',
        'Image consumers in core and the runtime (core/core.c gc_mixer_render_task, os_shim.c, pp_registry.c, native_ser.c residue): the mixer reads the native AudioBlocks that hw_task_submit hands to nat_audio_task_submit (the sink is registered by gcb.c in L04).',
    ]
    for ln in out_lanes:
        ln.setdefault('after', [])
    fault_files = ['game/race/race.c', 'game/audio/gate_cross_indices_update.c', 'game/audio/road_data_load.c']
    iface_names = {(x['rom_address']) for x in rows if x['rom_address'] and seed_of(x['file']) != 'final'}
    reg_calls = []
    mac_by_addr = collections.defaultdict(list)
    for mname, (a, lab) in rom['macro_map'].items():
        mac_by_addr[a].append(mname)
    for a, r in sorted(rom['reached'].items()):
        if r['macro_sites'] or r['literal_sites']:
            served_by = sorted(rom['served'].get(a, []))
            reg_calls.append({'address': '0x%08X' % a, 'macros': sorted(mac_by_addr.get(a, [])), 'macro_sites': r['macro_sites'], 'literal_sites': r['literal_sites'],
                              'caller_files': len(r['files']), 'served_by': served_by[:3],
                              'callee_interface': 'address' if '0x%08X' % a in iface_names or served_by == [SHIMS] else 'typed-or-unclassified'})
    titles = {'hub': 'hub callees (typed interfaces for callees with many callers), the sound lock, the boot kernel files, and all their callers',
              'pfs': 'Controller Pak file system (boot_pfs.c) onto the typed OSPfs',
              'kernel': 'race_load / audio threads / small boot files onto the platform layer; ROM functions that have no C definition',
              'image': 'display-list reader, Mac bridge (gcb.c, Swift), hand input and modes',
              'final': 'address view, registry and platform link-in removal (after every other lane)'}
    for ln in out_lanes:
        dirs = ', '.join(list(ln['directories'])[:4])
        ln['title'] = titles.get(ln['theme']) or ('files of %s' % dirs)
    plan = {
        'branch': 'native/rest3-plan', 'base': 'native/rest2 fb8e0cac72dc93f1efb2768f48ea92ae635e8319',
        'scope': 'every non-test, non-generated source of game/ (classes prod, header, other, runtime-other of tools/native/end_state_audit.py)',
        'common_rules': COMMON_RULES,
        'audit': {'table': audit_text.split('\n\n')[0], 'by_directory': audit_text.split('\n\n')[1] if '\n\n' in audit_text else '', 'by_class': summary,
                  'classification_fix': 'end_state_audit.py classed compiled sources named *_check.c as test (road_node_walk_check.c, voice_playing_check.c, race_car_reset_check.c, player_conditional_check.c, race_all_finished_check.c); a compiled source is now prod whatever its name. addr, cpu, dispatch and image did not change; bridge, lit, name and macrocall of prod gained those files'},
        'hits': {'by_file': by_file, 'macro_sites_by_file': macro,
                 'note': 'addr / cpu / dispatch / image per file and function with the audit patterns on raw lines (the totals equal the audit table); `code` is the same count with comments and string literals blanked. cpu is 0 in every non-test class. dispatch of game/runtime/rom_calls.h (1,200) is its macro definitions.'},
        'rom': {'served_addresses': len(rom['served']), 'reached_addresses': len(rom['reached']),
                'reached_without_any_registration': unserved_detail(rom, meas, lane_of),
                'computed_call_sites': rom['computed_sites'],
                'shim_only_entries': [{'address': '0x%08X' % a, **v} for a, v in sorted(rom['shim'].items()) if not any(f != SHIMS for f in rom['served'][a])],
                'inventory': rom['inventory'], 'dead': rom['dead'], 'live': rom['live'],
                'no_c_definition': {'count': sum(1 for r in nodef if r['disposition'] in ('write', 'folded', 'c-operator')),
                                    'inside_parent': sum(1 for r in nodef if r['disposition'] == 'inside-parent'),
                                    'by_disposition': dict(collections.Counter(r['disposition'] for r in nodef)), 'functions': nodef,
                                    'reached_through_registry_or_address': sum(1 for r in nodef if r['reached_by_game_code'])},
                'method': 'reached = rom_calls.h macros used by non-test code + literal addresses of pp_call_* / CI / CV / fe_t3_* + static targets of the computed calls (dispatch_targets.tsv, dispatch_sites.tsv) + targets observed in the 22 sessions (callgraph_dynamic.tsv); served = PPPortInfo registrations of non-test code + the shim table; no_c_definition = live functions of tools/coverage/data/functions.csv (minus dead.tsv) that no registration serves'},
        'iface': {'method': 'integer parameters used as addresses (first argument of pp_ld_*/pp_st_*/pp_p/nat_map_host/nat_mem_*/gc_r*/gc_w* and the local accessor macros built on them, or passed bare to such a parameter), integer returns of nat_map_n64 / nat_alias_n64 / nat_obj_n64 / nat_local_addr; callers = direct calls by name + the registry macro / literal call files of the ROM address',
                  'callees': [{**x, 'lane': lane_of.get(x['file'])} for x in rows if seed_of(x['file']) != 'final'],
                  'address_view_primitives': [{'function': x['function'], 'file': x['file'], 'caller_files': len(x['callers']), 'caller_sites': sum(x['callers'].values())} for x in rows if seed_of(x['file']) == 'final']},
        'registry': {'macros_defined': len(rom['macro_map']), 'macro_sites': sum(r['macro_sites'] for r in reg_calls), 'literal_sites': sum(r['literal_sites'] for r in reg_calls),
                     'callees': len(reg_calls), 'by_callee': reg_calls},
        'link_words': {'sites': lw_total, 'by_member': lw},
        'lanes': out_lanes,
        'left_items': [{'item': a, 'plan': b} for a, b in LEFT_MAP],
        'sound_lock': {'files': sound_lock_files, 'lane': sorted({lane_of.get(f) for f in sound_lock_files})},
        'residual_stubs': residual_stubs(meas, lane_of),
        'outside_game': outside_game(),
        'fault_lane': {'fault': 'race.txt dies in fe_track_venue_models -> road_data_load -> gate_cross_indices_update -> race_road_length: native array index out of range 492',
                       'files': {f: lane_of.get(f) for f in fault_files}},
    }
    return plan, audit_text, lanes, lane_of


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--lanes', type=int, default=16)
    ap.add_argument('--root')
    ap.add_argument('--out', default='tools/native/rest3_plan.json')
    args = ap.parse_args()
    plan, audit_text, lanes, lane_of = build(args)
    json.dump(plan, open(args.out, 'w'), indent=1)
    print(audit_text)
    r = plan['rom']
    print('rom: served %d, reached %d, reached without registration %d; live %d, no C definition %s, inside parent %d, reached by game code %d' % (
        r['served_addresses'], r['reached_addresses'], len(r['reached_without_any_registration']), r['live'], r['no_c_definition']['by_disposition'],
        r['no_c_definition']['inside_parent'], r['no_c_definition']['reached_through_registry_or_address']))
    print('iface callees: %d (typed alternative: %d), address-view primitives: %d, link-word sites: %d' % (
        len(plan['iface']['callees']), sum(1 for x in plan['iface']['callees'] if x['typed_alternative']), len(plan['iface']['address_view_primitives']), plan['link_words']['sites']))
    for ln in plan['lanes']:
        print(ln['id'], ln['theme'], ln['file_count'], ln['weight'], ln['directories'] if len(ln['directories']) < 6 else dict(list(ln['directories'].items())[:5]), ln['totals'])


if __name__ == '__main__':
    main()
