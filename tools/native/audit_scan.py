#!/usr/bin/env python3
"""tools/native/audit_scan.py -- static scan of the lane-D slice for dependence on N64 addresses / the memory image.

Output: candidate rows, TSV, one per source line and detector:
  file  func  rom  line  cat  sub  snippet  prod
Categories (see tools/native/address_audit_d.md):
  AV address used as a value      PA pointer arithmetic beyond field access   OR out-of-record access
  TP type punning / byte order    PC prior memory contents                    DM DMA / cache / segment table
The scan is lexical: comments and string literals are blanked, functions are split by brace depth, a variable is a
"pointer variable" of a function when it is the base of a load/store address there.  The joins with the traces and the
manual review are in audit_build.py.  Nothing here modifies game/.

  python3 tools/native/audit_scan.py [--out FILE]"""
import os, re, sys, collections
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
G = os.path.join(ROOT, 'game')
sys.path.insert(0, HERE)
import audit_files

ADDRLIT = re.compile(r'\b0x(80[0-9A-Fa-f]{6})u?\b')
DECLIT = re.compile(r'\b(2[0-9]{9}|21[0-9]{8})u?\b')           # 0x80000000..0x80FFFFFF in decimal (generated code)
ACC_RE = re.compile(r'\b(?:pp_ld_(?:u8|s8|u16|s16|u32|s32|u64|s64|f32|f64)|pp_st_(?:u8|s8|u16|s16|u32|s32|u64|s64|f32|f64)'
                    r'|(?:LD|ST|LDR|STR|LDA|STA|LDR_IX|STR_IX|BU8|BS8|BU16|BS16|BU32|BS32|BF32|WU8|WU16|WU32|WF32|WS16|WS32|WS8'
                    r'|gc_r8|gc_r16|gc_r32|gc_w8|gc_w16|gc_w32|gc_rf|gc_wf))\s*\(')
SKIP_ID = {'_fp', 'fp', 'sp', 'a0', 'a1', 'a2', 'a3', 'pp_sp'}


def strip(src):
    out, i, n = [], 0, len(src)
    while i < n:
        c = src[i]
        if src.startswith('/*', i):
            j = src.find('*/', i + 2)
            j = n if j < 0 else j + 2
            out.append(re.sub(r'[^\n]', ' ', src[i:j])); i = j
        elif src.startswith('//', i):
            j = src.find('\n', i)
            j = n if j < 0 else j
            out.append(' ' * (j - i)); i = j
        elif c in '"\'':
            j = i + 1
            while j < n and src[j] != c and src[j] != '\n':
                j += 2 if src[j] == '\\' else 1
            out.append(c + ' ' * max(0, j - i - 1) + (c if j < n and src[j] == c else '')); i = j + 1
        else:
            out.append(c); i += 1
    return ''.join(out)


def split_functions(code):
    """[(name, first_line, last_line)] (1-based) by brace depth; '#define' macros that hold an accessor become
    ('macro NAME', ...)"""
    lines = code.split('\n')
    res = []
    depth = 0
    sig = []
    cur = None
    i = 0
    while i < len(lines):
        ln = lines[i]
        s = ln.strip()
        if depth == 0 and s.startswith('#'):
            j = i
            full = ln
            while full.rstrip().endswith('\\') and j + 1 < len(lines):
                j += 1
                full += '\n' + lines[j]
            m = re.match(r'\s*#\s*define\s+(\w+)', full)
            if m and ACC_RE.search(full):
                res.append(('macro ' + m.group(1), i + 1, j + 1))
            i = j + 1
            sig = []
            continue
        for k, ch in enumerate(ln):
            if ch == '{':
                if depth == 0:
                    head = ' '.join(sig) + ' ' + ln[:k]
                    m = re.findall(r'(\w+)\s*\([^;{}]*\)\s*$', head.strip())
                    nm = m[-1] if m else '?'
                    cur = [nm, (i + 1 - len(sig)) if sig else i + 1, None]
                depth += 1
            elif ch == '}':
                depth -= 1
                if depth == 0 and cur:
                    cur[2] = i + 1
                    res.append(tuple(cur)); cur = None; sig = []
        if depth == 0 and cur is None:
            if s.endswith(';') or s == '' or s.endswith('}'):
                sig = []
            else:
                sig.append(ln)
        i += 1
    return res


