#!/usr/bin/env python3
"""end_state_audit.py ROOT -- measure every way game/ is not yet ordinary native C.

Scans every .c/.h under ROOT/game. Each file is classed:
  prod  - compiled into the game (listed in game/lib.mk, or game/runtime production objects, or included by them)
  test  - under a test/ or tests/ directory, or named test_*/oracle*/ *_diff / *check
  other - everything else (tools, unlisted sources)
Categories (each hit = one line):
  addr     emulated-memory access by N64 address
  cpu      CPU / register-file emulation
  dispatch calls dispatched by ROM address
  bridge   transition glue between emulated and native
  lit      N64 address literals in code (not in a ROM:/origin comment)
  name     placeholder identifiers (unk_, arr_, hex-suffixed, address-named, an offset glued on, size-named model types)
  goto     goto statements
  image    reads of a whole emulated memory image
A hit inside a function that tools/native/bridge_allowlist.tsv lists (the serializer and export path that only the tests, the G-ram adapter and the
diffcheck harness call; each row gives its evidence) is counted in the class `allowlisted`, not in its file's class.
"""
import os, re, sys, collections, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from placeholder_names import extra_placeholder   # the glued-offset and size-named forms (command00, HeapRecord12864)
import bridge_allowlist                            # the functions off the production path that may keep address knowledge (bridge_allowlist.tsv)
IDENT = re.compile(r'\b[A-Za-z_]\w*\b')

ROOT = None
G = None
PAT = {
    # core-memory accessors (gc_r*/gc_w*, the LD/ST field macros of the hand ports, the PP_FRAME_ROM frame slots) are emulated-memory access too
    'addr': re.compile(r'\b(pp_ld_[us](8|16|32)|pp_st_[us](8|16|32)|pp_ld_f|pp_st_f|pp_p|pp_copy|pp_zero|nat_mem_\w+|fe_[rw](8|16|32)|gc_mem_ops|mipsi_mem|pp_mem\w*|gc_r(s?8|s?16|32|f32|f64)|gc_w(8|16|32|f32|f64)|gc_read|gc_write|gc_copy|gc_zero|PP_FRAME_ROM|NAT_FRAME_ADDR)\b'),
    'cpu': re.compile(r'\b(FeCpu|mipsi_\w+|Mipsi\w*)\b|c->r\[|\bc->f\['),
    'dispatch': re.compile(r'\b(pp_call_\w+|fe_t3_call|fe_t3_enter|fe_t3_find|fe_ext|pp_unported_call|C[IV])\s*\('),
    'bridge': re.compile(r'\b(pp_thunk_\w+|pp_info_\w+|PPArg|PPRet|nat_ptr\w*|nat_obj_at|nat_addr\w*|nat_attach\w*|nat_boot_import|pp_ai|pp_af|nat_map_n64|nat_map_host|nat_local_\w+|nat_alias_n64|nat_cell\w*|nat_win_\w+|NatWin|nb_(get|put)_\w+|nb_view\w*|lk_(load|store|free|n64)|NAT_CALL|nat_residue\w*)\b'),
    'lit': re.compile(r'\b0x80[0-9A-Fa-f]{6}u?\b'),
    'name': re.compile(r'\b(unk_\w+|arr_\w+|heap_[0-9A-Fa-f]{8}\w*|rec\d+_t|[A-Za-z]\w*_[0-9A-F]{3,8})\b'),
    'goto': re.compile(r'\bgoto\s+\w+'),
    'image': re.compile(r'\b(gc_rdram|rdram|nat_mem_snapshot|RDRAM|g_residue\w*|nat_residue\w*|pp_scratch|mirror_copy)\b'),
}
def rom_call_macros(G):
    names = set()
    try:
        for line in open(os.path.join(G, 'runtime', 'rom_calls.h'), errors='replace'):
            m = re.match(r'#define (\w+)\(', line)
            if m and 'pp_call_' in line:
                names.add(m.group(1))
    except OSError:
        pass
    return names
COMMENT_ORIGIN = re.compile(r'ROM:|@ ?0x80|origin', re.I)

