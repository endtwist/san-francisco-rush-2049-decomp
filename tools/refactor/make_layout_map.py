#!/usr/bin/env python3
"""tools/refactor/make_layout_map.py — builds tools/refactor/layout_map.tsv (docs/133): the old -> new path of
every tracked file of a game tree in the porting-era layout (gamecore/ at reference-v1, or game/ before phase 1
step 1), one row per file, tree-relative, so the same map applies to gamecore/ and game/.

  tools/refactor/make_layout_map.py [--tree game] [--out tools/refactor/layout_map.tsv]

Columns:  old  new  action  kept  subsystem  why
  action  same        stays where it is (new == old)
          move        moved (new != old)
          delete      a non-production copy of a function production compiles from another file: `kept` names
                      the copy that stays (its NEW path; a hand port's source file when production runs a hand port)
          generated   old = @build/<path>: a build file the porting-era Makefile generated into the build dir
                      (tools/port/merge.py, the hand-adapter discovery); new = where it is checked in
          dir         a directory rule (old/ -> new/) for files NOT in git (the gitignored fixtures that
                      tools/refactor/link_game_data.sh links); exact file rows always win
  why     for a port file: how the subsystem was decided (name = name prefix rule, range = MusyX address range of
          the static image, kw = keyword of the reviewed name/summary in function_names.tsv, group = the porting
          generator's group, nbr = the classified neighbour by ROM address in the same image, manual =
          tools/refactor/data/layout_overrides.tsv); otherwise a short reason.

Inputs (all read from the tree in its OLD layout, nothing is written into it):
  production port set     tools/port/merge.py (GC_TREE=<tree>) -> sources.mk
  validation-only sets    `make -n -B oracle` of <tree>/ported and every <tree>/wave2/<batch>
  shipped implementation  tools/coverage/data/shipped_ports.tsv (which file production runs for an address)
  names / summaries       tools/refactor/function_names.tsv, tools/coverage/data/levels.tsv
"""
import argparse, bisect, collections, csv, glob, os, re, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'port'))
BATCHES = ['loop', 'musyx', 'ui', 'vehicle', 'world']

# ---------------------------------------------------------------- subsystem classifier ----------------------
GROUP = {'ai': 'ai', 'audio': 'audio', 'battle': 'battle', 'boot_sched': 'boot', 'camera': 'camera', 'effects': 'objects',
         'frontend': 'frontend', 'game_loop': None, 'hud': 'hud', 'inflate': 'inflate', 'input': 'input', 'math': 'math',
         'memory_res': 'memory', 'modes': 'modes', 'multiplayer': 'modes', 'objects': 'objects', 'physics': 'physics',
         'race': 'race', 'render': 'render', 'track': 'track', 'unknown': None}
LIBC = (r'^(strcmp|strncmp|strncpy|strcpy|strcat|strstr|strlen|strchr|strrchr|memmove|memcpy|memset|memcmp|bsearch|qsort|'
        r'sprintf|vsprintf|snprintf|sqrtf|sinf|cosf|tanf|fmodf?|modff?|bcopy|bzero|bcmp|abs|labs|atoi|__isnan|__isinf|'
        r'_printf|_genld|_litob|_ldtob|ldiv|lldiv)$')