def rom_of(raw_lines, first, name, info):
    """ROM address of a function: pp_info_<n> table, else the nearest '@ 0x...' comment above, else None"""
    base = name[3:] if name.startswith('pp_') else name
    if base in info:
        return info[base]
    for k in range(first - 2, max(first - 6, -1), -1):
        m = re.search(r'@\s*(0x[0-9A-Fa-f]{8})', raw_lines[k])
        if m:
            return m.group(1).upper().replace('0X', '0x')
    return ''


def load_manifest():
    d = {}
    for l in open(G + '/runtime/manifest.tsv').read().split('\n')[1:]:
        f = l.split('\t')
        if len(f) > 2:
            d[int(f[0], 16)] = f[1]
    return d


def matching_paren(t, i):
    depth = 0
    while i < len(t):
        if t[i] == '(':
            depth += 1
        elif t[i] == ')':
            depth -= 1
            if depth == 0:
                return i
        i += 1
    return len(t) - 1


def acc_args(text):
    """[(accessor, first_arg_text, is_store, args_all)] over the text"""
    out = []
    for m in ACC_RE.finditer(text):
        e = matching_paren(text, m.end() - 1)
        inner = text[m.end():e]
        depth, a, args = 0, '', []
        for ch in inner:
            if ch in '([': depth += 1
            elif ch in ')]': depth -= 1
            if ch == ',' and depth == 0:
                args.append(a); a = ''
            else:
                a += ch
        args.append(a)
        nm = text[m.start():m.end() - 1].strip()
        out.append((nm, args[0].strip(), bool(re.match(r'(pp_st_|ST$|STR|STA|W|gc_w)', nm)), args))
    return out


def base_ident(addr):
    """leading variable of an address expression: 'obj + 496' -> obj, '(p + 4)' -> p, '0x8014...' -> None"""
    a = addr.strip()
    while a.startswith('(') and matching_paren(a, 0) == len(a) - 1:
        a = a[1:-1].strip()
    m = re.match(r'\(?\s*(?:\(u32\)\s*)?([A-Za-z_]\w*)\b(?!\s*\()', a)
    if m and not m.group(1).isupper() and m.group(1) not in SKIP_ID and not m.group(1).startswith(('PP_', 'u32', 's32')):
        return m.group(1)
    return None


FLAGGY = re.compile(r'\.w[01]\b|\.words\b|Gfx\b|G_[A-Z]|dl_|gfx')


