#!/usr/bin/env python3
"""bridge_classify.py ROOT [OUT.tsv] -- every remaining production bridge site, with its function, bridged object and PATTERN class.

The site set is the one tools/native/end_state_audit.py counts in the classes prod and header (lines with a hit in addr, cpu, dispatch, bridge,
lit, name, goto, image or macrocall), without the allowlisted lines (bridge_allowlist.tsv scopes) and the harness and test classes.
One row per line: file:line, function (bridge_allowlist.scope_of), audit categories, bridged object (the operand of the bridge call or the
literal), pattern, lane (the directory lane of tools/native/bridge_lanes in PLAN.md), the code.

Patterns (first rule that matches wins; the rules are ordered from the most specific):
  j_ser_live_view   native_ser.c / nat.h live-memory view on the production path
  g_rom_dispatch    ROM-address dispatch: callback tables, NAT_CALL, dispatch category, a 0x80 literal beside a function-pointer type
  i_displaylist     display-list address words (Gfx, gSP*/gDP*, dl/displaylist operands)
  h_loader          loader / resource / segment / overlay words (ResSlot, res_, segment, overlay, rom_, pi_ dma)
  f_inherent        address values the original's behaviour depends on (save / pak / ghost data, out-of-bounds reads)
  d_byte_window     a byte window over typed data (NatWin, nat_win_*, nb_get/put/view, nt_rd*)
  c_fixed_addr      peek / poke / object at a fixed address (nat_peek/poke or a 0x80 literal operand, pp_ld/st, gc_r/w)
  e_addr_key        an address used as an id or key (compared, hashed, stored as key/id/tag)
  a_member_addr     a record address held in a u32/s32 member (operand is a member access): typed pointer member + model retype
  b_local_addr      a u32 local or argument holding an address: typed pointer, no model change
  k_image           whole-image reads (rdram, g_residue, nat_mem_snapshot) that are none of the above
  z_decl            declarations / macro definitions of the bridge API in headers (go with the API removal)
  y_comment         (checked first) a comment line naming the bridge API, an address or the image: reworded with the code it describes
  n_thunk           (third) registry-thunk glue (pp_thunk_*, PPRet/PPArg): the thunk goes, the native signature stays
  m_memmap          (fourth) memory-map constants (#define X 0x80xxxxxx, KSEG0 masks, VRAM / stack / overlay bounds): deleted with their users
                    or kept as named platform constants in an allowlisted platform header
  l_mem_layer       (checked second) the emulated-memory layer itself (gc_mem_ops / gc_r* / gc_w* in game/core, nat_mem_* in native_ser.c):
                    goes when its last production caller is converted
"""
import os, re, sys, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import end_state_audit as A
import bridge_allowlist

CALL = re.compile(r'\b(nat_obj_at|nat_map_n64|nat_map_host|nat_peek\w*|nat_poke\w*|nat_ptr\w*|nat_addr\w*|nb_(?:get|put)_\w+|nb_view\w*|nt_rd\w*|nat_win_\w+|lk_\w+|nat_attach\w*|nat_local_\w+|nat_alias_n64|nat_cell\w*)\s*\(')
LIT = re.compile(r'\b0x80[0-9A-Fa-f]{6}u?\b')
FUNC_ADDR_CTX = re.compile(r'NatAnyFn|NatCallback|_cb\b|callback|\bfn\b|func|handler|dispatch|NAT_CALL|jump|thunk', re.I)
DL = re.compile(r'\bgfx[23]d_emit\w*|\bGfx\b|dl_addr|dl_start|\bcimg\b|\bzimg\b|texprog|\bgS[PP]\w*|\bgD[P]\w*|\bdl_|_dl\b|display_?list|\bdlist|polylist|g_polylists|g_vidx|g_segs', re.I)
LOADER = re.compile(r'ResSlot|\bres_|resource|segment|overlay|\brom_|pi_dma|osPi|dma_|loader|_load\b|load_|TexItem|tex_anim|flipbook|venue_ptr|scene_boxes|g_grid_base|placement_keys', re.I)
INHERENT = re.compile(r'\bsave|\bpak\b|pak_|ghost|Ghost|eeprom|controller_pak|oob|out.of.bounds|preserved', re.I)
WINDOW = re.compile(r'\bNatWin\b|\bnat_win_\w+|\bnb_(get|put)_\w+|\bnb_view\w*|\bnt_rd\w*')
FIXED = re.compile(r'\bnat_peek\w*|\bnat_poke\w*|\bpp_ld_|\bpp_st_|\bgc_r(s?8|s?16|32|f32|f64)\b|\bgc_w(8|16|32|f32|f64)\b|\bnat_mem_\w+')
KEY = re.compile(r'==|!=|\bkey\b|_key\b|\bid\b|_id\b|\btag\b|hash|lookup|find', re.I)
IMAGE = re.compile(r'\b(gc_rdram|rdram|nat_mem_snapshot|RDRAM|g_residue\w*|nat_residue\w*|pp_scratch|mirror_copy)\b')
DECL = re.compile(r'^\s*(#\s*define|extern\b|static\s+inline|[A-Za-z_][\w\s\*]*\([^;{]*\)\s*;)')


