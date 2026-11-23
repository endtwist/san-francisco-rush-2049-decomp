#!/usr/bin/env python3
"""tools/native/rest4_plan.py -- plan of the fourth round of the rest of the native conversion (code only).

    python3 tools/native/rest4_plan.py          (from the repo root; writes tools/native/rest4_plan.json)

Reuses the measurement of tools/native/rest3_plan.py (same audit patterns, same raw-line counting, so the totals reconcile with
tools/native/end_state_audit.py) and adds:
  1. hits    every remaining addr / cpu / dispatch / image hit outside the test class, by file and function (integrator files included)
  2. rom     the ROM / overlay functions without a C definition (strict: no registration, no function of that name, its pp_ / nat_ form or
             its `ROM: 0xADDR name (= alias)` comment anywhere in game/), the blocks of ROM functions whose C is a loud stub, and the
             functions whose only C lives in files the integrator deletes (boot kernel mirror, shims, hand adapters) with the lane that
             writes their end-state definition
  3. iface   callees that still take or return an N64 address (rest3_plan.iface_section); a callee whose caller set cannot stay inside one
             lane under the lane limits is a hub callee: its definition lane writes the typed interface and every other lane uses it
             through the contract written in the plan
  4. lanes   at most 24 lanes of whole files, no lane over 25 files or 150 audit hits (addr + cpu + dispatch + image); the dedicated lanes
             first (kernel, pak / SI / PIF, resources, no-C functions, registry call sites by subsystem, memory-image readers, first-race crash)
  5. early   tools/native/early_test.json of the branch native/early-test (failures by function / file become lanes) when it exists
"""
import collections, csv, fnmatch, json, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import rest3_plan as R          # chdirs to the repo root
import end_state_audit as E

BRANCH = 'native/rest4-plan'
BASE = 'native/rest3 272c1bbe087a928ba1ac39cb38c38c655804674b'
MAX_FILES, MAX_HITS, MAX_LANES = 25, 150, 24
HIT_CATS = ('addr', 'cpu', 'dispatch', 'image')

# files the integrator deletes or rewrites last (address view, registry, glue): not lanes
INTEG = re.compile(r'^game/(runtime/|core/|native/(native_ser\.c|nat\.h|nat_stage\.h|native_layout\.c|types\.h|nat_args\.h|nat_thunk\w*\.h|nat_buf\.h|nat_links\.h|nat_nb\.h|nat_bridge\.[ch])$)')
# files whose C definitions disappear with the integrator step (the definitions they hold need an end-state home in a lane)
GLUE = re.compile(r'^game/(runtime/|core/os_shim\.c|boot/)')


def hits(t):
    return sum(t[c] for c in HIT_CATS)


# ------------------------------------------------------------------------------------------------------------------ seeds
def L(*pats):
    return list(pats)


SEEDS = [
    ('kernel', 'kernel: threads, message queues, timers, scheduler and the PI / SP / VI devices as native platform code (typed handles)', L(
        'game/boot/boot_os.c', 'game/boot/boot_sched.c', 'game/boot/boot_vi.c', 'game/libultra/*',
        'game/native/nat_platform.c', 'game/native/nat_platform.h', 'game/native/nat_locks.c', 'game/native/nat_locks.h',
        'game/native/nat_lock_ids.h', 'game/native/nat_host.c', 'game/native/nat_host.h', 'game/native/nat_dispatch.h')),
    ('spine', 'boot spine: main, idle / game / render / loader thread entries, game_init, the ROM-address callbacks and frame callbacks', L(
        'game/boot/boot_spine.c', 'game/boot/boot_adapters.c', 'game/boot/boot.h', 'game/boot/boot_overlay.c', 'game/boot/game_late_init.c',
        'game/boot/viewport_setup.c', 'game/boot/title_pos_calc.c', 'game/boot/frame_callback_add.c', 'game/boot/frame_callbacks_init.c',
        'game/boot/callback_init.c', 'game/boot/callback_return_true.c', 'game/boot/struct_callback_init.c', 'game/boot/blit_hide_callback.c',
        'game/boot/sfx_flag_set_effects_volume.c')),
    ('queues', 'queues and threads that converted units name by literal address (audio, sound command, pad, DMA, rumble, pak, input frame) and the sound / online boot files', L(
        'game/audio/audio_thread.c', 'game/audio/audio_thread.h', 'game/audio/audio_thread_main.c', 'game/audio/sound_cmd_thread.c',
        'game/audio/audio_init.c', 'game/audio/audio_task_submit.c', 'game/audio/musyx/hw_ai_init.c', 'game/audio/musyx/hw_ai_thread.c',
        'game/modes/frame_submit_and_poll_inputs.c', 'game/modes/playgame_state_change.c', 'game/save/rumble_thread_main.c',
        'game/save/pak_system_init.c', 'game/memory/dma_thread_main.c', 'game/memory/dma_list_start.c', 'game/memory/dma_list_next.c',
        'game/input/pad_init.c', 'game/boot/boot_gfx.c', 'game/boot/boot_online.c')),
    ('pak', 'Controller Pak / SI / PIF path as native platform code (boot_libultra, boot_pfs, boot_pak) and the pak callers', L(
        'game/boot/boot_libultra.c', 'game/boot/boot_pfs_rom.c', 'game/boot/boot_pfs.c', 'game/boot/boot_pfs.h', 'game/boot/boot_pak.c',
        'game/save/pak_*', 'game/save/ghost_*', 'game/save/circuit_*', 'game/save/code_bits_*')),
    ('resources', 'resource parsing (race_load, boot_res, res_slot_fixup, res_chunks_init) onto game/native/loaders with typed records', L(
        'game/race/race_load.c', 'game/boot/boot_res.c', 'game/memory/res_*', 'game/memory/rom_addr_to_pi.c', 'game/memory/resource_alloc_init.c',
        'game/memory/frontend_res_ensure_active.c', 'game/memory/overlay_b_load.c', 'game/memory/game_load_overlay.c',
        'game/native/loaders/*', 'game/native/nat_res.c', 'game/native/nat_res.h', 'game/native/nat_res_fill.c', 'game/native/nat_res_typed.c',
        'game/native/nat_res_typed.h', 'game/native/nat_reschunks.h', 'game/save/lang_res_swap.c')),
    ('inflate', 'boot_inflate.c: the ROM inflate onto a typed native decoder (one file, 176 audit hits)', L('game/boot/boot_inflate.c')),
    ('hub', 'hub callee interfaces: heap and scene-node callees that many files call get typed interfaces; every other lane uses them', L(
        'game/memory/heap_*', 'game/native/nat_heap.c', 'game/native/nat_heap.h', 'game/audio/heap_block_use_count_adjust.c',
        'game/render/heap_free_locked_tail.c', 'game/frontend/heap_block_resize.c', 'game/render/scene_node_create.c',
        'game/render/scene_node_tex_set.c', 'game/render/scene_node_fields_1a_1c_set.c', 'game/physics/scene_node_create_for_views.c',
        'game/math/sign_extend_call.c')),
    ('battle', 'battle overlay (game/battle): the RDRAM mirror accessors of bx_mem.h, the ROM-address call gate bx_ext, the inside-parent functions', L(
        'game/battle/*', 'game/hud/hud_icons_task.c')),
    ('noc', 'ROM code without a C definition (compiler-support routines, the highscore tail, the wheel special-surface block) and the track RDRAM mirror', L(
        'game/track/track_collision.c', 'game/track/track_collision.h', 'game/track/track_mem.c', 'game/track/track_mem.h',
        'game/track/track_render.c', 'game/track/track_render.h', 'game/frontend/fe10_ptend.c')),
    ('lib', 'libc / libm / libgu / vsprintf shim functions as native code (their only C is runtime/shims)', L(
        'game/libc/*', 'game/math/*', 'game/native/nat_vsprintf.h', 'game/native/nat_str.h')),
    ('image', 'memory-image readers: display-list reader, mixer, Mac bridge (gcb.c and the Swift files)', L(
        'game/render/rdl*', 'game/render/dl_bytes.h', 'game/audio/mixer.c', 'game/audio/mixer.h', 'game/audio/audio_out.c',
        'game/audio/audio_out.h', 'game/audio/musyx/musyx_native.h')),
    ('crash', 'first-race crash: the NaN in the AnimObj matrix that scene_mtx_instance reads (find the writer, fix the cause)', L(
        'game/render/scene_mtx_instance.c', 'game/camera/anim_object_start.c', 'game/camera/camera_scene_dir_get.c',
        'game/camera/camera_scene_trigger_update.c', 'game/camera/camera_native.h', 'game/objects/anim_path_reset.c',
        'game/math/quat_to_mat3.c', 'game/audio/venue_placements_spawn.c', 'game/frontend/fe10_attract.c',
        'game/race/race_car_object_hit_test.c')),
]
ALWAYS = ('kernel', 'spine', 'noc', 'crash', 'inflate', 'image', 'battle')   # every file of these seeds is a lane file, hit or not
EXPLICIT = ('game/race/race_load.c', 'game/boot/boot_res.c', 'game/memory/res_slot_fixup.c', 'game/memory/res_chunks_init.c')
# precedence: the first seed that matches wins, except that these files are pinned
PIN = {'game/math/sign_extend_call.c': 'hub', 'game/math/quat_to_mat3.c': 'crash'}