class Scan:
    def __init__(self):
        self.rows = []
        self.manifest = load_manifest()
        self.fn_addrs = set(self.manifest)
        self.classes = {}

    def add(self, f, fn, rom, line, cat, sub, snip):
        self.rows.append((f, fn, rom, line, cat, sub, re.sub(r'\s+', ' ', snip).strip()[:170], self.classes.get(f, '?')))

    def scan_file(self, rel):
        path = G + '/' + rel
        raw = open(path, errors='replace').read()
        raw_lines = raw.split('\n')
        code = strip(raw)
        clines = code.split('\n')
        info = dict((m.group(1), m.group(2)) for m in re.finditer(r'pp_info_(\w+)\s*=\s*\{\s*"[^"]*"\s*,\s*(0x[0-9A-Fa-f]+)u?', raw))
        for fname, a, b in split_functions(code):
            if fname.startswith('pp_thunk_'):
                continue
            body = clines[a - 1:b]
            rom = rom_of(raw_lines, a, fname, info)
            self.scan_func(rel, fname, rom, a, body)

    def scan_func(self, rel, fname, rom, first, body):
        text = '\n'.join(body)
        # ---- pointer variables: the bases of load/store addresses of the function
        ptrs = set()
        accs = acc_args(text)
        for nm, a0, st, args in accs:
            b = base_ident(a0)
            if b:
                ptrs.add(b)
        ptrs -= {'i', 'j', 'k', 'n', 'idx', 'count', 'len', 'size', 'v', 'val', 'value', 'x', 'y', 'w', 'h', 'r', 'g', 'c', 'ch'}
        for li, ln in enumerate(body):
            lno = first + li
            if not ln.strip():
                continue
            self.line_detect(rel, fname, rom, lno, ln, ptrs)

    def line_detect(self, rel, fn, rom, lno, ln, ptrs):
        add = lambda cat, sub: self.add(rel, fn, rom, lno, cat, sub, ln)
        dlline = bool(FLAGGY.search(ln))
        isdef = ln.lstrip().startswith('#define') or ln.lstrip().startswith('static inline')
        # ---------- PA: masks, rounding, segment split
        if re.search(r'0x1FFFFFFFu?\b|\b536870911u?\b', ln):
            add('PA', 'PA1 kseg_phys_mask')
        if re.search(r'0xA0000000u?\b|\b2684354560u?\b', ln):
            add('PA', 'PA2 kseg1_uncached_alias')
        if re.search(r'(?<![\w.])(?:\|\s*0x80000000u?\b|0x80000000u?\s*\|)', ln) and not dlline:
            add('PA', 'PA3 kseg0_set')
        m = re.search(r'\(\s*([^()]*?)\s*\+\s*(\d+)u?\s*\)\s*&\s*(?:\(u32\))?~\s*\(?(\d+)u?\)?', ln)
        if m and m.group(2) == m.group(3) and int(m.group(2)) in (3, 7, 15, 31, 63):
            add('PA', 'PA4 round_up_to_%d' % (int(m.group(2)) + 1))
        elif re.search(r'&\s*~\s*(?:3|7|15|31|63)u?\b', ln) and (set(IDS(ln)) & (ptrs | {'addr', 'ptr', 'sp', 'buf', 'dst', 'src', 'p'})):
            add('PA', 'PA4 align_down')
        if re.search(r'\b(\w+)\s*&\s*(?:0x)?(?:1F|F|7|3|31|15)u?\s*\)?\s*(?:==|!=)\s*0', ln) and (set(IDS(ln)) & (ptrs | {'addr', 'ptr', 'buf', 'dst', 'src'})):
            add('PA', 'PA4 alignment_test')
        if re.search(r'&\s*(?:0x00FFFFFF|0xFFFFFF|16777215)u?\b', ln) and not dlline and re.search(r'seg|addr|ptr|off|base|img|\bw1\b|tex', ln, re.I):
            add('PA', 'PA7 segment_offset_mask')
        # ---------- AV: addresses as values
        ctxs = collections.OrderedDict()
        for m in ADDRLIT.finditer(ln):
            val = int('0x' + m.group(1), 16)
            pre = ln[:m.start()]
            post = ln[m.end():]
            if re.search(r'(?:pp_ld_\w+|pp_st_\w+|\bLD|\bST|\bLDR|\bSTR|\bBU\d+|\bBS\d+|\bBF32|\bWU\d+|\bWF32|\bWS\d+|\bgc_[rw]\w*)\s*\(\s*$', pre):
                continue                                              # the address of a named object, accessed directly
            if re.search(r'^\s*(?:\*|PPPortInfo|const\s+PPPortInfo|static\s+const\s+PPPortInfo)', ln) or 'pp_info_' in ln or 'PP_OVL' in ln or 'PPPortInfo' in ln:
                continue
            if isdef and not re.search(r'\b(?:ADDR|BASE|TAB|TABLE|_A_|_G_)\w*', ln):
                pass
            code = val in self.fn_addrs
            callt = bool(re.search(r'\b(?:ext_call\w*|bx_ext_invoke|pp_call\w*|call\d?|callf\d?|CALL\w*|CI|CV|CF|H|pl_snd|dm_call_hook|call_hook|osCreateThread)\s*\(\s*$', pre)) and not re.search(r'osCreateThread\s*\(\s*$', pre)
            if code and (callt or re.match(r'\s*\{\s*0x800[0-9A-Fa-f]{5}u?\s*,\s*"', ln)):
                key = 'AV3 code_addr_call_target'
            elif code:
                key = 'AV1 code_ptr_value'
            elif re.search(r'\b(?:pp_st_\w+|ST|STR|WU32|WS32|WU16|gc_w32)\s*\([^;]*,\s*[^,;]*$', pre) and not re.search(r'pp_ld_\w+\s*\([^;]*$', pre[pre.rfind(','):]):
                key = 'AV4 data_addr_stored_in_field'
            elif re.search(r'(?:==|!=|<=|>=|<|>)\s*$', pre) or re.match(r'\s*(?:==|!=|<=|>=|<|>)', post):
                key = 'AV7 end_sentinel_or_identity_compare'
            elif re.search(r'(?:\*\s*|\+\s*)$', pre) or re.match(r'\s*[+]\s*\(?\s*(?:\(u32\)\s*)?\(?[A-Za-z_]', post):
                key = 'AV6 static_array_base_arith'
            elif re.search(r'[A-Za-z_]\w*\s*\([^;]*$', pre) and not re.search(r'=\s*$', pre):
                key = 'AV5 data_addr_as_pointer_arg'
            elif re.search(r'=\s*(?:\(u32\)\s*)?$', pre):
                key = 'AV6 static_array_base_arith'
            else:
                key = 'AV6 address_constant_table' if isdef or re.search(r'\{[^}]*$|,\s*$', pre) else 'AV5 data_addr_as_pointer_arg'
            ctxs[key] = 1
        for key in ctxs:
            add('AV', key)
        # relational compare of two pointer variables
        for m in re.finditer(r'([A-Za-z_]\w*(?:\s*[-+]\s*(?:0x[0-9A-Fa-f]+|\d+)u?)?)\s*(<=|>=|<|>)(?!=|<|>)\s*([A-Za-z_]\w*(?:\s*[-+]\s*(?:0x[0-9A-Fa-f]+|\d+)u?)?)', ln):
            lb, rb = ptr_name(m.group(1)), ptr_name(m.group(3))
            if lb in ptrs and rb in ptrs and lb != rb and not isdef:
                add('AV', 'AV8 pointer_order_compare')
        # indirect call through a code address held in memory or an argument
        for m in re.finditer(r'\bpp_call_[ivfdl]\s*\(\s*([^0\s][^,]*),', ln):
            if not re.match(r'(?:0x|\d)', m.group(1)) and 'define' not in ln.split(m.group(0))[0]:
                add('AV', 'AV2 code_ptr_indirect_call')
        if re.search(r'\bpp_call\s*\(\s*(?:t->entry|[a-z_]\w*)\s*,', ln) and not isdef:
            add('AV', 'AV2 code_ptr_indirect_call')
        # pointer difference
        for m in re.finditer(r'\b([A-Za-z_]\w*)\s*-\s*\(?\s*([A-Za-z_]\w*)\b(?!\s*\()', ln):
            if m.group(1) in ptrs and m.group(2) in ptrs and m.group(1) != m.group(2) and not isdef:
                add('PA', 'PA5 pointer_difference')
        # pointer stepping (stride walk over records / bytes)
        if not dlline and not isdef:
            for m in re.finditer(r'\b([A-Za-z_]\w*)\s*(\+=|-=)\s*([^;)]+)', ln):
                if m.group(1) in ptrs:
                    add('PA', 'PA6 pointer_stride_walk')
            for m in re.finditer(r'\b([A-Za-z_]\w*)\s*=\s*\1\s*([+-])\s*([^;]+);', ln):
                if m.group(1) in ptrs:
                    add('PA', 'PA6 pointer_stride_walk')
            for m in re.finditer(r'\b([A-Za-z_]\w*)\s*\+=\s*(?:\w+\s*\*\s*)?\w+', ln):
                pass
        # negative offsets from a base in an accessor (header before payload / previous record / mid-record pointer)
        if not isdef:
            for nm, a0, st, args in acc_args(ln):
                b = base_ident(a0)
                if b and re.match(r'^\(?\s*\(?(?:u32\))?\s*[A-Za-z_]\w*\s*-\s*(?:0x[0-9A-Fa-f]+|\d+)u?\s*(?:\)|$)', a0):
                    add('OR', 'OR1 negative_offset_from_base')
        # ---------- TP
        if re.search(r'\bpp_(?:ld|st)_(?:u64|s64)\b|\bpp_(?:ld|st)_f64\b', ln) and not isdef:
            add('TP', 'TP4 wide_64bit_access')
        if re.search(r'\bmemcpy\s*\(\s*&|\bunion\b|\*\s*\(\s*(?:f32|float|u32|s32)\s*\*\s*\)\s*&', ln) and not isdef:
            add('TP', 'TP2 float_int_bit_reinterpret')
        if not isdef and not dlline and re.search(r'pp_ld_u8\([^;]*\)\s*<<\s*(?:8|16|24)|pp_ld_u8\([^;]*\)\s*\|\s*\(?\s*pp_ld_u8|\(u8\)\(\w+\s*>>\s*(?:8|16|24)\)|id\[0x[0-9A-F]+\]\s*=\s*\(u8\)', ln):
            add('TP', 'TP3 byte_assembly_endianness')
        if re.search(r'\b(?:pp_copy|pp_zero|memcpy|memmove|memset|rom_memcpy|rom_memset|rom_memmove|rom_strcpy|rom_strncpy|rom_strcat|rom_bzero|rom_bcopy|strcpy|strncpy|bzero)\b\s*\(', ln) and not isdef and 'static inline' not in ln:
            add('TP', 'TP5 bulk_copy_or_clear')
        # ---------- DM
        if re.search(r'\brom_osPi\w*|\bosPiStartDma|\bosPiRawStartDma|\bosEPi\w*|\bdma_list_\w+|rom_addr_to_pi|0x04600000|0xA4600000', ln) and not isdef:
            add('DM', 'DM1 pi_dma')
        if re.search(r'\bos(?:Inval|Writeback)[DI]Cache\w*|osWritebackDCacheAll|dcache_create_dirty', ln) and not isdef and 'PPPortInfo' not in ln and '&bi_' not in ln:
            add('DM', 'DM2 cache_op')
        if re.search(r'\bgSPSegment|segment_table|seg_table|osVirtualToPhysical|osPhysicalToVirtual|shim_osVirtualToPhysical', ln) and not isdef:
            add('DM', 'DM3 segment_or_virt_phys')
        if re.search(r'\bgame_load_overlay|\boverlay_b_load|0x8038A400u?|0x803BB380u?|PP_OVL_|\b2151195648u\b|0x8011ED0[04]u?', ln) and not isdef and 'PPPortInfo' not in ln and 'pp_info_' not in ln:
            add('DM', 'DM4 overlay_region')
        if re.search(r'\bres_chunks_(?:init|rebase)|\bdl_image_addrs_rebase|\bdl_relocate|\bres_slot_fixup', ln) and not isdef and 'pp_info_' not in ln:
            add('DM', 'DM5 resource_pointer_rebase')
        # ---------- emulated stack frame and addresses of frame slots
        if re.search(r'\bPP_FRAME(?:_ROM)?\s*\(', ln) and not isdef:
            add('PC', 'PC7 emulated_stack_frame')
        if not isdef and re.search(r'(?:pp_ai\(|[(,]\s*)(?:\(u32\))?\s*(?:_fp|fp|sp)\s*(?:\+\s*(?:0x[0-9A-Fa-f]+|\d+)u?\s*)?(?:[,)]|\+)', ln) and \
                not re.search(r'(?:pp_ld_\w+|pp_st_\w+|\bLD|\bST|\bBU\d+|\bWU\d+)\s*\(\s*(?:_fp|fp|sp)\b[^,)]*[,)]', re.sub(r'pp_ai\([^()]*\)', '', ln)) is None and \
                re.search(r'(?:pp_ai|[A-Za-z_]\w*)\s*\([^;]*\b(?:_fp|fp|sp)\b', ln):
            pass
        if not isdef and re.search(r'pp_ai\(\s*(?:_fp|fp|sp)\b[^()]*\)|\b[a-z_]\w*\([^;()]*(?:,|\()\s*(?:_fp|fp|sp)\s*(?:\+\s*[0-9A-Fa-fx]+u?)?\s*[,)]', ln) and not re.search(r'pp_(?:ld|st)_\w+\(\s*(?:_fp|fp|sp)\b', ln.split(';')[0][:0]):
            add('AV', 'AV11 address_of_frame_local_passed')
        # ---------- PC: allocator use
        if re.search(r'\b(?:heap_alloc_at|heap_alloc_top|heap_handle_alloc|heap_block_relocate|heap_compact|heap_alloc|heap_free_locked|heap_free|resource_alloc_init|heap_block_use_count_adjust)\s*\(', ln) and not isdef and 'pp_info_' not in ln:
            m = re.search(r'\b(heap_alloc_at|heap_alloc_top|heap_handle_alloc|heap_block_relocate|heap_compact|heap_alloc|heap_free_locked|heap_free|resource_alloc_init|heap_block_use_count_adjust)\s*\(', ln)
            add('PC', 'PC5 allocator_call:' + m.group(1))