def operand(code):
    """the bridged object: the argument of the first bridge call (nat_obj_at's address argument), else the first 0x80 literal, else the first
    bridge identifier of the line"""
    m = CALL.search(code)
    if m:
        i = m.end(); depth = 1; j = i
        while j < len(code) and depth:
            depth += {'(': 1, ')': -1}.get(code[j], 0); j += 1
        args = code[i:j - 1]
        parts, d, cur = [], 0, ''
        for ch in args:
            if ch == ',' and d == 0: parts.append(cur.strip()); cur = ''; continue
            d += {'(': 1, ')': -1, '[': 1, ']': -1}.get(ch, 0); cur += ch
        parts.append(cur.strip())
        arg = parts[1] if m.group(1) == 'nat_obj_at' and len(parts) > 1 else parts[0]
        return m.group(1), arg
    m = LIT.search(code)
    if m:
        return 'lit', m.group(0)
    for cat in ('bridge', 'addr', 'image', 'dispatch'):
        m = A.PAT[cat].search(code)
        if m:
            return cat, m.group(0)
    return '', ''


THUNK = re.compile(r'\bpp_thunk_\w+|\bPPRet\b|\bPPArg\b|\bpp_info_\w+|\bpp_a[if]\b')
MEMMAP = re.compile(r'^\s*#\s*define\s+\w+\s+\(?0x80[0-9A-Fa-f]{6}u?\)?\s*(/\*.*)?$|\b0x80000000u?\b|\b0xC0000000u?\b|_VRAM\b|STACK_TOP|OVL_(LO|HI|A_)')
COMMENT_LINE = re.compile(r'^\s*(/\*|\*|//)')
MEMLAYER = re.compile(r'\bgc_mem_ops\b|\bGcMemOps\b|\bnat_mem_(r|w)(8|16|32)\b|\bgc_r(s?8|s?16|32|f32|f64)\b|\bgc_w(8|16|32|f32|f64)\b|\bgc_(read|write|copy|zero)\w*')


def pattern(rel, fn, cats, code, api, arg):
    b = os.path.basename(rel)
    if COMMENT_LINE.match(code): return 'y_comment'
    if MEMLAYER.search(code) and (rel.startswith('game/core/') or b == 'native_ser.c'): return 'l_mem_layer'
    if THUNK.search(code): return 'n_thunk'
    if DL.search(code) or DL.search(fn) or re.match(r'(dl_|rdl_|gfx_)', b): return 'i_displaylist'
    if MEMMAP.search(code): return 'm_memmap'
    if b in ('native_ser.c', 'nat.h') and ('bridge' in cats or 'image' in cats):
        if rel.endswith('.h') and DECL.match(code): return 'z_decl'
        return 'j_ser_live_view'
    if 'dispatch' in cats or 'macrocall' in cats or ('lit' in cats and FUNC_ADDR_CTX.search(code)) or 'NAT_CALL' in code:
        return 'g_rom_dispatch'
    if rel.endswith('.h') and DECL.match(code) and not LIT.search(code):
        return 'z_decl'
    if DL.search(code) or DL.search(fn): return 'i_displaylist'
    if LOADER.search(code) or LOADER.search(fn): return 'h_loader'
    if INHERENT.search(code) or INHERENT.search(fn) or INHERENT.search(rel): return 'f_inherent'
    if WINDOW.search(code): return 'd_byte_window'
    if FIXED.search(code) or (api in ('nat_obj_at', 'nat_map_host') and LIT.search(arg or '')) or (api == 'lit'): return 'c_fixed_addr'
    if 'image' in cats and IMAGE.search(code): return 'k_image'
    if api in ('nat_map_n64', 'nat_addr', 'nat_ptr') and KEY.search(code): return 'e_addr_key'
    if re.search(r'(->|\.)\w+(\s*\[[^\]]*\])?\s*$', arg or '') or re.search(r'^\w+(->|\.)', arg or '') or re.search(r'(->|\.)\w+\s*=\s*nat_map_n64', code):
        return 'a_member_addr'
    return 'b_local_addr'