# subsystem lanes for every file no seed takes: (key, directories, number of lanes)
SUBSYSTEMS = [
    ('fe', 'frontend (including the frontend ports in game/boot)', ('frontend',), ('game/boot/boot_frontend.c', 'game/boot/boot_menu.c', 'game/boot/boot_mode.c', 'game/boot/boot_players.c')),
    ('au', 'audio and MusyX', ('audio',), ()),
    ('rt', 'render, camera, hud, track, race, objects', ('render', 'camera', 'hud', 'track', 'race', 'objects'), ()),
    ('pm', 'physics, cars, ai, input, modes, crash, unlocks, memory, math, native and the rest', ('physics', 'cars', 'ai', 'input', 'modes', 'crash', 'unlocks', 'debugmenu', 'memory', 'native', 'inflate', 'save', 'math', 'libc', 'boot', 'libultra'), ()),
]
DIR_ORDER = ['frontend', 'audio', 'render', 'camera', 'hud', 'track', 'race', 'objects', 'physics', 'cars', 'ai', 'input', 'modes', 'crash', 'unlocks',
             'debugmenu', 'memory', 'native', 'inflate', 'save', 'math', 'libc', 'boot', 'libultra']


def seed_of(p):
    if p in PIN:
        return PIN[p]
    for key, _t, pats in SEEDS:
        for pat in pats:
            if fnmatch.fnmatch(p, pat):
                return key
    return None


# ------------------------------------------------------------------------------------------------------------------ rom section
def alias_map(meas):
    al = collections.defaultdict(set)
    for p, d in meas.items():
        for m in re.finditer(r'ROM:\s*0x(80[0-9A-Fa-f]{6})\s+(\w+)\s*\(=\s*(\w+)\)', d['text']):
            al[int(m.group(1), 16)].add(m.group(3))
    return al


def name_variants(n):
    s = {n, 'pp_' + n, 'nat_' + n, 'pp_hand_' + n}
    s |= {n.lstrip('_'), 'pp_' + n.lstrip('_'), 'nat_' + n.lstrip('_')}
    return s


def rom_report(files, meas, lane_of, ids_by_key):
    rom = R.rom_section(files, meas)
    defs = collections.defaultdict(list)
    for p, d in meas.items():
        for u in d['units']:
            if u['kind'] == 'func':
                defs[u['name']].append('%s:%d' % (p, u['start']))
    al = alias_map(meas)
    inv = list(csv.DictReader(open('tools/coverage/data/functions.csv')))
    byaddr = collections.defaultdict(list)
    for r in inv:
        byaddr[int(r['addr'], 16)].append(r)
    decisions = {}
    for l in list(open('tools/native/design_decisions.tsv'))[1:]:
        f = l.rstrip('\n').split('\t')
        decisions[f[0]] = (f[1], f[2], f[3][:200])
    # (1) strict: no registration and no function of that name / pp_ / nat_ form / ROM-comment alias anywhere
    strict, typed_unconnected = [], []
    for r in rom['live_without_registration']:
        a = int(r['addr'], 16)
        names = {r['name']} | al.get(a, set())
        vs = set()
        for n in names:
            vs |= name_variants(n)
        found = sorted({d for v in vs for d in defs.get(v, [])})
        hx = re.compile(r'(?i)(?:^|_)%s(?:_|$)' % r['addr'][2:])
        found += sorted({d for n, ds in defs.items() if hx.search(n) for d in ds})
        d = decisions.get(r['name'])
        row = {'image': r['image'], 'address': r['addr'], 'name': r['name'], 'size': r['size'], 'subsystem': r['subsystem'], 'reach': r['reach'],
               'decision': ('%s / %s: %s' % d) if d else None}
        if found:
            row['c_definitions'] = found[:4]
            typed_unconnected.append(row)
        else:
            strict.append(row)
    # (2) code blocks of ROM functions whose C is a loud stub
    stubs = []
    srx = re.compile(r'STUB:|GC_STUB\s*\(|not decompiled')
    for p, d in sorted(meas.items()):
        if d['class'] == 'test' or INTEG.match(p) or p.startswith('game/runtime/'):
            continue
        for ln, line in enumerate(d['text'].split('\n'), 1):
            if srx.search(line) and 'fprintf(stderr' in line:
                stubs.append({'file': p, 'line': ln, 'text': line.strip()[:170], 'compiled': p in E.PROD})
    # (3) served only by deleted glue, with no surviving same-name definition
    glue_only = []
    for a, fs in sorted(rom['served'].items()):
        if not all(GLUE.match(f) for f in fs):
            continue
        rs = byaddr.get(a)
        nm = rs[0]['name'] if rs else None
        names = ({nm} if nm else set()) | al.get(a, set())
        vs = set()
        for n in names:
            vs |= name_variants(n)
        surv = sorted({d for v in vs for d in defs.get(v, []) if not GLUE.match(d.split(':')[0])})
        if surv:
            continue
        f0 = sorted(fs)[0]
        lane = lane_of.get(f0)
        note = None
        if lane is None and f0.startswith('game/runtime/shims'):
            lane = ids_by_key['kernel'] if re.match(r'(os|__os|vi|update_viewport)', nm or '') else ids_by_key['lib']
        elif lane is None and f0 == 'game/runtime/hand_adapters.c':
            lane = 'integrator'
            note = 'hand adapter: the C of this function exists under another name in a hand port; the adapter is deleted with the registry'
        glue_only.append({'address': '0x%08X' % a, 'name': nm, 'image': rs[0]['image'] if rs else None, 'size': int(rs[0]['size']) if rs else None,
                          'files': sorted(fs), 'lane': lane, 'note': note})
    # computed / observed targets that are not a function entry of the inventory
    entries = set(byaddr)
    not_entry = sorted(a for a in rom['reached'] if a not in entries)
    return rom, strict, typed_unconnected, stubs, glue_only, not_entry