NAME_RULES = [
    ('libultra', r'^(os[A-Z]|__os|__rmon|__si|__cont|__vi|__ai|__pi|__sp|__ri|__dp|_bcopy|gu[A-Z]|__osRepair|dcache_)'),
    ('audio/musyx', r'^(synth|hw[A-Z_]|snd[A-Z]|snd_(init|reinit|audio_frame|pool|group|fx|set_|pre_nmi)|seq|s3d|sal[A-Z]|'
                    r'data[A-Z]|data_|inp[A-Z]|mac[A-Z]|vid[A-Z_]|voice[A-Z]|voice_free_list|stream[A-Z]|stream_buffers|f64_trunc)'),
    ('save', r'^(pak_|profile_|ghost_|records?_|code_bits|circuit_code|save_|lang_res)'),
    ('render', r'^(scene_|poly_|prim_|model_|tex_|gfx_|dl_|visual_|xform_|display_|render_|graphics_|video_)'),
    ('frontend', r'^(text_|menu_|ui_|options_|attract_|credits_|results_|font_|pause_|name_entry|lang_)'),
    ('hud', r'^(hud_)'),
    ('camera', r'^(camera_|cam_|view_|viewport_)'),
    ('audio', r'^(sound_|music_|snd_|sfx_|engine_sound|voices_|car_sound)'),
    ('physics', r'^(physics_|movcoll_|tire_|wheel_|antispin|transmission_|skid_|phys_)'),
    ('memory', r'^(heap_|res_|resource_|dma_|pool_|list_)'),
    ('math', r'^(mat3_|vec3_|vector_|quat_|atanf|atan2f|matrix_|rand_|random_|interpolate|highest_set_bit)'),
    ('track', r'^(trk_|track_|road_|path_|gate_|world_)'),
    ('objects', r'^(object_|obj_|entity_|particle_|effect_|effects_|Effects_)'),
    ('input', r'^(input_|Input_|in_|pad_|controls_|controller_)'),
    ('unlocks', r'^(unl_)'),
    ('race', r'^(race_|player_|players_|countdown)'),
    ('modes', r'^(stunt_|mode_|tournament_|net_|game_mode)'),
    ('battle', r'^(battle_)'),
    ('ai', r'^(ai_|drone_)'),
]
KW = [
    ('inflate', r'\b(inflate|huffman|zlib|deflate|lzss|crc32|adler)'),
    ('save', r'(controller.pak|\bpak\b|eeprom|\bsave|savegame|\bprofile|\bghost|\bpfs|code_bits|circuit.code)'),
    ('input', r'(controller|joypad|\bstick|button|rumble|\bin_\w+|\bpads?\b|dpad|\bcont_)'),
    ('audio', r'(sound|\bsnd|music|audio|\bvoices?\b|\bsfx|volume|doppler|mixer|\bsong|reverb|\bsample)'),
    ('camera', r'(camera|\bcam_|\bview\b|lookat|\bfov\b)'),
    ('hud', r'(\bhud|minimap|speedo|tachometer|lap.counter|\bblit|newblit)'),
    ('frontend', r'(\bmenu|frontend|attract|credits|title.screen|\btext|\bfont|glyph|\bstrings?\b|options|\bpause|message box|'
                 r'msg.box|name.entry|\bresults?\b|select.screen|car.select|track.select)'),
    ('battle', r'(battle|\bbomb|weapon|missile|\bmines?\b)'),
    ('ai', r'(\bai_|\bdrone|catch.?up|\bai\b)'),
    ('render', r'(render|display.list|\bdl_|\bgsp|\bgdp|\bg_[a-z]|texture|\btex_|tlut|\brdp|\brsp|framebuffer|frame.buffer|'
               r'vertex|vertices|\bmodel|\bpoly|\bprim|scene.node|\bscene|\bfog\b|\blight|\bdraw|\bsky|rgba|colou?r|video|'
               r'\bvi_|zbuffer|\bclip)'),
    ('physics', r'(physics|forceapart|setfbcollision|\bcrash.detect|collision|contact|\bforces?\b|torque|tyre|\btires?\b|'
                r'suspension|inertia|acceleration|velocity|gravity|\bdrag\b|impulse|wheel|body.box|antispin|spring|friction|'
                r'clutch|\brpm|\bgear|steer)'),
    ('cars', r'(car.model|car.type|car.stats|vehicle|respawn|resurrect)'),
    ('track', r'(\btrack|\bsection|\broute|\bpath\b|\bpath_|\bgate|checkpoint|\broad|\bbranch|waypoint|\bworld|terrain|'
              r'surface|tunnel|shortcut)'),
    ('objects', r'(object|\btarget|debris|\bcoin|\bobj_|entity|particle|effect|emitter|smoke|explosion)'),
    ('race', r'(\brace|\blaps?\b|finish|countdown|standings|\bplayers?\b|\bplace\b)'),
    ('modes', r'(\bmodes?\b|\bstunt|practice|championship|tournament|multiplayer|\bnet_|game.state|state.machine)'),
    ('math', r'(vector|\bvec3|\bvec_|\bmat3|matrix|\batan|\bsin\b|\bcos\b|\bsqrt|random|\brand_|\blerp|interpolat|'
             r'normali[sz]e|\bdot\b|\bcross\b|\bbits?\b|popcount|\bangle|heading|fixed.point|\bclamp|sign.extend)'),
    ('memory', r'(alloc|\bheap|resource|\bres_|\bdma|\bchunk|memory|free.list|\blist_|\bpool|\bbuffer|\bcache|\bload)'),
    ('boot', r'(\bboot|thread|scheduler|\bsched|retrace|vsync|interrupt|init_state|frame.callback|callback|main.loop|game.loop)'),
]
MUSYX_STATIC = (0x80010450, 0x8002C000)    # the MusyX library in the static image (hw*, snd*, seq*, synth*, s3d*, ...)
# hand-adapter lanes (ported/hand/<key>_adapters.c): the subsystem of the hand ports each registers
ADAPTER_SUB = {'audio': 'audio', 'battle': 'battle', 'crash10': 'crash', 'fe10': 'frontend', 'load10': 'race',
               'physai': 'physics', 'playthru': 'frontend', 'race': 'race', 'raceframe': 'race', 'render': 'render',
               'snapfree': 'race'}