def lib_sources():
    """every source compiled into the game: game/lib.mk (libgamecore.a), game/runtime/ports.mk (the production port sources),
    the hand-adapter lanes and the hand-port sources their .mk files add (HAND_SRCS), the runtime and shim sources of the production
    library, and the native-state sources of runtime/Makefile (NATIVE_LIB_DEPS)"""
    s = set()
    mf = open(os.path.join(G, 'runtime', 'Makefile')).read()
    INCLUDED_MK = {m for line in re.findall(r'^include\s+((?:[^\n\\]|\\\n)+)', mf, re.M) for m in re.findall(r'\$\(GC\)/([\w/.-]+\.mk)', line)}
    def add(rel):
        rel = rel.strip().replace('$(GC)/', '').replace('$(ROOT)/', 'runtime/').replace('$(GC)', '')
        if rel.endswith('.c'): s.add('game/' + rel)
    for mk in ('lib.mk', 'runtime/ports.mk'):
        for line in open(os.path.join(G, mk)):
            m = re.match(r'\s*([\w/.-]+\.c)\b', line)
            if m: s.add('game/' + m.group(1))
    for dp, dn, fn in os.walk(G):
        for f in fn:
            if f.endswith('.mk') and os.path.relpath(os.path.join(dp, f), G) in INCLUDED_MK:      # the source lists runtime/Makefile includes (HAND_SRCS)
                for tok in re.findall(r'\$\(GC\)/([\w/.-]+\.c)', open(os.path.join(dp, f)).read()):
                    s.add('game/' + tok)
            if f.endswith('_adapters.c') and os.sep + 'test' not in dp:
                s.add(os.path.relpath(os.path.join(dp, f), ROOT))
    for tok in re.findall(r'\$\(GC\)/([\w/.-]+\.c)', mf.split('NATIVE_LIB_DEPS :=')[1].split('\n')[0]):
        s.add('game/' + tok)
    for rel in ('pp_registry.c', 'registry_prod.c', 'hand_adapters.c', 'hand_discovered.c', 'pp_fallback_stub.c', 'shims/pp_shim_fallback.c', 'shims/shims.c'):
        s.add('game/runtime/' + rel)
    for f in os.listdir(os.path.join(G, 'runtime', 'shims', 'gen')):
        if f.endswith('.c'): s.add('game/runtime/shims/gen/' + f)
    for rel in ('core/core.c', 'core/pi_map.c', 'native/nat_platform.c', 'native/nat_hw.c', 'physics/pa_flag_reset.c', 'physics/pa_input_smooth.c', 'physics/pa_pre_sub.c'):
        s.add('game/' + rel)
    return s

PROD = set()
GENERATED = {'game/native/nat_callbacks.c', 'game/native/nat_callbacks.h', 'game/native/types.h', 'game/native/native_layout.c'}
def init(root):
    """set ROOT / G, build the macrocall pattern from rom_calls.h and the production source set; every function below needs it"""
    global ROOT, G, PROD
    ROOT = root
    G = os.path.join(ROOT, 'game')
    names = rom_call_macros(G)
    PAT['macrocall'] = re.compile(r'(?<![\w.>])(' + '|'.join(sorted(map(re.escape, names), key=len, reverse=True)) + r')\(') if names else re.compile(r'(?!x)x')
    PROD = lib_sources()
    return names
def klass(rel):
    b = os.path.basename(rel)
    if re.search(r'/(test|tests|rftest)/', rel) or rel.startswith('game/tests/'):
        return 'test'
    if rel in PROD: return 'prod'     # a compiled source is production whatever its name (road_node_walk_check.c, race_car_reset_check.c ...)
    if re.match(r'(test_|oracle|.*_diff\.c|.*_check\.c|.*oracle.*)', b):
        return 'test'
    if rel.endswith('.h'): return 'header'
    if rel.startswith('game/runtime/'): return 'runtime-other'
    return 'other'

def main():
    init(sys.argv[1])
    tot = collections.Counter(); byk = collections.defaultdict(collections.Counter)
    bydir = collections.defaultdict(collections.Counter); files = collections.defaultdict(set)
    generated = GENERATED
    allow = bridge_allowlist.load(ROOT)
    for dp, dn, fn in os.walk(G):
        for f in fn:
            if not f.endswith(('.c', '.h')): continue
            p = os.path.join(dp, f); rel = os.path.relpath(p, ROOT)
            k0 = 'generated' if rel in generated else klass(rel)
            al = allow.get(rel)
            scopes = bridge_allowlist.scope_of(p) if al else None
            for li, line in enumerate(open(p, errors='replace')):
                code = line
                k = 'allowlisted' if al and ('*' in al or (li < len(scopes) and scopes[li] in al)) else k0
                for cat, rx in PAT.items():
                    if cat == 'lit' and COMMENT_ORIGIN.search(line): continue
                    n = len(rx.findall(code))
                    if cat == 'name':
                        n += sum(1 for m in IDENT.finditer(code) if extra_placeholder(m.group(0)))
                    if n:
                        tot[cat] += n; byk[k][cat] += n
                        d = rel.split('/')[1]; bydir[(k, d)][cat] += n; files[(k, cat)].add(rel)
    cats = list(PAT)
    print('class'.ljust(14) + ''.join(c.rjust(10) for c in cats))
    for k in ['prod', 'header', 'generated', 'runtime-other', 'other', 'test', 'allowlisted']:
        print(k.ljust(14) + ''.join(str(byk[k][c]).rjust(10) for c in cats) + '   files: ' + ' '.join(f'{c}={len(files[(k, c)])}' for c in cats if files[(k, c)]))
    print('\nprod + header + runtime-other + other, by directory:')
    rows = collections.Counter()
    for (k, d), c in bydir.items():
        if k in ('prod', 'header', 'runtime-other', 'other'):
            for cat in cats: rows[(d, cat)] += c[cat]
    dirs = sorted({d for d, _ in rows}, key=lambda d: -sum(rows[(d, c)] for c in cats))
    print('dir'.ljust(12) + ''.join(c.rjust(10) for c in cats))
    for d in dirs:
        print(d.ljust(12) + ''.join(str(rows[(d, c)]).rjust(10) for c in cats))
    json.dump({k: dict(v) for k, v in byk.items()}, open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'audit_summary.json'), 'w'), indent=1)



if __name__ == '__main__':
    main()