# ------------------------------------------------------------------------------------------------------------------ lanes
def build():
    files = R.load_files()
    meas = R.measure(files)
    rows = R.iface_section(meas, R.rom_section(files, meas))
    scope_hits = {p for p, d in meas.items() if hits(d['tot']) > 0 or d['tot']['macrocall'] > 0}
    ok_rows = [x for x in rows if not x['typed_alternative'] and not INTEG.match(x['file'])]
    # scope: files with a hit or a registry site, every seed file that exists, the callee files and the callers of an address-interface callee
    scope = {p for p in scope_hits if not INTEG.match(p)}
    for p in meas:
        if not INTEG.match(p) and seed_of(p) and p not in scope and seed_of(p) not in ('image', 'lib', 'hub', 'resources', 'pak', 'queues') and False:
            scope.add(p)
    for x in ok_rows:
        scope.add(x['file'])
        for q in list(x['callers']) + list(x['registry_files']):
            if q in meas and not INTEG.match(q):
                scope.add(q)
    # seeded files outside the hit sets still belong to their lane when they define or call a changed interface; seed files with no hit at
    # all are only taken for lanes whose job names them
    for key in ALWAYS:
        for _k, _t, pats in SEEDS:
            if _k == key:
                for p in meas:
                    if any(fnmatch.fnmatch(p, pat) for pat in pats) and not INTEG.match(p):
                        scope.add(p)
    scope |= {p for p in EXPLICIT if p in meas}
    scope = {p for p in scope if p in meas}
    seed = {p: seed_of(p) for p in scope}
    # hub rows: the callee file is in the hub lane
    hub_rows = [x for x in ok_rows if seed.get(x['file']) == 'hub']
    # connected atoms: callee + callers of every other row; a component that breaks a limit loses its widest row to the contract list
    contract = list(hub_rows)
    live = [x for x in ok_rows if x not in hub_rows]

    def components(rs):
        par = {}

        def find(a):
            while par.setdefault(a, a) != a:
                par[a] = par[par[a]]
                a = par[a]
            return a
        for p in scope:
            find(p)
        for x in rs:
            for q in list(x['callers']) + list(x['registry_files']):
                if q in scope:
                    par[find(x['file'])] = find(q)
        comp = collections.defaultdict(list)
        for p in scope:
            comp[find(p)].append(p)
        return comp

    def nfiles(x):
        return len([q for q in x['callers'] if q in scope])

    while True:
        comp = components(live)
        bad = None
        for k, fl in comp.items():
            seeds_in = {seed[p] for p in fl if seed[p]}
            if len(fl) > MAX_FILES or len(seeds_in) > 1 or sum(hits(meas[p]['tot']) for p in fl) > MAX_HITS:
                if len(fl) == 1:
                    continue
                fs = set(fl)
                cand = [x for x in live if x['file'] in fs]
                if cand:
                    bad = max(cand, key=nfiles)
                    break
        if not bad:
            break
        live.remove(bad)
        contract.append(bad)
    while True:
        comp = components(live)
        atoms = []
        for fl in comp.values():
            sd = sorted({seed[p] for p in fl if seed[p]})
            atoms.append({'files': sorted(fl), 'seed': sd[0] if sd else None})
        tot_files, tot_hits = collections.Counter(), collections.Counter()
        for a in atoms:
            if a['seed']:
                tot_files[a['seed']] += len(a['files'])
                tot_hits[a['seed']] += sum(hits(meas[p]['tot']) for p in a['files'])
        over = [k for k in tot_files if (tot_files[k] > MAX_FILES or (tot_hits[k] > MAX_HITS and k != 'inflate'))]
        if not over:
            break
        # break the widest row of the atom that brings the most unseeded files into an over-limit lane
        cand = [a for a in atoms if a['seed'] in over and any(not seed[p] for p in a['files'])]
        if not cand:
            raise SystemExit('lane %s over limit with seeded files only' % over)
        a = max(cand, key=lambda a: sum(1 for p in a['files'] if not seed[p]))
        fs = set(a['files'])
        rs = [x for x in live if x['file'] in fs]
        if not rs:
            # an atom without a live row cannot be bigger than one file: drop its unseeded file from the lane scope
            raise SystemExit('no row to break in %s' % a['files'][:3])
        bad = max(rs, key=nfiles)
        live.remove(bad)
        contract.append(bad)
    wt = {p: 3 * hits(meas[p]['tot']) + 2 * meas[p]['tot']['macrocall'] + 1 for p in scope}
    # seeded lanes
    lanes = []
    ids = {}
    for key, title, _pats in SEEDS:
        ids[key] = 'L%02d' % (len(lanes) + 1)
        lanes.append({'key': key, 'title': title, 'files': [], 'kind': 'dedicated'})
    by_key = {l['key']: l for l in lanes}
    unseeded = []
    for a in atoms:
        if a['seed']:
            by_key[a['seed']]['files'] += a['files']
        else:
            unseeded.append(a)

    def subsystem_of(p):
        d = p.split('/')[1]
        for key, title, dirs, extra in SUBSYSTEMS:
            if p in extra:
                return key
        for key, title, dirs, extra in SUBSYSTEMS:
            if d in dirs:
                return key
        return 'pm'
    groups = collections.defaultdict(list)
    for a in unseeded:
        c = collections.Counter(subsystem_of(p) for p in a['files'])
        groups[c.most_common(1)[0][0]].append(a)

    def akey(a):
        p = a['files'][0]
        d = p.split('/')[1]
        return (DIR_ORDER.index(d) if d in DIR_ORDER else 99, p)
    for key, title, dirs, extra in SUBSYSTEMS:
        atoms_g = sorted(groups[key], key=akey)
        nf = sum(len(a['files']) for a in atoms_g)
        nh = sum(hits(meas[p]['tot']) for a in atoms_g for p in a['files'])
        n = max(1, -(-nf // MAX_FILES), -(-nh // MAX_HITS))
        while True:
            target = -(-nf // n)
            sub, cur = [], []
            ok = True
            for a in atoms_g:
                if cur and len(cur) + len(a['files']) > target and len(sub) < n - 1:
                    sub.append(cur)
                    cur = []
                cur = cur + a['files']
            sub.append(cur)
            if all(len(x) <= MAX_FILES and sum(hits(meas[p]['tot']) for p in x) <= MAX_HITS for x in sub):
                break
            # first-fit decreasing over n lanes when the sequential fill breaks a limit
            bins = [[] for _ in range(n)]
            good = True
            for a in sorted(atoms_g, key=lambda a: (-len(a['files']), a['files'][0])):
                fit = [b for b in bins if len(b) + len(a['files']) <= MAX_FILES and
                       sum(hits(meas[p]['tot']) for p in b + a['files']) <= MAX_HITS]
                if not fit:
                    good = False
                    break
                min(fit, key=len).extend(a['files'])
            if good:
                sub = [sorted(b) for b in bins if b]
                break
            n += 1
        print('subsystem', key, 'files', nf, 'lanes', len(sub), [len(x) for x in sub], file=sys.stderr)
        for i, fl in enumerate(sub):
            ids[key + str(i)] = 'L%02d' % (len(lanes) + 1)
            lanes.append({'key': key + (chr(ord('a') + i) if len(sub) > 1 else ''),
                          'title': 'registry call sites and address uses of %s%s' % (title, (' (part %d of %d)' % (i + 1, len(sub))) if len(sub) > 1 else ''),
                          'files': list(fl), 'kind': 'subsystem'})
    # balance the subsystem lanes of one subsystem by moving single-file atoms is not needed: first-fit by weight keeps them within a few percent
    assert len(lanes) <= MAX_LANES, len(lanes)
    return files, meas, rows, scope, lanes, hub_rows, contract, wt


EXTRA_FILES = {
    'image': ['Rush2049-Mac/Sources/GameCoreBridge/gcb.c', 'Rush2049-Mac/Sources/GameCoreBridge/gcb_unlock_all.h', 'Rush2049-Mac/Sources/GameCoreBridge/include',
              'Rush2049-Mac/Sources/RenderHLE', 'Rush2049-Mac/Sources/Game/GameCore.swift', 'Rush2049-Mac/Sources/Game/Game.swift',
              'Rush2049-Mac/Sources/Game/SelfTest.swift', 'Rush2049-Mac/Tests/Rush2049Tests/GameCoreTests.swift'],
    'noc': ['tools/native/design_decisions.tsv'],
    'crash': ['tools/native/heap_types.spec', 'tools/native/pointer_types_extra.tsv'],
}

SPECIFIC = {
    'kernel': [
        'The N64 kernel as native platform code in game/native/nat_platform.c (with nat_host.c and nat_locks.c): threads, message queues, event queues, timers, the scheduler (osCreateScheduler, __sc*), the VI manager and the SP / DP / PI / SI device access are typed handles (OSThread, OSMesgQueue, OSTimer, OSPiHandle). A thread starts from a function pointer, never from a ROM address; no queue or thread has an N64 address. boot_os.c (110 addr and 4 image hits) and boot_sched.c are rewritten as that code. The libultra functions that have typed C in game/libultra and that nothing calls (`typed_c_to_connect`: os_thread.c, os_exception.c, os_cpu.c, os_dev.c, os_vi.c) are connected: the platform calls them and no other code does the same work.',
        'Every wait or send on a queue that the emulated kernel creates and that nat_host.c now owns (font, sound command, heap, input, pak, audio) uses the host lock. rest3 found one such queue only by running the game (the pad thread blocked on 0x801497D0 after the pak lock moved). Read every os*Mesg and lock site of the files in this lane and of the queues lane and the spine lane and give every user of one object the same lock.',
        'The ROM functions of `glue_functions` (osCreateViManager, osViSetMode, osSpTask*, osPiStartDma, osSetIntMask, __osDisableInt / __osRestoreInt, osInitialize, osCreatePiManager, viMgrMain, osVirtualToPhysical, osScAddClient, viUpdateTime, viGetTimeToDeadline, viDeadlinePassed, update_viewport and the others listed) get their end-state definition here, typed; nothing in this lane keeps a ROM address. The kernel is three lanes (this one, spine, queues) because boot_os.c (114 hits) and boot_spine.c (127 hits) together are over the 150-hit limit.'],
    'spine': [
        'boot_spine.c (121 addr, 5 dispatch, 70 registry sites), boot_adapters.c and the ROM-address callback files: main, idle_thread_entry, game_init, game_thread, game_loop, render_thread_entry, loader_thread_main, pad_read, voice_manager_start, the decomp lock functions and the frame and struct callbacks become native C functions started and registered by function pointer (thread entries, callback tables as function-pointer members). boot_overlay.c (the overlay wrapper with pp_unported_call) is replaced by direct calls: overlays do not exist natively.',
        'boot.h is owned by this lane only; the kernel lane and the queues lane ask for changes in their notes and do not edit it.'],
    'queues': [
        'The converted units that name a queue or thread by literal address (audio_thread, audio_thread_main, audio_init, hw_ai_init, hw_ai_thread, sound_cmd_thread, audio_task_submit, pad_init, dma_thread_main, rumble_thread_main, pak_system_init, frame_submit_and_poll_inputs, playgame_state_change: osCreateMesgQueue / osSendMesg / osRecvMesg / osCreateThread / osStartThread on 0x80xxxxxx) hold typed queue and thread handles of nat_platform.h (names from the kernel lane: create them in one platform init function and pass them by pointer).',
        'boot_gfx.c (26 addr, 4 dispatch) and boot_online.c (37 addr, 6 dispatch) become native platform and network code; the sound lock queue that boot_gfx creates is the NAT_LOCK_SOUND lock only.'],
    'pak': [
        'boot_libultra.c (controller and SI: __osContGetInitData, osContStartReadData, __osPackRequestData, __osSi*, and the timers osSetTimer, __osInsertTimer, __osTimerInterrupt), boot_pfs_rom.c (the PFS routines: __osPfs*, __osCont*Ram*, __osRepairPackId, __osGetId, __osSumcalc), boot_pfs.c / boot_pfs.h and boot_pak.c as native platform code on typed OSPfs / OSPfsState / OSContStatus / OSContPad and the 32 KB pak image of nat_platform.h. SI, PIF and pak access are host calls, not emulated PIF RAM at an address.',
        'The pak callers (save/pak_*, ghost_*, circuit_*, code_bits_* and the frontend ghost files of this lane) call the typed osPfs* functions of nat_platform.c; the pf_* registry entries are deleted by the integrator after this lane.'],
    'resources': [
        'race_load.c (setup-done byte 0x80143A10, the ghost header and list tables), boot_res.c (boot_res_load_by_rom, boot_res_pi_read), res_slot_fixup.c and res_chunks_init.c read typed records of game/native/loaders (nl_res.c, nl_objs.c, nl_dl.c ...) and nat_res.h: spec roots and record types in tools/native/heap_types.spec where a loader word has none, native members in the readers; no ROM address and no destination address as an argument (a typed buffer or record).'],
    'inflate': [
        'boot_inflate.c is the ROM inflate (huft_build, inflate_codes, inflate_dynamic, inflate_fixed, inflate_stored, inflate_block, inflate_loop, inflate_refill, huft_alloc, huft_pool_init) over emulated memory with 172 address uses: replace it by a typed native decoder (byte buffers in and out, the huffman tables as native arrays), identical in output and in the bytes it consumes; the inflate_rom / inflate_ram callers take buffers. The file has 176 audit hits, over the 150 limit, and cannot be split across lanes: it is the only file of this lane.'],
    'hub': [
        'Hub callee interfaces (the `contracts_owned` rows: heap_free, pp_heap_free_locked, pp_heap_block_size, pp_heap_block_use_count_adjust, heap_alloc_at, heap_block_alloc, heap_free_locked_tail, pp_heap_block_resize, scene_node_create, pp_scene_node_tex_set, scene_node_fields_1a_1c_set, scene_node_create_for_views, pp_sign_extend_call, nat_heap_*): each takes and returns typed pointers (a block or payload pointer, a scene record pointer, a texture pointer) under the same exported name; this lane converts its own callers and every other lane calls the typed function. The old integer entries stay until the integrator step.'],
    'battle': [
        'The battle overlay: bx_mem.h (BU8 ... WF32 over the RDRAM mirror), bx_mem.c, bx_ext.h / bx_ext_pp.c (the call gate into main-image ROM code by address) and battle_adapters.c become typed battle state and direct calls of the main-image functions. The inside-parent functions (b_8038A95C_hud_release, b_8038D200_place_object and the five others in `rom.typed_c_exists_but_nothing_calls_it` with battle names) keep their C as ordinary functions called by their parents.'],
    'noc': [
        'ROM code with no C definition (`rom.no_c_definition`): (1) the wheel special-surface block of entity_update 0x800C6F20..0x800C7018 (the STUB in track_collision.c, surfaces 3, 4 and 7 when out[1] < 0.25): write it in C from the ROM disassembly (tools/dc) with its gates (race slot table 0x80152818 +0x358 / +0x359, car + 0x6C4 == -1, game mode word 0x8014A110) and its calls to car_respawn_start, fe_car_models_reset and snd_play; (2) highscore_entry_anim 0x80104A58 is the tail of highscore_name_entry_draw: its instructions are inside that function in fe10_ptend.c (7 dispatch hits there): give them a typed C home with no registry call; (3) the four compiler-support routines (__floatundisf, __udivdi3, __ashldi3, __muldi3) are C operators: grep that no source of game/ names them as a function and keep the decision rows. The track RDRAM mirror (track_mem.*, track_render.*, track_collision.*) moves onto typed native track records.'],
    'lib': [
        'The libc, libm, libgu and formatting functions whose only C is runtime/shims (the `glue_functions` rows: sinf, cosf, sqrtf, modf, modff, __isnan, __isinf, vsprintf, __ecvt_internal, __round_helper, memcpy, memset, memchr, strlen, bcopy, bzero_alt, bcmp, guOrtho, guPerspective, guLookAtF, guMtxF2L, guMtxIdentF, guMtxIdent) get typed native definitions bit for bit with the ROM (its sinf, cosf and vsprintf, not the host libm): new files game/native/nat_libm.c, nat_libc.c, nat_gu.c and nat_lib.h, named nat_<ROM name>. The registry macro sites of every other lane call them (the contract is the name with a typed-pointer prototype).'],
    'image': [
        'Memory-image readers: the display-list reader (rdl_live.c, rdl_interp.c, rdl_tmem.c, rdl_blend.c, rdl_driver.c, rdl*.h, dl_bytes.h) takes a native display-list command array (GBI commands as native structs) instead of an 8 MB RDRAM image and N64 address words; the mixer (mixer.c, audio_out.c) reads the native AudioBlocks that hw_task_submit hands to nat_audio_task_submit; gcb.c of the Mac bridge (gcb_hle_build / gcb_hle_build_ex take the array, not an 8 MB copy; the pad_read stage; nat_audio_set_sink) and the Swift renderer files in `extra_files` follow; GCB_STEP_HANDPHYS and useHandPhysics are removed from the four Swift files.'],
    'crash': [
        'First-race crash: race.txt dies in the first racing frame in scene_mtx_instance (render/scene_mtx_instance.c) with a float-to-integer fault. The matrix of a path-animated level object (scene node 36878, bank 36 record 14, flags 0x20) reads `0.866025 -0 nan -2.8e-45 1 -0 -0.5 -0 0.866025` where `0.866 0 0.5 0 1 0 -0.5 0 0.866` belongs: the diagonal and two cosine terms are right, the rest is a NaN, a denormal and signed zeros. Find the writer of that AnimObj matrix and fix the cause, not the reader. Writers: anim_object_start (camera/), anim_path_reset (objects/), quat_to_mat3 (math/), anim_scene_key, venue_placements_spawn, fe10_attract. The pool bytes are also read through the Target and AnimObj views (tools/native/heap_types.spec: struct AnimObj at line 1965, struct Target at line 1842; the dormant views of rest2 are the first suspect, then the key words). Evidence by code reading: the spec offsets against the ROM disassembly of the writers (tools/dc), then the fix in the spec or the writer. No test run in this phase: the build is the check.'],
}


def attach_tasks(out_lanes, by_key, rows, contract, hub_rows, lane_of, glue_only, typed_unc, strict, stubs, rom):
    contracts = [x for x in contract if {lane_of.get(q) for q in list(x['callers']) + list(x['registry_files'])} - {None, lane_of.get(x['file'])}]
    for l in out_lanes:
        t = l['totals']
        l['glue_functions'] = [g for g in glue_only if g['lane'] == l['id']]
        mine = {f['file'] for f in l['files']}
        used = []
        for x in contracts:
            if x['file'] in mine:
                continue
            if any(q in mine for q in list(x['callers']) + list(x['registry_files'])):
                used.append({'function': x['function'], 'owner_lane': lane_of.get(x['file'])})
        l['contracts_used'] = used
        l['contracts_owned'] = [x['function'] for x in contracts if x['file'] in mine]
        l['after'] = []
        l['tasks'] = [
            'Convert every function listed for these files in `hits.by_file` (addr %d, dispatch %d, image %d, cpu %d): native structs, typed pointers, real locals, structured control flow; no pp_ld_ / pp_st_ / pp_p / pp_copy / pp_zero, no nat_mem_*, no NAT_FRAME_ADDR / SLOT / BUF, no read of the residue image.' % (t['addr'], t['dispatch'], t['image'], t['cpu']),
            'Replace the %d registry macro sites (rom_calls.h macros, `hits.macro_sites_by_file`) and every literal or computed pp_call_* / CI / CV / fe_t3_* site in these files by direct calls with typed arguments (`registry.by_callee` gives the direct function and the lane that defines it; a callee whose only definition is registry glue is defined in the lane named in `rom.only_c_in_removed_glue`).' % t['macrocall'],
            'The %d address-interface callees in `iface_callees` get typed interfaces and all their callers in this lane change with them; hub callees follow `iface.contracts` (contracts owned: %d, used: %d).' % (len(l['iface_callees']), len(l['contracts_owned']), len(used)),
        ]
        l['tasks'] += SPECIFIC.get(l['key'], [])
        if 'game/boot/boot_frontend.c' in mine:
            l['tasks'].append('The frontend ports that live in game/boot (boot_frontend.c, boot_menu.c, boot_mode.c, boot_players.c: fe_menu_*, fe_players_*, fe_mode_*, fe_startup_*, fe_after_title_*, fe_pak_check_text) are ROM functions whose only C is that boot mirror: each gets a typed end-state definition in this lane (the `glue_functions` rows), called directly by the frontend screens.')
        if l['kind'] == 'subsystem':
            l['tasks'].append('Subsystem lane: the files are the registry call sites and address uses of one subsystem and no other lane edits them.')
    for key, fl in EXTRA_FILES.items():
        by_key[key]['extra_files'] = fl
    by_key['noc']['no_c_functions'] = [dict(r) for r in strict]
    by_key['kernel']['typed_c_to_connect'] = [r['name'] for r in typed_unc if r['c_definitions'][0].startswith('game/libultra')]


def lane_numbers(lanes):
    for i, l in enumerate(lanes, 1):
        l['id'] = 'L%02d' % i


def main():
    files, meas, rows, scope, lanes, hub_rows, contract, wt = build()
    lane_numbers(lanes)
    lane_of = {p: l['id'] for l in lanes for p in l['files']}
    # audit text (the table and the by-directory block of end_state_audit.py)
    import io, contextlib
    buf = io.StringIO()
    argv = sys.argv
    sys.argv = ['end_state_audit.py', '.']
    with contextlib.redirect_stdout(buf):
        E.main()
    sys.argv = argv
    audit_text = buf.getvalue()
    summary = json.load(open(os.path.join(HERE, 'audit_summary.json')))
    by_file, macro = R.hits_section(meas)
    by_file_map = {e['file']: e for e in by_file}
    macro_map = {e['file']: e for e in macro}
    ids_by_key = {l['key']: 'L%02d' % i for i, l in enumerate(lanes, 1)}
    rom, strict, typed_unc, stubs, glue_only, not_entry = rom_report(files, meas, lane_of, ids_by_key)
    # registry callees with their direct name and the lane that owns the definition
    defs = collections.defaultdict(list)
    for p, d in meas.items():
        for u in d['units']:
            if u['kind'] == 'func':
                defs[u['name']].append(p)
    inv = {}
    for r in csv.DictReader(open('tools/coverage/data/functions.csv')):
        inv.setdefault(int(r['addr'], 16), r)
    al = alias_map(meas)
    mac_by_addr = collections.defaultdict(list)
    for mname, (a, lab) in rom['macro_map'].items():
        mac_by_addr[a].append(mname)
    reg_calls = []
    for a, r in sorted(rom['reached'].items()):
        if not (r['macro_sites'] or r['literal_sites']):
            continue
        nm = inv[a]['name'] if a in inv else None
        names = ({nm} if nm else set()) | al.get(a, set())
        direct = sorted({v for n in names for v in name_variants(n) if v in defs})
        serving = sorted(rom['served'].get(a, []))
        owner_files = [f for f in serving if not INTEG.match(f)] or [f for f in direct and defs[direct[0]]]
        owner = sorted({lane_of.get(f) for f in (serving if serving else [])} - {None})
        reg_calls.append({'address': '0x%08X' % a, 'rom_name': nm, 'macros': sorted(mac_by_addr.get(a, [])), 'macro_sites': r['macro_sites'],
                          'literal_sites': r['literal_sites'], 'caller_files': len(r['files']),
                          'direct_function': direct[:3], 'defined_in': serving[:3], 'definition_lane': owner,
                          'caller_lanes': sorted({lane_of.get(f) for f in r['files']} - {None}),
                          'integrator_only_callers': sorted(f for f in r['files'] if INTEG.match(f))[:4]})
    # per lane records
    out_lanes = []
    iface_by_file = collections.defaultdict(list)
    for x in rows:
        iface_by_file[x['file']].append(x)
    contract_ids = {id(x) for x in contract}
    hub_ids = {id(x) for x in hub_rows}
    for ln in lanes:
        fl = sorted(ln['files'])
        tot = collections.Counter()
        for p in fl:
            tot.update(meas[p]['tot'])
        frows = []
        for p in fl:
            t = meas[p]['tot']
            frows.append({'file': p, 'class': meas[p]['class'], 'audit_hits': hits(t), **{k: t[k] for k in HIT_CATS}, 'macrocall': t['macrocall'], 'bridge': t['bridge'],
                          'weight': wt[p], 'iface_callees': len(iface_by_file.get(p, []))})
        ic = []
        for x in rows:
            if x['file'] in ln['files'] and not INTEG.match(x['file']):
                c = x['callers']
                cf = sorted(q for q in (list(c) + list(x['registry_files'])) if q in meas and not INTEG.match(q))
                ic.append({'function': x['function'], 'file': x['file'], 'params': x['params'], 'returns_address': x['returns_address'], 'ret': x['ret'],
                           'rom_name': x['rom_name'], 'rom_address': x['rom_address'], 'hub': id(x) in hub_ids, 'contract': id(x) in contract_ids,
                           'typed_alternative': x['typed_alternative'],
                           'caller_files': len(cf), 'callers_in_lane': len([q for q in cf if q in ln['files']]),
                           'callers_outside_lane': [{'file': q, 'lane': lane_of.get(q)} for q in cf if q not in ln['files']][:60]})
        out_lanes.append({'id': ln['id'], 'key': ln['key'], 'kind': ln['kind'], 'title': ln['title'], 'file_count': len(fl),
                          'audit_hits': sum(hits(meas[p]['tot']) for p in fl),
                          'totals': {k: tot[k] for k in HIT_CATS + ('macrocall', 'bridge')}, 'weight': sum(wt[p] for p in fl),
                          'files': frows, 'iface_callees': ic})
    by_lane_key = {l['key']: l for l in out_lanes}
    attach_tasks(out_lanes, by_lane_key, rows, contract, hub_rows, lane_of, glue_only, typed_unc, strict, stubs, rom)
    # sanity: limits
    exceptions = []
    for l in out_lanes:
        if l['file_count'] > MAX_FILES or l['audit_hits'] > MAX_HITS:
            exceptions.append({'lane': l['id'], 'files': l['file_count'], 'audit_hits': l['audit_hits']})
    # no-C lane: the rows
    entity_block = {'rom_function': 'entity_update 0x800C6AA0 (1564 bytes)', 'block': '0x800C6F20..0x800C7018 (special-surface side effects of a wheel on surface 3, 4 or 7)',
                    'file': 'game/track/track_collision.c', 'gated_on': 'race slot table 0x80152818 (+0x358 / +0x359), car + 0x6C4 == -1, game mode word 0x8014A110',
                    'calls': ['0x803914B4 (inside ovl1 fe_car_models_reset 0x80391470)', '0x800C54F0 car_respawn_start', '0x80092360 snd_play(0x15, ...)']}
    noc_rows = [dict(r, disposition='c-operator') for r in strict if r['name'] in R.NODEF_CLASS] + \
               [dict(r, disposition='tail-inside-parent') for r in strict if r['name'] not in R.NODEF_CLASS]
    noc_rows = [r for r in noc_rows]
    no_c_total = len(noc_rows) + 1
    # integrator scope
    integ = []
    for p, d in sorted(meas.items()):
        if INTEG.match(p):
            t = d['tot']
            if hits(t) or t['macrocall']:
                integ.append({'file': p, 'class': d['class'], **{k: t[k] for k in HIT_CATS}, 'macrocall': t['macrocall']})
    early = early_test()
    plan = {
        'branch': BRANCH, 'base': BASE,
        'scope': 'every non-test, non-generated source of game/ (classes prod, header, other, runtime-other of tools/native/end_state_audit.py)',
        'limits': {'max_lanes': MAX_LANES, 'max_files_per_lane': MAX_FILES, 'max_audit_hits_per_lane': MAX_HITS,
                   'audit_hits': 'addr + cpu + dispatch + image of tools/native/end_state_audit.py patterns on raw lines (the totals equal the audit table)',
                   'exceptions': exceptions},
        'common_rules': COMMON_RULES,
        'audit': {'table': audit_text.split('\n\n')[0], 'by_directory': audit_text.split('\n\n')[1] if '\n\n' in audit_text else '', 'by_class': summary},
        'hits': {'by_file': by_file, 'macro_sites_by_file': macro,
                 'note': 'addr / cpu / dispatch / image per file and function with the audit patterns on raw lines; `code` is the same count with comments and string literals blanked; cpu is 0 outside the test class'},
        'rom': {'served_addresses': len(rom['served']), 'reached_addresses': len(rom['reached']), 'inventory': rom['inventory'], 'dead': rom['dead'], 'live': rom['live'],
                'no_c_definition': {'count': no_c_total, 'definition': 'a live ROM / overlay function of tools/coverage/data/functions.csv that no PPPortInfo registration serves and that no function named like it (also its pp_ / nat_ form and the alias of a `ROM: 0xADDR name (= alias)` comment) defines anywhere in game/, plus ROM code blocks whose C is a loud stub',
                                    'functions': noc_rows, 'stub_blocks': [entity_block], 'stub_prints_in_compiled_code': stubs,
                                    'fixes': 'compiler-support routines: the C operator is the native form (decision rows exist, no function); highscore_entry_anim is the tail of 0x80104704 and its instructions are ported inside that function: give it no function; entity_update block: write it in C from the ROM disassembly (tools/dc 0x800C6F20 0x800C7018) in game/track/track_collision.c, calling car_respawn_start, fe_car_models_reset and snd_play directly'},
                'typed_c_exists_but_nothing_calls_it': {'count': len(typed_unc), 'functions': typed_unc,
                                                          'note': 'unserved by any registration, C written (game/libultra os_*.c and nat_host.c) on the typed kernel objects; connecting them is the kernel lane'},
                'only_c_in_removed_glue': {'count': len(glue_only), 'functions': glue_only,
                                           'note': 'served only by game/boot, game/runtime or core/os_shim.c and no surviving function of that name: their end-state definition is written by the lane of the file that holds them (`lane`), the glue is deleted by the integrator'},
                'reached_not_function_entry': ['0x%08X' % a for a in not_entry],
                'computed_call_sites': rom['computed_sites'], 'reached_without_any_registration': len(R.unserved_detail(rom, meas, lane_of)),
                'method': 'reached = rom_calls.h macros used by non-test code + literal addresses of pp_call_* / CI / CV / fe_t3_* + static targets of computed calls (dispatch_targets.tsv, dispatch_sites.tsv) + targets observed in the 22 sessions (callgraph_dynamic.tsv); served = PPPortInfo registrations of non-test code + the shim table'},
        'iface': {'method': 'integer parameters used as addresses (rest3_plan.iface_section) and integer returns of nat_map_n64 / nat_alias_n64 / nat_obj_n64 / nat_local_addr; callers = direct calls by name + the registry macro / literal call files of the ROM address',
                  'callees': [{k: x[k] for k in ('function', 'file', 'params', 'returns_address', 'ret', 'rom_name', 'rom_address', 'typed_alternative', 'registry_sites')} |
                              {'caller_files': len(x['callers']), 'lane': lane_of.get(x['file']), 'hub': id(x) in hub_ids, 'contract': id(x) in contract_ids}
                              for x in rows if not INTEG.match(x['file'])],
                  'address_view_primitives': [{'function': x['function'], 'file': x['file'], 'caller_files': len(x['callers'])} for x in rows if INTEG.match(x['file'])],
                  'contracts': contract_table(contract, lane_of, ids_by_key)},
        'registry': {'macros_defined': len(rom['macro_map']), 'macro_sites': sum(r['macro_sites'] for r in reg_calls), 'literal_sites': sum(r['literal_sites'] for r in reg_calls),
                     'callees': len(reg_calls), 'by_callee': reg_calls},
        'lanes': out_lanes,
        'integrator': {'files': integ, 'totals': {k: sum(f[k] for f in integ) for k in HIT_CATS + ('macrocall',)},
                       'job': 'runs only in the integrator after every lane is merged: delete the address view (core/core.c accessors, runtime/pp_rt.h pp_ld_/pp_st_/pp_p/pp_copy/pp_zero, native/native_ser.c nat_mem_* and the residue image, state.h, records.h, gc_mem_ops), the registry (runtime/rom_calls.h, registry_prod.c, pp_registry.c, hand_adapters.c, hand_discovered.c, pp_fallback_stub.c, shims and shims/gen, the adapter .mk lanes), core/os_shim.c, and link nat_platform.c; then rebuild the oracle registries'},
        'outside_game': R.outside_game(), 'residual_stubs': R.residual_stubs(meas, lane_of),
        'early_test': early,
        'left_items': left_items(exceptions, early, contract_table(contract, lane_of, ids_by_key)),
    }
    json.dump(plan, open('tools/native/rest4_plan.json', 'w'), indent=1)
    print(audit_text)
    print('rom: served %d reached %d live %d; no C definition %d (%s); typed C unconnected %d; only C in removed glue %d; stub prints %d' % (
        len(rom['served']), len(rom['reached']), rom['live'], no_c_total, ', '.join(r['name'] for r in noc_rows) + ', entity_update block', len(typed_unc), len(glue_only), len(stubs)))
    print('iface callees %d (hub %d, contract %d)' % (len([x for x in rows if not INTEG.match(x['file'])]), len(hub_rows), len(contract)))
    for l in out_lanes:
        print(l['id'], l['key'], l['file_count'], 'hits', l['audit_hits'], 'macro', l['totals']['macrocall'], 'weight', l['weight'], l['title'][:70])
    print('exceptions', exceptions)
    print('files in lanes', len(lane_of), 'unassigned scope hits:', sorted(p for p in meas if (hits(meas[p]['tot']) or meas[p]['tot']['macrocall']) and not INTEG.match(p) and p not in lane_of))


def contract_table(contract, lane_of, ids_by_key):
    out = []
    for x in sorted(contract, key=lambda x: (x['file'], x['function'])):
        c = x['callers']
        outside = {lane_of.get(q) for q in list(c) + list(x['registry_files']) if lane_of.get(q) and lane_of.get(q) != lane_of.get(x['file'])}
        if not outside:
            continue
        out.append({'function': x['function'], 'file': x['file'], 'owner_lane': lane_of.get(x['file']), 'params': x['params'], 'returns_address': x['returns_address'],
                    'ret': x['ret'], 'caller_files': len(c), 'caller_lanes': sorted({lane_of.get(q) for q in list(c) + list(x['registry_files']) if lane_of.get(q)}),
                    'rule': 'the owner lane keeps the exported name, replaces each address parameter above (and an address return) by the typed pointer the callers already hold (void * only where no record type exists) and keeps the old integer entry only until the integrator step; a caller lane calls the typed function with a typed pointer'})
    return out


def early_test():
    r = subprocess.run(['git', 'show', 'native/early-test:tools/native/early_test.json'], capture_output=True, text=True)
    if r.returncode == 0:
        try:
            j = json.loads(r.stdout)
        except ValueError:
            j = None
        return {'present': True, 'data': j}
    br = subprocess.run(['git', 'branch', '--list', 'native/early-test'], capture_output=True, text=True).stdout.strip()
    return {'present': False, 'reason': 'no branch native/early-test (%s) and no tools/native/early_test.json in any branch or worktree: the early test pass produced no result file, so there are no failure lanes' % ('listed' if br else 'not listed')}


def left_items(exceptions, early, contract):
    cf = [c['caller_files'] for c in contract]
    items = [
        {'item': 'boot_inflate.c has 176 audit hits (172 addr, 4 dispatch), over the 150 limit, and it cannot be split across lanes (whole files)',
         'plan': 'its own lane (one file): the lane replaces the file by a typed native decoder'},
        {'item': 'callee and callers in one lane is impossible for the widest callees: the connected component of heap_free (with its wrappers and their callers) is 54 files and that of scene_node_create 39 files, over the 25-file lane limit; heap_free has 19 caller files, scene_node_create 18 and pp_scene_node_tex_set 24, in up to %d lanes. %d callee rows (iface.contracts) therefore keep their callers in other lanes (%d are the hub lane\'s own callees, %d broke a limit by joining files of two dedicated lanes)' % (
            max(len(c['caller_lanes']) for c in contract), len(contract), sum(1 for c in contract if c['owner_lane'] == 'L07'), sum(1 for c in contract if c['owner_lane'] != 'L07')),
         'plan': 'the owner lane writes the typed interface under the same exported name and converts its own callers; every other lane calls it through the contract (iface.contracts, `contracts_used` per lane); the old integer entries are deleted by the integrator step'},
        {'item': 'the kernel is three lanes (kernel, spine, queues), not one: boot_os.c (114 audit hits) and boot_spine.c (127) together are over the 150-hit limit',
         'plan': 'L01 boot_os / boot_sched and the platform files, L02 boot_spine / boot_adapters, L03 the converted units that name queues and threads by literal address; the shared rule is the host-lock rule of common_rules'},
    ]
    if not early['present']:
        items.append({'item': 'early test pass results', 'plan': early['reason']})
    return items


COMMON_RULES = [
    'Code phase: write all the code first; the only check is that the game library, the native library and the runner link build (-j2, build dir /tmp/<branch>, deleted afterwards) and that files including native/types.h pass -fsyntax-only. No diffcheck, mutation, G-ram, run_all.sh, playthrough or other suites until the Test phase.',
    'The code must be behaviour-identical to the original: it is verified per function at the end.',
    'End state per function: native structs, typed pointers, real locals, structured control flow; no pp_ld_* / pp_st_* / pp_p / pp_copy / pp_zero, no nat_mem_*, no NAT_FRAME_ADDR / SLOT / BUF, no registry call (pp_call_*, CI/CV, rom_* macros, fe_t3_*), no read of gc_rdram or the residue image, no ROM or N64 address as a function, thread or queue identity.',
    'A callee whose interface takes or returns an N64 address gets a typed native interface in the lane that owns it and every caller in that lane changes with it; hub callees follow iface.contracts (the owner lane defines, the other lanes call).',
    'rushtherock is names and facts only; never commit ROM-derived data (symlink gitignored fixtures from /Users/joshuagross/Source/rush-2149-rebuild and remove the links after); no downloads, no push; no sub-agents; commit often; no attribution lines; do not touch main or the main checkout.',
    'Mixed use of the emulated kernel and the host locks of nat_host.c is the known risk (rest3: bsp_pad_read waited on the emulated queue 0x801497D0 after the lock moved to nat_host.c): any wait on a queue that nat_host.c now owns (font, sound command, heap, input, pak) must use the host lock.',
]

if __name__ == '__main__':
    main()