def leftmost_kw(text):
    best = None
    for sub, rx in KW:
        m = re.search(rx, text, re.I)
        if m and (best is None or m.start() < best[0]):
            best = (m.start(), sub)
    return best[1] if best else None


def classify(rows, overrides):
    """rows: dicts with file, addr (int or None), image, cur, prop, summ, group -> sets r['sub'], r['why']"""
    for r in rows:
        name = r['prop'] or r['cur']
        sub = why = None
        if (r['prop'] or r['cur']) in overrides:
            sub, why = overrides[r['prop'] or r['cur']], 'manual'
        elif r['image'] == 'static' and r['addr'] and MUSYX_STATIC[0] <= r['addr'] <= MUSYX_STATIC[1]:
            sub, why = 'audio/musyx', 'range'
        else:
            for s, rx in NAME_RULES:
                if re.search(rx, name):
                    sub, why = s, 'name'
                    break
            if not sub and re.search(LIBC, name, re.I):
                sub, why = 'libc', 'name'
            if not sub:
                sub = leftmost_kw(name.replace('_', ' ') + ' | ' + r['summ'])
                why = 'kw' if sub else None
            if not sub and GROUP.get(r['group'] or ''):
                sub, why = GROUP[r['group']], 'group'
        r['sub'], r['why'] = sub, why
    byimg = collections.defaultdict(list)
    for r in rows:
        if r['addr'] and r['sub']:
            byimg[r['image']].append((r['addr'], r['sub']))
    for k in byimg:
        byimg[k].sort()
    for r in rows:
        if r['sub'] or not r['addr']:
            continue
        L = byimg[r['image']]
        i = bisect.bisect(L, (r['addr'], ''))
        lo, hi = (L[i - 1] if i > 0 else None), (L[i] if i < len(L) else None)
        if lo and hi and lo[1] == hi[1]:
            r['sub'] = lo[1]
        else:
            r['sub'] = min([x for x in (lo, hi) if x], key=lambda x: abs(x[0] - r['addr']))[1]
        r['why'] = 'nbr'