def IDS(ln):
    return re.findall(r'[A-Za-z_]\w*', ln)


def ptr_name(t):
    m = re.match(r'\s*([A-Za-z_]\w*)', t)
    return m.group(1) if m else None


def ctx_of(pre, ln):
    if re.search(r'pp_st_\w+\s*\([^;]*,\s*$|\bST\s*\([^;]*,\s*$|\bSTR\s*\([^;]*,\s*$', pre):
        return 'stored_to_memory'
    if re.search(r'pp_ai\s*\(\s*$|[A-Za-z_]\w*\s*\([^;]*$', pre) and not re.search(r'=\s*$', pre):
        return 'call_argument'
    if re.search(r'(?:==|!=)\s*$|^\s*$', pre):
        return 'identity_compare'
    if re.search(r'=\s*$', pre):
        return 'assigned'
    return 'other'


def main():
    out = None
    if '--out' in sys.argv:
        out = sys.argv[sys.argv.index('--out') + 1]
    classes = audit_files.classify()
    sc = Scan()
    sc.classes = {k: v for k, v in classes.items()}
    INFRA = {'runtime/pp_rt.h', 'runtime/records.h', 'runtime/state.h', 'runtime/rom_calls.h', 'runtime/manifest.tsv'}
    for rel in sorted(classes):
        if classes[rel] == 'test' or rel in INFRA:
            continue
        sc.scan_file(rel)
    f = open(out, 'w') if out else sys.stdout
    f.write('file\tfunc\trom\tline\tcat\tsub\tsnippet\tclass\n')
    for r in sc.rows:
        f.write('\t'.join(str(x) for x in r) + '\n')
    c = collections.Counter((r[4], r[5]) for r in sc.rows)
    for k in sorted(c):
        print('%-3s %-45s %d' % (k[0], k[1], c[k]), file=sys.stderr)


if __name__ == '__main__':
    main()