LANES = [   # directory lanes (disjoint): first prefix that matches
    ('model', ('game/native/',)),
    ('platform', ('game/core/', 'game/boot/')),
    ('render_audio', ('game/render/', 'game/camera/', 'game/audio/', 'game/hud/snd_')),
    ('frontend', ('game/frontend/', 'game/save/', 'game/unlocks/')),
    ('race', ('game/race/', 'game/cars/', 'game/physics/', 'game/track/', 'game/ai/', 'game/battle/', 'game/stunt/')),
    ('runtime', ('game/',)),   # runtime, memory, objects, hud, modes, inflate, input ... everything else
]


def lane(rel):
    for name, pre in LANES:
        if rel.startswith(pre): return name
    return 'runtime'


def sites(root):
    A.init(root)
    allow = bridge_allowlist.load(root)
    ALLOWF = getattr(A, 'ALLOW', {})
    cats_all = list(A.PAT)
    out = []
    for dp, dn, fn in os.walk(A.G):
        for f in sorted(fn):
            if not f.endswith(('.c', '.h')): continue
            p = os.path.join(dp, f); rel = os.path.relpath(p, root)
            if rel in A.GENERATED: continue
            k = A.klass(rel)
            if k not in ('prod', 'header'): continue
            al = {sc: r for sc, r in allow.get(rel, {}).items() if sc != '*' or rel not in ALLOWF}
            scopes = bridge_allowlist.scope_of(p)
            for li, line in enumerate(open(p, errors='replace')):
                fnname = scopes[li] if li < len(scopes) else ''
                if al and ('*' in al or fnname in al): continue
                hit = []
                for cat in cats_all:
                    if cat == 'lit' and A.COMMENT_ORIGIN.search(line): continue
                    if cat == 'macrocall' and hasattr(A, 'sees_rom_calls') and not A.sees_rom_calls(p): continue
                    n = len(A.PAT[cat].findall(line))
                    if cat == 'name':
                        n += sum(1 for m in A.IDENT.finditer(line) if A.extra_placeholder(m.group(0)))
                    if n: hit.append(cat)
                if not hit: continue
                api, arg = operand(line)
                pat = pattern(rel, fnname, hit, line, api, arg)
                out.append((f'{rel}:{li + 1}', fnname or '(file scope)', ','.join(hit), f'{api}({arg})' if api else '', pat, lane(rel), line.strip()[:200]))
    return out


def main():
    root = sys.argv[1] if len(sys.argv) > 1 else '.'
    rows = sites(root)
    if len(sys.argv) > 2:
        with open(sys.argv[2], 'w') as o:
            o.write('site\tfunction\tcategories\tobject\tpattern\tlane\tcode\n')
            for r in rows:
                o.write('\t'.join(x.replace('\t', ' ') for x in r) + '\n')
    pc = collections.Counter(r[4] for r in rows)
    lp = collections.Counter((r[5], r[4]) for r in rows)
    pats = sorted(pc)
    lanes = [l for l, _ in LANES]
    print('sites', len(rows), ' files', len({r[0].rsplit(':', 1)[0] for r in rows}))
    print('lane'.ljust(10) + ''.join(p[:15].rjust(16) for p in pats) + 'total'.rjust(8))
    for l in lanes:
        print(l.ljust(10) + ''.join(str(lp[(l, p)]).rjust(16) for p in pats) + str(sum(lp[(l, p)] for p in pats)).rjust(8))
    print('total'.ljust(10) + ''.join(str(pc[p]).rjust(16) for p in pats) + str(len(rows)).rjust(8))


if __name__ == '__main__':
    main()