# ---------------------------------------------------------------- inputs ------------------------------------
def make_list(cmd, env, base_dir):
    r = subprocess.run(cmd, capture_output=True, text=True, env=env)
    if r.returncode:
        sys.exit('make_layout_map: %s failed:\n%s' % (' '.join(cmd), r.stderr[-2000:]))
    out = set()
    for tok in re.findall(r'[^\s]+\.c\b', r.stdout):
        p = tok if os.path.isabs(tok) else os.path.join(base_dir, tok)
        out.add(os.path.realpath(p))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--tree', default='game')
    ap.add_argument('--out', default=os.path.join(HERE, 'layout_map.tsv'))
    a = ap.parse_args()
    tree = os.path.realpath(os.path.join(ROOT, a.tree))
    if not os.path.isdir(os.path.join(tree, 'ported')):
        sys.exit('make_layout_map: %s is not in the porting-era layout (no ported/)' % tree)
    env = dict(os.environ, GC_TREE=tree)
    import merge
    rel = lambda p: os.path.relpath(os.path.realpath(p), tree)
    tmp = tempfile.mkdtemp(prefix='layoutmap.')
    r = subprocess.run([sys.executable, os.path.join(ROOT, 'tools/port/merge.py'), '--out', tmp], env=env, capture_output=True, text=True)
    if r.returncode:
        sys.exit('merge.py failed: ' + r.stderr)
    prod = {rel(l.strip().rstrip('\\').strip()) for l in open(os.path.join(tmp, 'sources.mk')) if l.strip().startswith('/')}
    oracle = {}   # tree-relative file -> [suite]
    for f in make_list(['make', '-n', '-B', '-C', os.path.join(tree, 'ported'), 'oracle', 'BUILD=' + tmp + '/o'], env, os.path.join(tree, 'ported')):
        oracle.setdefault(rel(f), []).append('wave1')
    for b in BATCHES:
        for f in make_list(['make', '-n', '-B', '-C', os.path.join(tree, 'wave2', b), 'oracle', 'BUILD=' + tmp + '/' + b], env, os.path.join(tree, 'wave2', b)):
            oracle.setdefault(rel(f), []).append('wave2/' + b)
    shipped = {}
    for row in csv.reader((l for l in open(os.path.join(ROOT, 'tools/coverage/data/shipped_ports.tsv')) if not l.startswith('#')), delimiter='\t'):
        if row[0] != 'addr':
            shipped[int(row[0], 16)] = row[2]
    names = {}
    for row in csv.reader((l for l in open(os.path.join(HERE, 'function_names.tsv')) if not l.startswith('#')), delimiter='\t'):
        if row[0] != 'image':
            names[(row[0], int(row[1], 16))] = row
    levels = {}
    for row in csv.DictReader(open(os.path.join(ROOT, 'tools/coverage/data/levels.tsv')), delimiter='\t'):
        levels.setdefault(int(row['addr'], 16), row)
    overrides = {}
    for l in open(os.path.join(HERE, 'data', 'layout_overrides.tsv')):
        t = l.split()
        if len(t) >= 2 and not l.startswith('#'):
            overrides[t[0]] = t[1]

    tracked = subprocess.run(['git', '-C', ROOT, 'ls-files', '-z', os.path.relpath(tree, ROOT)], capture_output=True, text=True).stdout.split('\0')
    tracked = sorted(rel(os.path.join(ROOT, f)) for f in tracked if f)
    PORT_RE = re.compile(r'^(ported/gen/([a-z_]+)/|ported/overrides/|wave2/(\w+)/(gen|overrides|unvalidated)/)([^/]+\.c)$')
    ports = []
    for f in tracked:
        m = PORT_RE.match(f)
        if not m:
            continue
        inf = merge.infos(os.path.join(tree, f))
        if not inf:
            continue      # a batch registry table (registry.c / registry_all.c): test infrastructure, not a port
        sym, label, addr, sig, ret, origin = inf[0]
        lv = levels.get(addr, {})
        img = lv.get('image', '')
        nm = names.get((img, addr))
        ports.append(dict(file=f, addr=addr, image=img, cur=label, prop=nm[3] if nm else '', summ=nm[7] if nm else '',
                          group=m.group(2) or '', batch=m.group(3) or 'wave1', base=m.group(5),
                          prod=f in prod, oracle=oracle.get(f, []), addrs=[x[2] for x in inf]))
    classify(ports, overrides)
    # which copies stay: production's; a non-production copy is deleted when production runs that function from
    # another file (another port copy, or a hand port: shipped_ports.tsv), or when no build compiles it and another
    # copy of the function stays; the rest (validation-only ports of functions production does not run) stay,
    # under <subsystem>/unshipped/
    by_addr = collections.defaultdict(list)
    for p in ports:
        for ad in p['addrs']:
            by_addr[ad].append(p)
    KEPT_FIX = {'ported/hand/%s_adapters.c' % k: '%s/%s_adapters.c' % (v, k) for k, v in ADAPTER_SUB.items()}
    rows = []
    taken ={f for f in tracked if not PORT_RE.match(f)}     # hand-written files stay where they are
    for p in ports:
        if p['prod']:
            p['new'] = '%s/%s' % (p['sub'], p['base'])
            if p['new'] in taken:   # a hand-written file of the same name (race/race_init.c): the port gets _port
                p['new'] = '%s/%s_port.c' % (p['sub'], p['base'][:-2])
            taken.add(p['new'])
    for p in ports:
        if p['prod']:
            continue
        others = [q for ad in p['addrs'] for q in by_addr[ad] if q is not p]
        prodcopy = [q for q in others if q['prod']]
        tier = shipped.get(p['addr'], '-')
        if prodcopy:
            p['action'], p['kept'] = 'delete', prodcopy[0]['new']
            p['reason'] = 'production compiles %s' % prodcopy[0]['file']
        elif tier != '-' and tier.split()[0] in ('hand', 'shim'):
            src = re.search(r'\(([^\s)]+)', tier)
            k = src.group(1) if src else tier
            k = re.sub(r'^(gamecore|game)/', '', k)
            k = KEPT_FIX.get(k, k)
            p['action'], p['kept'], p['reason'] = 'delete', '@' + k, 'production runs the %s port (%s)' % (tier.split()[0], tier.split()[1])
        elif not p['oracle'] and others:
            p['action'], p['kept'], p['reason'] = 'delete', '', 'no build compiles it; another copy stays'
        else:
            p['action'], p['new'] = 'move', '%s/unshipped/%s' % (p['sub'], p['base'])
            p['reason'] = 'not shipped; validation-only (%s)' % ', '.join(p['oracle'])
    for p in ports:
        if not p['prod'] and p.get('action') == 'delete' and p['kept'] == '':
            kept = [q for ad in p['addrs'] for q in by_addr[ad] if q is not p and q.get('action') != 'delete']
            p['kept'] = kept[0]['new'] if kept else ''
    portmap = {p['file']: p for p in ports}

    def other_target(f):
        """new path of a tracked file that is not a port function file"""
        m = re.match(r'^ported/hand/hand_adapters\.c$', f)
        if m:
            return 'runtime/hand_adapters.c', 'runtime: the hand-adapter table machinery'
        m = re.match(r'^ported/hand/(\w+)_adapters\.(c|mk)$', f)
        if m:
            return '%s/%s_adapters.%s' % (ADAPTER_SUB[m.group(1)], m.group(1), m.group(2)), 'hand-adapter lane of this subsystem'
        if f.startswith('ported/rt/'):
            return 'runtime/' + f[len('ported/rt/'):], 'runtime'
        if f.startswith('ported/shims/'):
            return 'runtime/shims/' + f[len('ported/shims/'):], 'runtime: host shims of libultra/libc callees'
        if f == 'ported/Makefile':
            return 'runtime/Makefile', 'the production port library (libgamecore_ported.a) and its validation targets'
        if f.startswith('ported/gen/'):
            return 'tests/oracle/' + f[len('ported/gen/'):], 'wave-1 validation lists (registry.c / sources.mk / manifest)'
        if f == 'ported/overrides/README.md':
            return 'tests/oracle/OVERRIDES.md', 'the override policy of the wave-1 oracle'
        if f.startswith('ported/'):
            return 'tests/oracle/' + f[len('ported/'):], 'the wave-1 port oracle suite'
        if f == 'wave2/test.sh':
            return 'tests/oracle_all.sh', 'runs every batch oracle suite'
        m = re.match(r'^wave2/(\w+)/(gen|unvalidated)/(registry(_all)?\.c|sources\.mk)$', f)
        if m:
            return 'tests/oracle_%s/%s' % (m.group(1), m.group(3)), 'batch oracle registry / source list'
        m = re.match(r'^wave2/(\w+)/(.*)$', f)
        if m:
            return 'tests/oracle_%s/%s' % (m.group(1), m.group(2)), 'the batch port oracle suite'
        return f, ''

    for f in tracked:
        if f in portmap:
            p = portmap[f]
            if p['prod']:
                rows.append((f, p['new'], 'move', '', p['sub'], '%s; production (%s)' % (p['why'], p['batch'])))
            elif p['action'] == 'delete':
                rows.append((f, '', 'delete', p['kept'], p['sub'], '%s; %s' % (p['why'], p['reason'])))
            else:
                rows.append((f, p['new'], 'move', '', p['sub'], '%s; %s' % (p['why'], p['reason'])))
        else:
            new, why = other_target(f)
            rows.append((f, new, 'same' if new == f else 'move', '', new.split('/')[0] if new != f else '', why))
    # generated build files that become checked-in files
    gen = [('@build/merge/registry_prod.c', 'runtime/registry_prod.c', 'tools/port/merge.py: the production dispatch table'),
           ('@build/merge/sources.mk', 'runtime/ports.mk', 'tools/port/merge.py: production port sources (PP_PROD_SRCS), tree-relative'),
           ('@build/merge/manifest.tsv', 'runtime/manifest.tsv', 'tools/port/merge.py: addr name sig ret origin part source'),
           ('@build/merge/merge.log', 'runtime/merge.log', 'tools/port/merge.py: what was excluded / admitted'),
           ('@build/gen_hand/hand_discovered.c', 'runtime/hand_discovered.c', 'ported/Makefile: hand-adapter lane registration')]
    for o, n, w in gen:
        rows.append((o, n, 'generated', '', 'runtime', w))
    # directory rules for untracked data (fixtures): the directories that move as a whole
    dirs = [('ported/test/', 'tests/oracle/test/'), ('ported/coverage/', 'tests/oracle/coverage/'), ('ported/', 'tests/oracle/')]
    for b in BATCHES:
        dirs.append(('wave2/%s/' % b, 'tests/oracle_%s/' % b))
    for o, n in dirs:
        rows.append((o, n, 'dir', '', 'tests', 'untracked data (fixtures) under this directory'))
    # collisions
    seen = {}
    for r in rows:
        if r[2] in ('move', 'same', 'generated') and r[1]:
            if r[1] in seen:
                print('COLLISION %s and %s both map to %s' % (seen[r[1]], r[0], r[1]))
            seen[r[1]] = r[0]
    with open(a.out, 'w') as fo:
        fo.write('# tools/refactor/layout_map.tsv — phase 1 step 1 layout (docs/133), written by tools/refactor/make_layout_map.py.\n'
                 '# Tree-relative paths (gamecore/ and game/ alike). Applied by tools/refactor/apply_layout.py; read by tools/refactor/layout.py.\n'
                 '# action: same | move | delete (kept = the copy that stays, new path; @<file> = a hand/shim port production runs) | generated (old = @build/...) | dir (untracked data)\n')
        fo.write('old\tnew\taction\tkept\tsubsystem\twhy\n')
        for r in rows:
            fo.write('\t'.join(r) + '\n')
    c = collections.Counter(r[2] for r in rows)
    print('layout_map: %d rows (%s) -> %s' % (len(rows), ', '.join('%s %d' % kv for kv in sorted(c.items())), os.path.relpath(a.out, ROOT)))
    sub = collections.Counter(r[4] for r in rows if r[2] == 'move' and r[0] in portmap)
    print('ports by subsystem: ' + ', '.join('%s %d' % kv for kv in sorted(sub.items())))


if __name__ == '__main__':
    main()
