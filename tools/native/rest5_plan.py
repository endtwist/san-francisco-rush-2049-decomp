#!/usr/bin/env python3
"""tools/native/rest5_plan.py -- plan of the fifth round of the rest of the native conversion (code only).

    python3 tools/native/rest5_plan.py          (from anywhere in the repo; writes tools/native/rest5_plan.json)

Reuses the measurement of tools/native/rest4_plan.py (and through it rest3_plan.py: same audit patterns, same raw-line counting, so the
totals reconcile with tools/native/end_state_audit.py) and adds, for the state after rest round 4:
  1. hits    every remaining addr / cpu / dispatch / image hit outside the test class, by file and function
  2. rom     the ROM / overlay functions without a C definition: strict (no registration, no function of that name, its pp_ / nat_ form or
             its `ROM: 0xADDR name (= alias)` comment anywhere in game/), the addresses that game code reaches but no registration serves
             (checked for a C definition under a renamed function), the functions whose only C is registry glue
  3. iface   callees that still take or return an N64 address, and every file that still reads or builds an address word in real code
             (nat_map_n64 / nat_map_host / nat_ptr / nat_obj_at / nat_cell / nat_win_* / nb_* outside a registry thunk)
  4. early   the failures of tools/native/early_test.json (branch native/early-test) turned into per-file fix lists
  5. lanes   at most 24 lanes of whole files, no lane over 25 files or 150 audit hits (addr + cpu + dispatch + image); the dedicated lanes
             first (kernel, Controller Pak / SI / PIF, resources, memory-image readers, first-race crash, the field-302 audio chain),
             then the subsystem lanes (registry call sites, address words and early-test failures of one subsystem), then the two
             infrastructure lanes (diffcheck harness, gates)
"""
import collections, csv, fnmatch, json, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import rest4_plan as P4          # imports rest3_plan, which chdirs to the repo root
R = P4.R
E = P4.E
INTEG, GLUE, hits, HIT_CATS = P4.INTEG, P4.GLUE, P4.hits, P4.HIT_CATS

BRANCH = 'native/rest5-plan'
BASE = 'native/rest4 0c4856cba46944a25dce59ac5fce5097bf213831'
MAX_FILES, MAX_HITS, MAX_LANES = 25, 150, 24
OUT = 'tools/native/rest5_plan.json'


def L(*pats):
    return list(pats)


# ------------------------------------------------------------------------------------------------------------------ seeds
# first matching seed wins; every file of an ALWAYS seed is a lane file, hit or not
SEEDS = [
    ('kernel', 'kernel: threads, message queues, timers, scheduler and the PI / SP / VI devices as native platform code (nat_platform, typed handles), the boot spine, and the converted units that name queues or threads', L(
        'game/boot/boot_os.c', 'game/boot/boot_sched.c', 'game/boot/boot_vi.*', 'game/boot/boot_gfx.c', 'game/libultra/*',
        'game/native/nat_platform.*', 'game/native/nat_hw.*', 'game/native/nat_host.*', 'game/native/nat_locks.*', 'game/native/nat_queues.*')),
    ('spine', 'boot spine: main, idle / game / render / loader thread entries, game_init, the ROM-address callbacks and frame callbacks, and the converted units that name queues or threads by literal address', L(
        'game/boot/boot_spine.c', 'game/boot/boot_adapters.c', 'game/boot/boot.h', 'game/boot/boot_overlay.c', 'game/boot/game_late_init.c', 'game/boot/viewport_setup.c',
        'game/boot/title_pos_calc.c', 'game/boot/frame_callback*.c', 'game/boot/callback_*.c', 'game/boot/struct_callback_init.c',
        'game/boot/blit_hide_callback.c', 'game/boot/sfx_flag_set_effects_volume.c', 'game/boot/boot_frontend.c', 'game/boot/boot_menu.c',
        'game/boot/boot_mode.c', 'game/boot/boot_players.c',
        'game/audio/audio_thread*.c', 'game/audio/audio_thread.h', 'game/audio/sound_cmd_thread.c', 'game/audio/audio_init.c',
        'game/audio/audio_task_submit.c', 'game/audio/musyx/hw_ai_init.c', 'game/audio/musyx/hw_ai_thread.c', 'game/audio/musyx/hw_lock_init.c',
        'game/modes/frame_submit_and_poll_inputs.c', 'game/modes/playgame_state_change.c', 'game/memory/dma_thread_main.c',
        'game/memory/dma_list_start.c', 'game/input/pad_init.c', 'game/track/frame_task_submit.c', 'game/track/frame_event_dispatch.c',
        'game/race/race_load_slots_reset.c', 'game/frontend/sync_acquire_menu.c', 'game/cars/update_game_data.c',
        'game/audio/car_model_appearance_set.c')),
    ('pak', 'Controller Pak / SI / PIF path as native platform code (boot_libultra, boot_pfs_rom, boot_pfs, boot_pak), the pak callers, the rumble and pak system threads, and the online host page (boot_online)', L(
        'game/boot/boot_libultra.*', 'game/boot/boot_pfs_rom.c', 'game/boot/boot_pfs.*', 'game/boot/boot_pak.c', 'game/boot/boot_online.c',
        'game/save/rumble_thread_main.c',
        'game/save/pak_*', 'game/save/ghost_*', 'game/save/circuit_*', 'game/save/code_bits_*', 'game/frontend/ghost_*', 'game/native/nat_ghost.h', 'game/save/profile_*', 'game/save/records_*', 'game/save/option_default_get.c',
        'game/frontend/pak_*', 'game/frontend/profile_*', 'game/frontend/fe10_ptpak.c', 'game/frontend/fe10_ptrum.c', 'game/frontend/fe10_ptu.c',
        'game/frontend/fe10_ptrec.c', 'game/frontend/fe10_ptcir.c', 'game/hud/hud_rumble_insert_prompt.c', 'game/modes/circuit_*', 'game/race/circuit_*', 'game/audio/profile_*')),
    ('resources', 'resource parsing (race_load, boot_res, res_slot_fixup, res_chunks_init) onto game/native/loaders with typed records', L(
        'game/race/race_load.c', 'game/boot/boot_res.c', 'game/memory/res_*', 'game/memory/rom_addr_to_pi.c', 'game/memory/resource_alloc_init.c',
        'game/memory/frontend_res_ensure_active.c', 'game/memory/overlay_b_load.c', 'game/memory/game_load_overlay.c',
        'game/native/loaders/*', 'game/native/nat_res.c', 'game/native/nat_res.h', 'game/native/nat_res_fill.c', 'game/native/nat_res_typed.c',
        'game/native/nat_res_typed.h', 'game/native/nat_reschunks.h', 'game/save/lang_res_swap.c', 'game/frontend/res_*', 'game/race/res_*',
        'game/audio/road_data_load.c', 'game/frontend/lang_text_parse.c', 'game/track/road_tables_init.c', 'game/native/nat_road_table.h')),
    ('music302', 'the field-302 audio chain: music_start / pp_sndSeqPlayEx N64-address-vs-host-pointer bug, hw_sample_cache_resolve 4-entry overrun, the PI DMA of the sample-directory word 0x100, the audio start-up faults', L(
        'game/audio/music_start.c', 'game/audio/musyx/sndSeqPlayEx.c', 'game/audio/musyx/seqPlaySong.c', 'game/audio/musyx/seqStartPlay.c',
        'game/audio/musyx/hw_sample_cache_resolve.c', 'game/audio/musyx/hw_codebook_fetch.c', 'game/audio/musyx/hw_codebook_cache_init.c',
        'game/audio/musyx/hw_voices_alloc.c', 'game/audio/musyx/synthInit.c', 'game/audio/musyx/voiceInit.c', 'game/audio/musyx/hw_init_common.c',
        'game/audio/musyx/hw_dma_init.c', 'game/audio/musyx/hwIRQEnterCritical.c', 'game/audio/musyx/hwIRQLeaveCritical.c',
        'game/memory/dma_list_next.c', 'game/memory/tree_insert.c', 'game/audio/snd_priority_cmp.c', 'game/audio/musyx/hw_sample_cache_take_line.c',
        'game/audio/voice_request_*.c')),
    ('image', 'memory-image readers: display-list reader, mixer, Mac bridge (gcb.c and the Swift files)', L(
        'game/render/rdl*', 'game/render/dl_bytes.h', 'game/audio/mixer.c', 'game/audio/mixer.h', 'game/audio/audio_out.c',
        'game/audio/audio_out.h', 'game/audio/musyx/musyx_native.h', 'game/render/tex_dl_set_image.c', 'game/render/tex_tlut_load.c')),
    ('crash', 'first-race crash: the NaN in the AnimObj matrix that scene_mtx_instance reads (find the writer, fix the cause)', L(
        'game/render/scene_mtx_instance.c', 'game/camera/anim_object_start.c', 'game/camera/camera_scene_dir_get.c',
        'game/camera/camera_scene_trigger_update.c', 'game/camera/camera_native.h', 'game/objects/anim_path_reset.c',
        'game/math/quat_to_mat3.c', 'game/audio/venue_placements_spawn.c', 'game/frontend/fe10_attract.c',
        'game/race/race_car_object_hit_test.c', 'game/physics/venue_native.h', 'game/render/scene_mtx_*.c', 'game/render/scene_walk.c',
        'game/render/scene_node_world_pos.c', 'game/render/scene_node_pose_set.c', 'game/objects/object_rotate_*.c', 'game/objects/car_anim_slot_update.c',
        'game/render/anim_state_update.c', 'game/camera/level_object_pools_init.c', 'game/physics/venue_ids_init_and_spawn.c',
        'game/physics/venue_object_node_activate.c', 'game/native/nat_level_obj.h')),
]
ALWAYS = ('kernel', 'music302', 'image', 'crash')
# of the spine seed only these files are lane files whether or not a hit or an address word is left in them
ALWAYS_FILES = ('game/boot/boot_spine.c', 'game/boot/boot_adapters.c', 'game/boot/boot.h', 'game/boot/boot_overlay.c')
EXPLICIT = ('game/race/race_load.c', 'game/boot/boot_res.c', 'game/memory/res_slot_fixup.c', 'game/memory/res_chunks_init.c',
            'game/native/nat_res_fill.c', 'game/boot/boot_libultra.c', 'game/boot/boot_pfs_rom.c', 'game/boot/boot_pfs.c', 'game/boot/boot_pak.c',
            'game/boot/boot_online.c', 'game/save/rumble_thread_main.c')

# subsystem lanes for every file no seed takes: (key, title, directories, explicit files)
SUBSYSTEMS = [
    ('fe', 'frontend (including the frontend ports of game/boot)', ('frontend',), ('game/boot/boot_frontend.c', 'game/boot/boot_menu.c', 'game/boot/boot_mode.c', 'game/boot/boot_players.c')),
    ('au', 'audio and MusyX', ('audio',), ()),
    ('rt', 'render, camera, hud, track, race, objects', ('render', 'camera', 'hud', 'track', 'race', 'objects'), ()),
    ('pm', 'physics, cars, ai, input, modes, crash, unlocks, memory, math, native, inflate, save, libc, battle and the rest', ('physics', 'cars', 'ai', 'input', 'modes', 'crash', 'unlocks', 'debugmenu', 'memory', 'native', 'inflate', 'save', 'math', 'libc', 'boot', 'libultra', 'battle'), ()),
]
DIR_ORDER = ['frontend', 'audio', 'render', 'camera', 'hud', 'track', 'race', 'objects', 'physics', 'cars', 'ai', 'input', 'modes', 'crash', 'unlocks',
             'debugmenu', 'memory', 'native', 'inflate', 'save', 'math', 'libc', 'boot', 'libultra', 'battle']
EARLY_SCOPE = ('fault', 'value', 'overrun', 'music', 'perturbed')   # categories whose files are lane files
EARLY_RECHECK = ('callseq', 'callee-replay', 'link', 'nosource')     # the harness decides first (harness lane)


def seed_of(p):
    for key, _t, pats in SEEDS:
        for pat in pats:
            if fnmatch.fnmatch(p, pat):
                return key
    return None


# ------------------------------------------------------------------------------------------------------------------ early test
EARLY_KIND = [
    ('Perturbed variants only', 'perturbed'), ('Recorded cases: first diverging item', 'value'), ('Recorded cases: callee sequence', 'callseq'),
    ('Recorded cases: crash or fault', 'fault'), ("Recorded cases: 'made 0 of N", 'callee-replay'), ('diffcheck/dc.py link fails', 'link'),
    ('NoSource', 'nosource'), ('Second fault behind the first', 'overrun'), ('Headless runner dies at field 302', 'music'),
    ('No recorded calls', 'nocases'),
]
FILE_RX = re.compile(r'(?<![\w/])(?:game/)?((?:audio|render|camera|hud|track|race|objects|physics|cars|ai|input|modes|crash|unlocks|memory|native|inflate|save|math|libc|frontend|boot|battle)/(?:[a-z0-9_]+/)?[A-Za-z0-9_]+\.c)\b')


def early_failures(meas, rom, early):
    """failing functions of the early test pass by category, each with the files that define it and the first words of the evidence"""
    if not early.get('present') or not early.get('data'):
        return None
    data = early['data']
    served = rom['served']
    defs = collections.defaultdict(list)
    for p, d in meas.items():
        if d['class'] != 'test':
            for u in d['units']:
                if u['kind'] == 'func':
                    defs[u['name']].append(p)
    inv_name, inv_addr = {}, {}
    for r in csv.DictReader(open('tools/coverage/data/functions.csv')):
        inv_name.setdefault(r['name'], r)
        inv_addr.setdefault(int(r['addr'], 16), r)
    tok = re.compile(r'[A-Za-z_][A-Za-z0-9_]*')
    addr_rx = re.compile(r'\b([A-Za-z_][A-Za-z0-9_]*)\s+(0x80[0-9A-Fa-f]{6})\b')
    out = collections.defaultdict(dict)       # category -> rom name -> record

    def files_of(a, nm):
        fs = set(served.get(a, []))
        if not fs and nm:
            for v in P4.name_variants(nm):
                fs |= set(defs.get(v, []))
        return sorted(fs)

    def evidence(det, name):
        i = det.find(name)
        s = det[i:i + 230] if i >= 0 else ''
        s = re.split(r'(?:; | dc-\d| \. )', s)[0]
        return s.strip()[:200]
    for f in data['failures']:
        kind = next((k for pre, k in EARLY_KIND if f['what'].startswith(pre)), None)
        if kind is None:
            continue
        det = f['detail']
        seen = set()
        for m in addr_rx.finditer(det):
            a = int(m.group(2), 16)
            r = inv_addr.get(a)
            if r is None:
                continue
            seen.add(a)
            out[kind].setdefault(r['name'], {'function': r['name'], 'address': '0x%08X' % a, 'files': files_of(a, r['name']), 'evidence': evidence(det, m.group(0))})
        for m in tok.finditer(det):
            w = m.group(0)
            r = inv_name.get(w)
            if r and len(w) > 4 and ('_' in w or any(c.isupper() for c in w[1:])) and int(r['addr'], 16) not in seen:
                a = int(r['addr'], 16)
                out[kind].setdefault(r['name'], {'function': r['name'], 'address': '0x%08X' % a, 'files': files_of(a, r['name']), 'evidence': evidence(det, w)})
        # files named in the `file` and `detail` fields
        for m in FILE_RX.finditer(f['file'] + ' ' + det):
            p = 'game/' + m.group(1)
            if p in meas:
                key = os.path.basename(p)[:-2]
                if not any(p in v['files'] for v in out[kind].values()):
                    out[kind].setdefault(key, {'function': key, 'address': None, 'files': [p], 'evidence': evidence(det, key)})
    return out


def addr_view_users(meas):
    """real-code uses of the address view outside a registry thunk, per file; and the thunk files (the integrator removes them)"""
    pat = re.compile(r'\b(nat_map_n64|nat_map_host|nat_ptr\w*|nat_obj_at|nat_cell\w*|nat_win_\w+|nb_(?:get|put)_\w+|nb_view\w*|lk_(?:load|store|free|n64)|nat_local_\w+|nat_alias_n64|nat_attach\w*)\s*\(')
    rows, thunk_files = {}, set()
    tot_out, tot_in = collections.Counter(), collections.Counter()
    for p, d in meas.items():
        if d['class'] == 'test':
            continue
        if re.search(r'\bpp_(thunk|info)_\w+', d['text']):
            thunk_files.add(p)
        if INTEG.match(p):
            continue
        out = collections.Counter()
        for i, line in enumerate(d['blank'].split('\n'), 1):
            ms = pat.findall(line)
            if not ms:
                continue
            u = R.unit_at(d['units'], i)
            nm = u['name'] if u else ''
            for m in ms:
                if nm.startswith(('pp_thunk_', 'thunk_', 'hand_')):
                    tot_in[m] += 1
                else:
                    out[m] += 1
        if out:
            rows[p] = dict(out)
            tot_out.update(out)
    return rows, thunk_files, tot_out, tot_in


# ------------------------------------------------------------------------------------------------------------------ packing
def pack(atoms, wt, meas, n_min=1):
    """atoms (lists of files that stay together) into the fewest lanes within the limits; sequential fill by directory order, then first fit"""
    def hit_sum(fl):
        return sum(hits(meas[p]['tot']) for p in fl)
    nf = sum(len(a) for a in atoms)
    nh = sum(hit_sum(a) for a in atoms)
    n = max(n_min, -(-nf // MAX_FILES), -(-nh // MAX_HITS))
    while True:
        target = -(-nf // n)
        sub, cur = [], []
        for a in atoms:
            if cur and len(cur) + len(a) > target and len(sub) < n - 1:
                sub.append(cur)
                cur = []
            cur = cur + a
        sub.append(cur)
        if all(len(x) <= MAX_FILES and hit_sum(x) <= MAX_HITS for x in sub):
            return sub
        bins = [[] for _ in range(n)]
        good = True
        for a in sorted(atoms, key=lambda a: (-len(a), a[0])):
            fit = [b for b in bins if len(b) + len(a) <= MAX_FILES and hit_sum(b + a) <= MAX_HITS]
            if not fit:
                good = False
                break
            min(fit, key=len).extend(a)
        if good:
            return [sorted(b) for b in bins if b]
        n += 1


def build(early_by_file):
    files = R.load_files()
    meas = R.measure(files)
    rom = R.rom_section(files, meas)
    rows = R.iface_section(meas, rom)
    users, thunk_files, tot_out, tot_in = addr_view_users(meas)
    ok_rows = [x for x in rows if not x['typed_alternative'] and not INTEG.match(x['file'])]
    scope = {p for p, d in meas.items() if (hits(d['tot']) > 0 or d['tot']['macrocall'] > 0) and not INTEG.match(p)}
    for x in ok_rows:
        scope.add(x['file'])
        for q in list(x['callers']) + list(x['registry_files']):
            if q in meas and not INTEG.match(q):
                scope.add(q)
    for key in ALWAYS:
        for _k, _t, pats in SEEDS:
            if _k == key:
                for p in meas:
                    if any(fnmatch.fnmatch(p, pat) for pat in pats) and not INTEG.match(p):
                        scope.add(p)
    scope |= {p for p in EXPLICIT + ALWAYS_FILES if p in meas}
    scope |= {p for p in users}                                   # real-code address words
    scope |= {p for p in early_by_file if p in meas and not INTEG.match(p)}   # early-test failing files
    # files whose only C for a ROM function is the registry glue form (they are not integrator files)
    glue_files = set()
    for a, fs in rom['served'].items():
        if all(GLUE.match(f) for f in fs):
            glue_files |= {f for f in fs if f in meas and not INTEG.match(f)}
    scope |= glue_files
    scope = {p for p in scope if p in meas}
    seed = {p: seed_of(p) for p in scope}
    # music302 / pak / resources take the early-test seed files only where they are in scope; PIN keeps a file in its dedicated lane
    hub_rows = []
    contract = []
    live = list(ok_rows)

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
    comp = components(live)
    atoms = []
    for fl in comp.values():
        sd = sorted({seed[p] for p in fl if seed[p]})
        atoms.append({'files': sorted(fl), 'seed': sd[0] if sd else None})

    def ew(p):
        return len(early_by_file.get(p, []))
    wt = {p: 3 * hits(meas[p]['tot']) + 2 * meas[p]['tot']['macrocall'] + 3 * ew(p) + sum(users.get(p, {}).values()) + 1 for p in scope}
    lanes, by_seed = [], collections.defaultdict(list)
    for a in atoms:
        if a['seed']:
            by_seed[a['seed']].append(sorted(a['files']))
    for key, title, _pats in SEEDS:
        if not by_seed[key]:
            continue
        sub = pack(sorted(by_seed[key], key=lambda a: a[0]), wt, meas)
        for i, fl in enumerate(sub):
            lanes.append({'key': key + (chr(ord('a') + i) if len(sub) > 1 else ''), 'dedicated': key,
                          'title': title + ((' (part %d of %d)' % (i + 1, len(sub))) if len(sub) > 1 else ''), 'files': sorted(fl), 'kind': 'dedicated'})
    unseeded = [a['files'] for a in atoms if not a['seed']]

    def akey(a):
        d = a[0].split('/')[1]
        return (DIR_ORDER.index(d) if d in DIR_ORDER else 99, a[0])
    atoms_g = sorted(unseeded, key=akey)
    sub = pack(atoms_g, wt, meas)
    print('pool files', sum(len(a) for a in atoms_g), 'lanes', len(sub), [len(x) for x in sub], file=sys.stderr)
    for i, fl in enumerate(sub):
        dc = collections.Counter(p.split('/')[1] for p in fl)
        lanes.append({'key': 'ss%02d' % (i + 1), 'dedicated': None,
                      'title': 'subsystem lane: registry call sites, address words and early-test failures of %s' % ', '.join('%s (%d)' % (d, n) for d, n in sorted(dc.items(), key=lambda kv: (DIR_ORDER.index(kv[0]) if kv[0] in DIR_ORDER else 99))),
                      'files': sorted(fl), 'kind': 'subsystem'})
    return files, meas, rom, rows, scope, lanes, contract, wt, users, thunk_files, tot_out, tot_in, glue_files


# ------------------------------------------------------------------------------------------------------------------ text of the lanes
EXTRA_FILES = {
    'image': ['Rush2049-Mac/Sources/GameCoreBridge/gcb.c', 'Rush2049-Mac/Sources/GameCoreBridge/gcb_unlock_all.h', 'Rush2049-Mac/Sources/GameCoreBridge/include',
              'Rush2049-Mac/Sources/RenderHLE', 'Rush2049-Mac/Sources/Game/GameCore.swift', 'Rush2049-Mac/Sources/Game/Game.swift',
              'Rush2049-Mac/Sources/Game/SelfTest.swift', 'Rush2049-Mac/Tests/Rush2049Tests/GameCoreTests.swift'],
    'kernel': ['tools/playable/run.c', 'tools/sbs', 'tools/standalone', 'tools/native/design_decisions.tsv'],
    'crash': ['tools/native/heap_types.spec', 'tools/native/pointer_types_extra.tsv'],
    'resources': ['tools/native/heap_types.spec'],
}
HARNESS_FILES = ['tools/native/dc.py', 'tools/native/diffcheck', 'tools/native/harness/dc_iface.h', 'tools/native/harness/dc_main.c',
                 'tools/native/harness/state_identity.c', 'tools/native/harness/state_native.c', 'tools/native/integrate/dcdrive.py',
                 'tools/native/record_calls.py', 'tools/native/core_tests.sh', 'tools/native/res_test.c', 'tools/native/platform_test.c',
                 'tools/native/platform_ref.c', 'tools/native/mem_ops_stub.c (new, from 5780a71f)', 'tools/native/regcheck_boot_stub.c (new, from 5780a71f)',
                 'tools/native/README.md', 'tools/native/integrate/README.md', 'tools/playable/run (from 488795a4)', 'tools/playable/run.c', 'tools/refactor/gram.py']
GATE_FILES = ['game/run_all.sh', 'game/audio/test/test_mixer.c', 'game/battle/src/battle_rules.c', 'game/crash/test/oracle_crash.c', 'game/physics/test/oracle_physai.c',
              'game/race/test_race.c', 'game/race/rftest/oracle_rf.c', 'game/unlocks/test/unlocks.h', 'game/frontend/test (fe10 oracle link)', 'game/boot/test (boot link)',
              'tools/render/rdl_frame_oracle.c', 'game/tests/oracle_loop', 'game/tests/oracle_ui', 'game/tests/oracle_world', 'game/tests/oracle_vehicle',
              'game/tests/oracle_musyx', 'game/tests/prodcheck', 'game/runtime/Makefile (regcheck, prodcheck: -lz)', 'game/runtime/registry_prod.c (lines 1910-1911)',
              'tools/port/data/regcheck_allow.txt', 'tools/port/regcheck.py', 'tools/refactor/gram.py (message "no NATIVE-IMAGE line")']

SPECIFIC = {
    'kernel': [
        'The kernel runs on game/native/nat_platform.c, nat_hw.c, nat_host.c, nat_locks.c and nat_queues.c (rest4); what is left in this lane is every N64-address identity and every ROM-address registration: boot_os.c (11 addr: the shadow stacks of `boot_os_stack_high_water` and `timers_init`, and the BootConfig hook arguments, which are N64 addresses for tools/playable/run.c, tools/sbs and tools/standalone: typed handles, a stack array and typed hook arguments, with the runner changed in this lane), boot_overlay.c (the overlay entry table with pp_unported_call: overlays do not exist natively, call the targets directly), boot_spine.c and boot_adapters.c (main, idle / game / render / loader thread entries, game_init, pad_read, voice_manager_start, the decomp lock functions, the frame and struct callbacks: thread entries and callbacks are function pointers, nothing registers them by ROM address), boot_sched.c `n64_of` and `boot_os_set_host_pri(u32 t)` (OSThread *), `gc_pi_dma_to_rdram` (u32 address parameter).',
        'The 54 libultra functions of `typed_c_to_connect` (game/libultra os_thread.c, os_exception.c, os_cpu.c, os_dev.c, os_vi.c, nat_gu.c, nat_vsprintf.c: typed C that nothing calls): the platform calls each, or the function is deleted when nat_platform.c already does that work; no second implementation of one ROM function.',
        'The functions of `glue_functions` (the __sc* scheduler routines, osCreateScheduler, viUpdateTime, viGetTimeToDeadline, viDeadlinePassed, update_viewport, viewport_setup, display_mode_tick, __isnan, __isinf, bzero_alt, osScAddClient and the boot spine entries) get their end-state definition here under the ROM name, with typed parameters and no PPArg thunk; the registry entry goes with the integrator.',
        'Every wait or send on a queue that nat_host.c / nat_queues.c owns (font, sound command, heap, input, pak, audio, frame, loader, SI event) uses the platform lock: read every os*Mesg and lock site of the files of this lane and give every user of one object the same lock (rest3 found one such queue only by running the game; rest4 found the SI event message stored as two big-endian bytes that the pad read compared as a native s16).',
        'G-ram field-1 differences of the early pass (7 sessions, 26,124 differing bytes in 855 rdram ranges, first ranges gViewportPendingFrames 0x8002B011, gDmaInitialized 0x8002B030, gEventTypeFlag+3 0x8002C353, `initialized` 0x8002C630, gScheduler+0x1 and +0x21, dl_buffer 0x8002EBB0, gDmaMessageQueue 0x8002F190, gLzssSrc+1 0x800354A1, pool list 0x800426B0): the native boot and scheduler init does not write these members; find each writer in the ROM (tools/dc, names.tsv) and make the native init write every member the original writes.',
        'Unverified by the code phase, for the Test phase: taskrec as OSScTask (rdp_size points at a zero OSScSize), the audio path with no scheduler task, osAiSetNextBuffer taking a host pointer, the controller power-on wait on a local queue.'],
    'pak': [
        'boot_libultra.c (16 addr: `status_load`, `status_store`, `t_cont_init`, `t_get_rd` read and write the PIF RAM and the status words by address) and boot_pfs_rom.c (52 addr + 1 image: `ld_bytes`, `st_bytes`, `st_bytes_changed`, `pfs_open`, `pfs_close`, `cache_open`, `cache_close`, `inode_open`, `inode_close` take u32 addresses of the OSPfs / OSPfsState records and the 32 KB pak image) become native platform code on typed OSPfs / OSPfsState / OSContStatus / OSContPad and a typed pak image (byte arrays) of nat_platform.h; the ROM-address entries that only tools/gate/pak_selftest.c and the diffcheck harness call (the __osPfs*, __osCont*Ram*, __osRepairPackId, __osGetId, __osSumcalc, osPfsChecker, corrupted, corrupted_init functions of `glue_functions`) get typed end-state definitions under the ROM name, and pak_selftest.c calls them directly. SI, PIF and pak access are host calls, not emulated PIF RAM at an address.',
        'The registry macro sites of the note image and the ghost stream (pak_ghost_compress.c 7, pak_ghost_save.c 4 with NAT_FRAME_ADDR, boot_online.c 13, and the pak_* callers): the callees (pak_block_checksum, pak_entry_alloc, pak_note_image_release, records_merge_player, ghost_record_insert, deflate_mem, pak_insert_poll) are typed C already, the call sites pass N64 buffer addresses because there are no typed byte arrays: give the note image and the ghost stream typed byte buffers (a record or array in tools/native/heap_types.spec) and pass pointers.',
        'boot_online.c (36 addr, 13 macro sites, the online host page: a new feature, not original code) is plain host code on typed records and buffers after this lane.',
        'rumble_thread_main.c and pak_system_init.c: the early pass found Controller Pak sessions never leaving state 2 with rumble_thread_main blocked in a single-threaded osRecvMesg (OS_MESG_BLOCK would block forever); make every wait of the rumble, pak and SI path a wait on the typed platform queue the matching sender uses (host lock rule of common_rules) and name the queue handles from nat_platform.h.'],
    'resources': [
        'race_load.c (setup-done byte 0x80143A10, the ghost header and list tables, `heap_alloc_at(nat_map_host(OVL_A_START))`), boot_res.c (13 addr + 4 image: `put_res`, `load_sections`, `boot_res_power_on`, `boot_res_load_code`, `boot_res_pi_read_n64`, `boot_res_load_by_rom_n64`: the power-on image that nat_boot_import reads and the u32 destination addresses), res_slot_fixup.c, res_chunks_init.c (`pp_res_chunks_init(…u32 header)`), nat_res_fill.c (1 addr: the loader block bytes) read typed records of game/native/loaders (nl_res.c, nl_objs.c, nl_dl.c ...) and nat_res.h: spec roots and record types in tools/native/heap_types.spec where a loader word has none; a typed buffer or record instead of a destination address; the start-image loader that the snapshot path of the Mac bridge uses leaves with the image lane (its file list is `image.extra_files`).'],
    'music302': [
        'Every scripted session with input died at field 302: music_start.c calls `pp_sndSeqPlayEx(u16, u16, u32 context, u32 option)` with the N64 address word `unk_80151ADC` (0x80279BC0) where the definition takes host pointers (`const u8 *stream`, `const SequenceOptions *options`), so seqStartPlay reads data+16 through an N64 address as a host pointer (EXC_BAD_ACCESS 0x80279BD0 in pp_seqStartPlay <- pp_seqPlaySong <- pp_music_start <- musyx_sound_cmd_handle). Fix the caller to pass the typed stream and options (and check every other caller of sndSeqPlayEx / seqPlaySong / seqStartPlay for the same address-vs-pointer mismatch).',
        'hw_sample_cache_resolve.c: `piece_ram[4]`, `piece_src[4]`, `piece_len[4]` are indexed by a count >= 4 (request a1=0x6C8, a2=0x78, tag=0x100, left=0x40) and smash the stack (SIGABRT in the audio thread): size the arrays to the true maximum piece count of the ROM function or bound the loop exactly as the ROM does (read the ROM disassembly with tools/dc, do not add an unproven guard: a guard made the early pass hang after field 302).',
        'hw_codebook_fetch.c appends PI requests whose source is the SampleSource word 0x100 (the sample-directory word), dma_list_next.c passes it to osPiStartDma, and boot_os.c fatals "PI DMA cartridge 0x000100..0x000200 ... no resources-manifest entry serves this range": the source of a sample PI request is a typed (bank, offset) that the typed sample loader resolves, not a cartridge address word.',
        'Audio start-up faults on recorded cases: hw_codebook_cache_init, hw_voices_alloc, hw_init_common, hw_dma_init (signal 11), synthInit (assertion snd_engine.voice_count in 1..MX_COUNT, voiceInit.c:38), tree_insert (comparator is not snd_priority_cmp), hwIRQEnterCritical / hwIRQLeaveCritical (the critical section returns a stale word; os_shim recv with OS_MESG_BLOCK returned -1): each is listed in `early_test_fixes` with its evidence; find the cause by reading the code against the ROM and fix it in the function.'],
    'image': [
        'Memory-image readers: the display-list reader (rdl_live.c, rdl_interp.c, rdl_tmem.c, rdl_blend.c, rdl_driver.c, rdl*.h, dl_bytes.h, tex_dl_set_image.c, tex_tlut_load.c) takes a native display-list command array (GBI commands as native structs) instead of an 8 MB RDRAM image and N64 address words; the mixer (mixer.c, audio_out.c, musyx_native.h `mxr_ptr`) reads the native AudioBlocks that hw_task_submit hands to nat_audio_task_submit and the sample bytes through a typed sample bank, not nat_residue; gcb.c of the Mac bridge (gcb_hle_build / gcb_hle_build_ex take the array, not an 8 MB copy; the pad_read stage; nat_audio_set_sink) and the Swift renderer files in `extra_files` follow; the snapshot path of the bridge (gcb.c without RUSH_BOOT=1, a path that calls the libultra queues through the registry on a kernel that no longer exists) is removed together with the start-image loader; GCB_STEP_HANDPHYS and useHandPhysics are removed from the four Swift files.'],
    'crash': [
        'First-race crash: race.txt died in the first racing frame in scene_mtx_instance (render/scene_mtx_instance.c) with a float-to-integer fault. The matrix of a path-animated level object (scene node 36878, bank 36 record 14, flags 0x20) reads `0.866025 -0 nan -2.8e-45 1 -0 -0.5 -0 0.866025` where `0.866 0 0.5 0 1 0 -0.5 0 0.866` belongs: the diagonal and two cosine terms are right, the rest is a NaN, a denormal and signed zeros. Find the writer of that AnimObj matrix and fix the cause, not the reader. Writers: anim_object_start (camera/), anim_path_reset (objects/), quat_to_mat3 (math/), anim_scene_key, venue_placements_spawn, fe10_attract. The pool bytes are also read through the Target and AnimObj views (tools/native/heap_types.spec: struct AnimObj, struct Target; the dormant views of rest2 are the first suspect, then the key words `key_word` / `key_word_set` of venue_placements_spawn.c and `venue_scene_key` of venue_native.h, which hand words of the pool to the matrix). Evidence by code reading: the spec offsets against the ROM disassembly of the writers (tools/dc), then the fix in the spec or the writer. The early pass could not reach the first racing frame (field-302 abort), so the reproduction is `race.txt` after the music302 lane; scene_mtx_instance 0x8009D45C also fails 303 of 869 perturbed cases with idx 0x32 (native index out of range) in `early_test_fixes` of the lane that owns it.'],
}

GENERIC = {
    'fe': 'The frontend ports that live in game/boot (boot_frontend.c, boot_menu.c, boot_mode.c, boot_players.c: fe_menu_*, fe_players_*, fe_mode_*, fe_startup_*, fe_after_title_*, fe_pak_check_text) are ROM functions whose only C is that boot mirror: each gets a typed end-state definition in this lane (the `glue_functions` rows), called directly by the frontend screens with no PPArg thunk. `Blit.anim_func`, `CarSlot.cb` and the sprite callback of ui_frame_draw.c are ROM address words of shared records called through pp_call: retype the record member as a function pointer and export the targets that live in this lane.',
}


def attach_tasks(out_lanes, rows, contract, lane_of, glue_only, typed_unc, rom, early_files, early_rows, recheck, users):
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
        l['early_test_fixes'] = [r for r in early_rows if r['lane'] == l['id']]
        l['address_word_users'] = {p: users[p] for p in sorted(mine) if p in users}
        l['tasks'] = [
            'Convert every function listed for these files in `hits.by_file` (addr %d, dispatch %d, image %d, cpu %d): native structs, typed pointers, real locals, structured control flow; no pp_ld_ / pp_st_ / pp_p / pp_copy / pp_zero, no nat_mem_*, no NAT_FRAME_ADDR / SLOT / BUF, no read of the residue image.' % (t['addr'], t['dispatch'], t['image'], t['cpu']),
            'Replace the %d registry macro sites (rom_calls.h macros, `hits.macro_sites_by_file`) and every literal or computed pp_call_* / CI / CV / fe_t3_* site in these files by direct calls with typed arguments (`registry.by_callee` gives the direct function and the lane that defines it).' % t['macrocall'],
            'The %d address-interface callees in `iface_callees` get typed interfaces and all their callers in this lane change with them; hub callees follow `iface.contracts` (contracts owned: %d, used: %d).' % (len(l['iface_callees']), len(l['contracts_owned']), len(used)),
            'Address words in real code (`address_word_users`: %d uses in %d files of this lane outside a registry thunk of nat_map_n64 / nat_map_host / nat_ptr / nat_obj_at / nat_cell / nat_win_* / nb_*): the object is held by a typed pointer of its model type and passed as one; no N64 address is built or read back.' % (sum(sum(v.values()) for v in l['address_word_users'].values()), len(l['address_word_users'])),
        ]
        if l['early_test_fixes']:
            l['tasks'].append('Fix the %d failures of the early test pass listed in `early_test_fixes` (function, ROM address, category fault / value / overrun / music / perturbed, first words of the evidence; the source is tools/native/early_test.json of branch native/early-test): find the cause by reading the code against the ROM and fix it in the function (an out-of-domain input of a perturbed variant is fixed only when the ROM function behaves differently on it; a recorded-case fault is a bug of the code). The Test phase re-runs every listed function.' % len(l['early_test_fixes']))
        base_key = l.get('dedicated') or l['key']
        l['tasks'] += SPECIFIC.get(base_key, [])
        if l['kind'] == 'subsystem' and any(p in ('game/boot/boot_frontend.c',) for p in mine):
            l['tasks'].append(GENERIC['fe'])
        if l['kind'] == 'subsystem':
            l['tasks'].append('Subsystem lane: the files are the registry call sites, address words and early-test failures of one subsystem and no other lane edits them.')
    for l in out_lanes:
        ek = l.get('dedicated') or l['key']
        if ek in EXTRA_FILES:
            l['extra_files'] = EXTRA_FILES[ek]
    kl = next((l for l in out_lanes if l.get('dedicated') == 'kernel'), None)
    if kl:
        kl['typed_c_to_connect'] = [r['name'] for r in typed_unc if r['c_definitions'][0].startswith(('game/libultra', 'game/native'))]


COMMON_RULES = P4.COMMON_RULES + [
    'Early-test failures (tools/native/early_test.json, branch native/early-test): a lane that owns a failing file fixes the cause in code (`early_test_fixes`); the failures that the harness itself caused (the callee-log replay seeing 0 direct calls, link failures, no-source callees) are the harness lane\'s and are re-triaged after it runs.',
    'Address words of the shared model: a callee that takes or returns an N64 address gets a typed interface in the lane that owns it and all its callers change in the same lane; a callee whose callers cannot all stay in one lane is a contract callee (`iface.contracts`): the owner lane defines the typed function under the same exported name, every other lane calls it.',
]


def harness_tasks(recheck):
    return [
        'Make the diffcheck harness (tools/native/diffcheck, dc.py, harness/dc_main.c, harness/state_native.c) build and run against the switched tree out of the box. The early pass found that callees are direct calls now, so the callee-log replay sees none of them ("made 0 of N recorded calls": about %d functions, the value diffs in those are not shown to be function bugs) and that dc.py links fail on direct references (hw_lock_queue, hw_dma_queue, pp_*, nl_ops_*, os*, nat_heap_*, nat_font_*: about 200 functions failed first on this alone).' % (len(recheck.get('callee-replay', [])) + len(recheck.get('link', []))),
        'Callee interposition: the recorded callee of a call must be answered by symbol (a link-time or dlsym-style interposer that logs and replays the callee by its C name, the ROM address kept as the recording key through tools/native/callee_interfaces.tsv and the registry-free name map) or the function is checked against the real callees linked (the production library, --lib), with the recorded call sequence compared against the calls the real callees make. Pick one mechanism for the whole harness, document it in tools/native/README.md, and make record_calls.py, dc.py and dc_main.c agree on it.',
        'Link: dc.py takes --lib, --extra game/core/os_shim.c (the reference kernel: osCreateMesgQueue, osRecvMesg, osSendMesg, osWritebackDCache, gc_pi_dma_to_rdram, osYieldThread), --extra game/physics/pa_flag_reset.c, pa_input_smooth.c, pa_pre_sub.c (car_orientation_renormalize) and the game/runtime/shims/gen/*.c shim table (pp_info_gu*) per function by itself: derive the set from the undefined symbols of the first link (nm of the object against the library and the extra files) and cache it per target; no hand-given flags. The production library is a 6.5 minute build: the harness reuses an existing one and builds it once into --build.',
        'NoSource: callees that are hand ports registered by a built-in table (boot_adapters.c / hand_adapters.c: pak_dirty_next 0x800A1C6C, pak_dirty_mark 0x800A1DD4) have no registry entry dc.py:193 can link (raised from perturb() at dc.py:515; blocked pak_note_flush, profile_track_set, profile_view_set, pak_note_mark_dirty, race_record_begin, profile_mode_set, crash_wreck_timer, profile_car_set, vec3_length): resolve by C symbol.',
        'Reference tree: the reference tree on main has no PP_CALLREC recorder and tools/playable/run does not link a pre-switch reference tree (HEAD pp_rt.h does not compile against main game: gc_mem_ops undeclared; run link undefined _physics_car_addr / _physics_car_from_rdram / _physics_car_to_rdram, gc_rom_sinf / gc_rom_cosf): take over commit 488795a4 of native/early-dc-4 (tools/playable/run links physics_host.c for a pre-switch reference) and make the reference build (--ref-tree / --ref-rev) work from a clean checkout of the merge base with the recorder built in.',
        'Take over the infrastructure commit 5780a71f of native/early-gates (core_tests.sh takes the gc_mem_ops stub and the merge base\'s rom_calls.h for the reference build, res_test heap above g_heap.default_heap, run.c --native-image composes residue plus nat_export, gram.py builds the base with the base\'s own runner script, regcheck links stubs for the boot hand ports: game/runtime/Makefile, tools/native/core_tests.sh, mem_ops_stub.c, regcheck_boot_stub.c, res_test.c, tools/playable/run.c, tools/refactor/gram.py) onto this tree and fix tools/native/core_tests.sh so that ser_test, nested_test, tree_test, heap_test, res_test, platform_test (699,890 checks), codec_check and sample_test all build and run: `ld: Undefined symbols _gc_mem_ops` (only core/core.c defines it; the production library no longer links core.c with the address view first), no hidden stderr (the script must show the compiler and linker output on failure), platform_test reference build needs the merge base rom_calls.h and -DosYieldThread=ref_osYieldThread.',
        'Harness behaviour on the native state: the early pass found a stray write class at 0x80000004 / 0x80000100 / 0x80000180 (g_cache_exception_vector) in perturbed variants of hw_sample_cache_take_line, seq_note_to_keyoff, pool_linked_list_init, list_remove, poly_record_free and others: decide in the harness (state_native.c / dc_main.c) whether a write through a null-derived address is a function bug or an out-of-domain perturbation (the base reference must make the same write for the case to count), and make the perturbation generator keep the variant only when the reference ran without a fault. `-t` is a per-case time limit (default 20 s), not a thread count: say so in the usage text and use -j.',
        'After the harness runs, re-triage the recheck lists (`early_recheck` of this lane: %d functions with a callee sequence that differs, %d with no replayed callee, %d link failures, %d no-source callees, %d with no recorded calls): a function whose diff persists with real callees goes to the lane that owns its file; a function with no recorded calls over the 22 sessions gets calls recorded by a session that reaches it (the scripts in tools/playable/scripts) or stays not-run with the reason written in converted.tsv.' % (len(recheck.get('callseq', [])), len(recheck.get('callee-replay', [])), len(recheck.get('link', [])), len(recheck.get('nosource', [])), len(recheck.get('nocases', []))),
    ]


GATE_TASKS = [
    'tools/port/regcheck (make -C game/runtime regcheck): link has 6 undefined symbols (bsp_resource_request <- res_ensure_active.o, frontend_res_ensure_active.o; bv_mode_build <- viewport_setup.o; fe_mode_enabled, fe_players_car_taken, fe_players_other3, fe_players_other4 <- fe10_menudraw.o): give the production objects the definitions they name (the functions live in boot_spine.c / boot_vi.c / boot_mode.c / boot_players.c under their rest4 names) or the right prototypes; registry_prod.c:1910-1911 lists unl_cheat_code_step 0x8038F648 before player_coin_count 0x800B78F0 (DUPLICATE/UNSORTED): order the table; delete the 22 stale lines of tools/port/data/regcheck_allow.txt that regcheck.py reports (CALLSIG music_stop.c 0x80018E2C, audio_shutdown.c 0x80096238, NewMultiBlit.c and ui_box_create.c 0x800B3704, ... INLSIG track_coin_mark_collected.c 0x800F7C20).',
    'game/run_all.sh: 15 of 19 sets failed to build or link a test program: audio test_mixer.c:97,163,228 undeclared gc_mixer_render_sfd and :301 too many arguments; battle battle/src/battle_rules.c:12 pp_rt.h not found; boot 255 undefined symbol references (RemoveBlit, abort_flag, unk_801613E8, version_format, viewport_fullscreen_set, views, voice_manager_shutdown ...); crash oracle_crash.c:40,42 int-to-pointer conversions; frontend fe10 oracle link undefined _view_fog_set, _viewport_fullscreen_set; physics oracle_physai.c:69 typedef Target redefinition and :75 :86 undeclared phys_phase_a..e, ai_steer_target; race test_race.c:283 undeclared race_record_init and rftest/oracle_rf.c (does not compile, nor at rest3); render tools/render/rdl_frame_oracle.c:37 mipsi.h not found, FAIL mutate_live --claims; unlocks unlocks/test/unlocks.h:14 ../core/core.h not found; tests/prodcheck no -lz; oracle_loop / oracle_ui / oracle_world no rule for rt/pp_fallback_rom.o (runtime now has pp_fallback_stub.c); oracle_vehicle no rule for game/runtime/mipsi.h; oracle_musyx rt/oracle_w2.c:47 mipsi.h not found; ai and hud have no test.sh, track needs /tmp/m64ctl. Fix each so that the set builds and links (build only: the code phase does not run them) against the switched tree; the test programs that need the removed emulated kernel link game/core/os_shim.c, the reference kernel.',
    'The wiring of the oracle programs that link os_shim.c or call the removed kernel entries by address: game/boot/test/oracle_boot.c, mutate_boot.py, tools/standalone/equiv.sh, tools/audio/boot/bootaudio.c (gc_audio_sp_task_start takes an OSScTask * now), shim_oracle.c, platform_test: they build against the typed platform or the reference kernel.',
    'tools/refactor/gram.py: the message "no NATIVE-IMAGE line: the head runner was built without game/native" is printed when the head runner dies at field 302 and wrote no hash line; make gram.py report the runner exit status and the last STATE line instead.',
    'tools/native/converted.tsv and design_decisions.tsv: write the design_decisions rows of the interfaces rest4 and rest5 changed (heap and scene-node hub callees, the queue / thread handles of nat_platform.h, osAiSetNextBuffer host pointer, taskrec as OSScTask); converted.tsv itself is regenerated by the Test phase (a diffcheck run), not by hand.',
]


def lane_numbers(lanes):
    for i, l in enumerate(lanes, 1):
        l['id'] = 'L%02d' % i


def main():
    early = P4.early_test()
    # first pass: files and rom (needed by the early-test mapping), no lanes yet
    files0 = R.load_files()
    meas0 = R.measure(files0)
    rom0 = R.rom_section(files0, meas0)
    ef = early_failures(meas0, rom0, early)
    early_by_file = collections.defaultdict(list)
    recheck = collections.defaultdict(list)
    all_early = []
    if ef:
        for kind, d in ef.items():
            for rec in d.values():
                r = dict(rec, category=kind)
                all_early.append(r)
                if kind in EARLY_SCOPE:
                    for p in rec['files']:
                        early_by_file[p].append(r)
                elif kind in EARLY_RECHECK or kind == 'nocases':
                    recheck[kind].append({'function': rec['function'], 'address': rec['address'], 'files': rec['files']})
    files, meas, rom, rows, scope, lanes, contract, wt, users, thunk_files, tot_out, tot_in, glue_files = build(early_by_file)
    print([(l['key'], len(l['files'])) for l in lanes], file=sys.stderr)
    assert len(lanes) <= MAX_LANES - 2 or os.environ.get('R5_SOFT'),('%d file lanes, the harness and gates lanes need two of %d' % (len(lanes), MAX_LANES))
    lanes.append({'key': 'harness', 'dedicated': 'harness', 'title': 'diffcheck harness: build and run against the switched tree out of the box (callee interposition by symbol, link needs, reference tree), infrastructure fixes of native/early-gates and native/early-dc-4, core_tests.sh', 'files': [], 'kind': 'infrastructure'})
    lanes.append({'key': 'gates', 'dedicated': 'gates', 'title': 'gates: regcheck, run_all build and link failures, oracle program wiring, gram.py message, design_decisions rows', 'files': [], 'kind': 'infrastructure'})
    lane_numbers(lanes)
    lane_of = {p: l['id'] for l in lanes for p in l['files']}
    ids_by_key = {l['key']: l['id'] for l in lanes}
    ids_by_key['lib'] = ids_by_key['kernel']        # the libc / libm shim functions are written in the kernel lane (nat_libc.c, nat_libm.c)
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
    # early rows with their lane
    kernel_id = next(l['id'] for l in lanes if l.get('dedicated') == 'kernel')
    early_rows = []
    for r in all_early:
        if r['category'] not in EARLY_SCOPE:
            continue
        for p in r['files'] or [None]:
            lid = lane_of.get(p)
            if lid is None and p and INTEG.match(p):
                lid = kernel_id if p.startswith('game/runtime/shims') or p.startswith('game/core') else None
            early_rows.append({'function': r['function'], 'address': r['address'], 'file': p, 'category': r['category'], 'evidence': r['evidence'], 'lane': lid})
    # ROM section
    rom_all, strict, typed_unc, stubs, glue_only, not_entry = P4.rom_report(files, meas, lane_of, ids_by_key)
    defs = collections.defaultdict(list)
    for p, d in meas.items():
        for u in d['units']:
            if u['kind'] == 'func':
                defs[u['name']].append(p)
    inv = {}
    for r in csv.DictReader(open('tools/coverage/data/functions.csv')):
        inv.setdefault(int(r['addr'], 16), r)
    al = P4.alias_map(meas)
    # addresses game code reaches (observed edges included) that no registration serves: C by name, else the files that name the address
    unserved_c = []
    unserved_nodef = []
    for a in rom_all['reached_unserved']:
        r = inv.get(a)
        nm = r['name'] if r else None
        names = ({nm} if nm else set()) | al.get(a, set())
        vs = set()
        for n in names:
            vs |= P4.name_variants(n)
        found = sorted({p for v in vs for p in defs.get(v, []) if meas[p]['class'] != 'test'})
        if found:
            unserved_c.append(a)
            continue
        hexa = '%08X' % a
        named = sorted(p for p, d in meas.items() if d['class'] != 'test' and re.search(hexa, d['text'], re.I))
        unserved_nodef.append({'address': '0x%08X' % a, 'name': nm, 'size': int(r['size']) if r else None, 'image': r['image'] if r else None,
                               'observed_calls': rom_all['reached'][a]['observed_calls'], 'c_defined_under_other_name_in': named[:4]})
    still_none = [x for x in unserved_nodef if not x['c_defined_under_other_name_in']]
    mac_by_addr = collections.defaultdict(list)
    for mname, (a, lab) in rom_all['macro_map'].items():
        mac_by_addr[a].append(mname)
    reg_calls = []
    for a, r in sorted(rom_all['reached'].items()):
        if not (r['macro_sites'] or r['literal_sites']):
            continue
        nm = inv[a]['name'] if a in inv else None
        names = ({nm} if nm else set()) | al.get(a, set())
        direct = sorted({v for n in names for v in P4.name_variants(n) if v in defs})
        serving = sorted(rom_all['served'].get(a, []))
        owner = sorted({lane_of.get(f) for f in serving} - {None})
        reg_calls.append({'address': '0x%08X' % a, 'rom_name': nm, 'macros': sorted(mac_by_addr.get(a, [])), 'macro_sites': r['macro_sites'],
                          'literal_sites': r['literal_sites'], 'caller_files': len(r['files']), 'direct_function': direct[:3], 'defined_in': serving[:3],
                          'definition_lane': owner, 'caller_lanes': sorted({lane_of.get(f) for f in r['files']} - {None}),
                          'integrator_only_callers': sorted(f for f in r['files'] if INTEG.match(f))[:4]})
    # lanes
    hub_ids = set()
    contract_ids = {id(x) for x in contract}
    iface_by_file = collections.defaultdict(list)
    for x in rows:
        iface_by_file[x['file']].append(x)
    out_lanes = []
    for ln in lanes:
        fl = sorted(ln['files'])
        tot = collections.Counter()
        for p in fl:
            tot.update(meas[p]['tot'])
        frows = []
        for p in fl:
            t = meas[p]['tot']
            frows.append({'file': p, 'class': meas[p]['class'], 'audit_hits': hits(t), **{k: t[k] for k in HIT_CATS}, 'macrocall': t['macrocall'], 'bridge': t['bridge'],
                          'weight': wt[p], 'iface_callees': len(iface_by_file.get(p, [])), 'address_words': sum(users.get(p, {}).values()),
                          'early_failures': len(early_by_file.get(p, []))})
        ic = []
        for x in rows:
            if x['file'] in ln['files'] and not INTEG.match(x['file']):
                c = x['callers']
                cf = sorted(q for q in (list(c) + list(x['registry_files'])) if q in meas and not INTEG.match(q))
                hint = []
                for q in (x['params'] or []):
                    hint.append('parameter %d `%s` (%s, %s): the typed pointer of the model object it addresses (a byte buffer for a block of bytes), not an N64 address' % (q['index'], q['name'], q['type'], q['why'] or 'used as an address'))
                if x['returns_address']:
                    hint.append('the integer result is an N64 address of an object: return the typed pointer (callers keep it as one)')
                ic.append({'function': x['function'], 'file': x['file'], 'typed_interface': hint, 'params': x['params'], 'returns_address': x['returns_address'], 'ret': x['ret'],
                           'rom_name': x['rom_name'], 'rom_address': x['rom_address'], 'contract': id(x) in contract_ids, 'typed_alternative': x['typed_alternative'],
                           'caller_files': len(cf), 'callers_in_lane': len([q for q in cf if q in ln['files']]),
                           'callers_outside_lane': [{'file': q, 'lane': lane_of.get(q)} for q in cf if q not in ln['files']][:60]})
        out_lanes.append({'id': ln['id'], 'key': ln['key'], 'dedicated': ln.get('dedicated'), 'kind': ln['kind'], 'title': ln['title'], 'file_count': len(fl),
                          'audit_hits': sum(hits(meas[p]['tot']) for p in fl), 'totals': {k: tot[k] for k in HIT_CATS + ('macrocall', 'bridge')},
                          'weight': sum(wt[p] for p in fl), 'files': frows, 'iface_callees': ic})
    attach_tasks(out_lanes, rows, contract, lane_of, glue_only, typed_unc, rom_all, early_by_file, early_rows, recheck, users)
    for l in out_lanes:
        if l['dedicated'] == 'harness':
            l['tasks'] = harness_tasks(recheck)
            l['extra_files'] = HARNESS_FILES
            l['early_recheck'] = {k: v for k, v in recheck.items()}
        if l['dedicated'] == 'gates':
            l['tasks'] = GATE_TASKS
            l['extra_files'] = GATE_FILES
    exceptions = [{'lane': l['id'], 'files': l['file_count'], 'audit_hits': l['audit_hits']} for l in out_lanes if l['file_count'] > MAX_FILES or l['audit_hits'] > MAX_HITS]
    # no-C rows: strict (nothing named like it anywhere): the C operators and the tail inside a parent
    noc_rows = [dict(r, disposition='c-operator') for r in strict if r['name'] in R.NODEF_CLASS] + \
               [dict(r, disposition='tail-inside-parent') for r in strict if r['name'] not in R.NODEF_CLASS]
    no_c_total = len(noc_rows)
    integ = []
    for p, d in sorted(meas.items()):
        if INTEG.match(p):
            t = d['tot']
            if hits(t) or t['macrocall']:
                integ.append({'file': p, 'class': d['class'], **{k: t[k] for k in HIT_CATS}, 'macrocall': t['macrocall']})
    n_users = sum(sum(v.values()) for v in users.values())
    addr_view = {'method': 'uses of nat_map_n64 / nat_map_host / nat_ptr* / nat_obj_at / nat_cell* / nat_win_* / nb_get/put/view* / lk_* / nat_local_* / nat_alias_n64 / nat_attach* in function units that are not registry thunks (pp_thunk_*, thunk_*, hand_*), non-test, outside the integrator files',
                 'files': len(users), 'uses': n_users, 'by_function': {k: v for k, v in sorted(tot_out.items(), key=lambda kv: -kv[1])},
                 'uses_inside_registry_thunks': sum(tot_in.values()),
                 'by_file': [{'file': p, 'lane': lane_of.get(p), 'uses': users[p], 'total': sum(users[p].values())} for p in sorted(users, key=lambda p: -sum(users[p].values()))],
                 'thunk_files': {'count': len(thunk_files), 'note': 'files that define pp_thunk_* / pp_info_* (registry thunks and registrations): mechanical removal in the integrator once no registry call remains (tools/native/collapse_natcall.py is the pattern), after the lanes'}}
    plan = {
        'branch': BRANCH, 'base': BASE,
        'scope': 'every non-test, non-generated source of game/ (classes prod, header, other, runtime-other of tools/native/end_state_audit.py), plus tools and Mac bridge files named per lane',
        'limits': {'max_lanes': MAX_LANES, 'max_files_per_lane': MAX_FILES, 'max_audit_hits_per_lane': MAX_HITS,
                   'audit_hits': 'addr + cpu + dispatch + image of tools/native/end_state_audit.py patterns on raw lines (the totals equal the audit table)', 'exceptions': exceptions},
        'common_rules': COMMON_RULES,
        'audit': {'table': audit_text.split('\n\n')[0], 'by_directory': audit_text.split('\n\n')[1] if '\n\n' in audit_text else '', 'by_class': summary},
        'hits': {'by_file': by_file, 'macro_sites_by_file': macro,
                 'note': 'addr / cpu / dispatch / image per file and function with the audit patterns on raw lines; `code` is the same count with comments and string literals blanked; cpu is 0 outside the test class'},
        'rom': {'served_addresses': len(rom_all['served']), 'reached_addresses': len(rom_all['reached']), 'inventory': rom_all['inventory'], 'dead': rom_all['dead'], 'live': rom_all['live'],
                'no_c_definition': {'count': no_c_total,
                                    'definition': 'a live ROM / overlay function of tools/coverage/data/functions.csv that no PPPortInfo registration serves and that no function named like it (also its pp_ / nat_ form and the alias of a `ROM: 0xADDR name (= alias)` comment) defines anywhere in game/, plus ROM code blocks whose C is a loud stub',
                                    'functions': noc_rows, 'stub_prints_in_compiled_code': stubs,
                                    'needs_new_c': 0,
                                    'why_no_lane': 'none of the %d needs C: __floatundisf, __udivdi3, __ashldi3 and __muldi3 are compiler-support routines (the C operator is the native form: 64-bit divide, shift, multiply and unsigned 64-bit to float; decision rows exist in design_decisions.tsv), and highscore_entry_anim 0x80104A58 is the tail of highscore_name_entry_draw (0x80104704) whose instructions are inside that function in fe10_ptend.c. The entity_update (0x800C6AA0) wheel special-surface block, a loud STUB in the host mirror tools/track/mirror/track_collision.c, is written in C in game/physics/pa_wheel_force.c:183 (surfaces 3, 4 and 7 when out[1] < TRIGGER_DEPTH, gated on the record pl_excluded / clear and car->respawn != -1, calling battle_hit_event, car_respawn_start and pp_snd_play): the Test phase verifies it against 0x800C6F20..0x800C7018. So there is no "no C definition" lane (the split rule of at most 10 functions per lane has nothing to split).' % no_c_total},
                'reached_unserved_addresses': {'count': len(rom_all['reached_unserved']), 'c_by_name': len(unserved_c), 'c_under_other_name': len(unserved_nodef) - len(still_none), 'no_c_anywhere': len(still_none),
                                               'renamed': unserved_nodef,
                                               'note': 'addresses that game code reaches (rom_calls.h macros, pp_call literals, computed targets, targets observed in the 22 sessions) that no non-test registration serves; the 25 without a function of the ROM name are the boot spine, the VI manager and the SI / timer routines whose C exists under rest4 names (boot_spine.c, boot_vi.c, boot_libultra.c, nat_hw.c, pad_host_read.c): each names its address in a comment there'},
                'typed_c_exists_but_nothing_calls_it': {'count': len(typed_unc), 'functions': typed_unc,
                                                          'note': 'unserved by any registration, C written (game/libultra os_*.c, nat_gu.c, nat_vsprintf.c, battle inside-parent functions) on the typed kernel objects; connecting them is the kernel lane (battle ones: their parents call them, the battle files are in subsystem lanes)'},
                'only_c_in_removed_glue': {'count': len(glue_only), 'functions': glue_only,
                                           'note': 'served only by game/boot, game/runtime or core/os_shim.c and no surviving function of that name: the lane of the file that holds them (`lane`) writes the end-state definition under the ROM name, typed, no PPArg thunk; the glue is deleted by the integrator'},
                'reached_not_function_entry': ['0x%08X' % a for a in not_entry],
                'computed_call_sites': rom_all['computed_sites'],
                'method': 'reached = rom_calls.h macros used by non-test code + literal addresses of pp_call_* / CI / CV / fe_t3_* + static targets of computed calls (dispatch_targets.tsv, dispatch_sites.tsv) + targets observed in the 22 sessions (callgraph_dynamic.tsv); served = PPPortInfo registrations of non-test code + the shim table'},
        'iface': {'method': 'integer parameters used as addresses (rest3_plan.iface_section) and integer returns of nat_map_n64 / nat_alias_n64 / nat_obj_n64 / nat_local_addr; callers = direct calls by name + the registry macro / literal call files of the ROM address',
                  'callees': [{k: x[k] for k in ('function', 'file', 'params', 'returns_address', 'ret', 'rom_name', 'rom_address', 'typed_alternative', 'registry_sites')} |
                              {'caller_files': len(x['callers']), 'lane': lane_of.get(x['file']), 'contract': id(x) in contract_ids}
                              for x in rows if not INTEG.match(x['file'])],
                  'address_view_primitives': [{'function': x['function'], 'file': x['file'], 'caller_files': len(x['callers'])} for x in rows if INTEG.match(x['file'])],
                  'contracts': P4.contract_table(contract, lane_of, ids_by_key)},
        'address_view_users': addr_view,
        'registry': {'macros_defined': len(rom_all['macro_map']), 'macro_sites': sum(r['macro_sites'] for r in reg_calls), 'literal_sites': sum(r['literal_sites'] for r in reg_calls),
                     'callees': len(reg_calls), 'by_callee': reg_calls},
        'lanes': out_lanes,
        'early_test': {'present': early['present'], 'source': 'tools/native/early_test.json and early_test.md on branch native/early-test, commit 193b7063 (pass on fb8e0cac = native/rest2)',
                       'totals': early['data']['totals'] if early.get('data') else None,
                       'failing_functions': {k: len(v) for k, v in (ef or {}).items()},
                       'fix_rows': early_rows, 'recheck_after_harness': {k: v for k, v in recheck.items()},
                       'not_function_failures': [
                           {'failure': 'music_start pp_sndSeqPlayEx N64 address vs host pointer (field 302, 15 of 22 G-ram sessions, 9 of 11 play scripts, 6 of 6 playthru)', 'lane': ids_by_key.get('music302') or ids_by_key.get('music302a')},
                           {'failure': 'hw_sample_cache_resolve piece_*[4] overrun (SIGABRT) and the PI DMA of the sample-directory word 0x100', 'lane': ids_by_key.get('music302') or ids_by_key.get('music302a')},
                           {'failure': 'Controller Pak sessions stuck in state 2, rumble_thread_main blocked in osRecvMesg', 'lane': next((l['id'] for l in lanes if 'game/save/rumble_thread_main.c' in l['files']), None)},
                           {'failure': 'G-ram field-1 differences of the 7 completing sessions (26,124 bytes in 855 ranges)', 'lane': kernel_id},
                           {'failure': 'regcheck: 6 undefined symbols, registry_prod.c:1910-1911 unsorted, 22 stale allow-list lines', 'lane': ids_by_key.get('gates')},
                           {'failure': 'run_all.sh: 15 build or link failures of test programs', 'lane': ids_by_key.get('gates')},
                           {'failure': 'diffcheck harness: callee replay sees 0 direct calls, link needs, NoSource callees, reference tree, -t semantics', 'lane': ids_by_key.get('harness')},
                           {'failure': 'tools/native/core_tests.sh did not build ser_test and the other standalone tests (gc_mem_ops link, hidden stderr)', 'lane': ids_by_key.get('harness')},
                           {'failure': 'race script never reaches the first racing frame; the scene_mtx_instance NaN AnimObj matrix', 'lane': next((l['id'] for l in lanes if l.get('dedicated') == 'crash'), None)}]},
        'integrator': {'files': integ, 'totals': {k: sum(f[k] for f in integ) for k in HIT_CATS + ('macrocall',)},
                       'job': 'runs only in the integrator after every lane is merged: delete the address view (core/core.c accessors, runtime/pp_rt.h pp_ld_/pp_st_/pp_p/pp_copy/pp_zero, native/native_ser.c nat_mem_* and the residue image, state.h, records.h, gc_mem_ops, nat.h, nat_thunk*.h), the registry (runtime/rom_calls.h, registry_prod.c, pp_registry.c, hand_adapters.c, hand_discovered.c, pp_fallback_stub.c, shims and shims/gen, the adapter .mk lanes), the pp_thunk_* / pp_info_* definitions of the %d files that hold them, and core/os_shim.c; link nat_platform.c; then rebuild the oracle registries' % len(thunk_files)},
        'outside_game': R.outside_game(), 'residual_stubs': R.residual_stubs(meas, lane_of),
        'left_items': left_items(exceptions, out_lanes, early),
    }
    json.dump(plan, open(OUT, 'w'), indent=1)
    if '--doc' in sys.argv:
        doc_section(plan, audit_text)
    print(audit_text)
    print('rom: served %d reached %d live %d; no C definition %d (%s); reached-unserved %d (C by name %d, under another name %d, none %d); typed C unconnected %d; only C in removed glue %d; stub prints %d' % (
        len(rom_all['served']), len(rom_all['reached']), rom_all['live'], no_c_total, ', '.join(r['name'] for r in noc_rows),
        len(rom_all['reached_unserved']), len(unserved_c), len(unserved_nodef) - len(still_none), len(still_none), len(typed_unc), len(glue_only), len(stubs)))
    print('address words in real code: %d uses in %d files; registry thunk files %d' % (n_users, len(users), len(thunk_files)))
    print('early: ' + ', '.join('%s %d' % (k, len(v)) for k, v in (ef or {}).items()), '; fix rows', len(early_rows))
    print('iface callees %d (contract %d)' % (len([x for x in rows if not INTEG.match(x['file'])]), len(contract)))
    for l in out_lanes:
        print(l['id'], l['key'], l['file_count'], 'hits', l['audit_hits'], 'macro', l['totals']['macrocall'], 'weight', l['weight'], 'early', len(l['early_test_fixes']), l['title'][:60])
    print('exceptions', exceptions)
    print('files in lanes', len(lane_of), 'unassigned scope hits:', sorted(p for p in meas if (hits(meas[p]['tot']) or meas[p]['tot']['macrocall']) and not INTEG.match(p) and p not in lane_of))


def doc_section(plan, audit_text):
    """append the plan section to plans/native-conversion.md (once)"""
    path = 'plans/native-conversion.md'
    text = open(path).read()
    head = '## Rest round 5, plan (branch `native/rest5-plan`'
    if head in text:
        return
    L = []
    w = L.append
    w('')
    w(head + ', from `native/rest4` 0c4856cb; code only, nothing run)')
    w('')
    w('`python3 tools/native/rest5_plan.py --doc` (from `rest4_plan.py`; writes `tools/native/rest5_plan.json`) measured the tree exactly as `native/rest4` leaves it. The generated files and `heap_types.spec` are unchanged by it.')
    w('')
    w('**Audit** (`end_state_audit.py`):')
    w('')
    w('```')
    w(audit_text.split('\n\n')[0])
    w('```')
    w('')
    nonint = [f for f in plan['hits']['by_file'] if f['class'] != 'test']
    lane_by_file = {q['file']: l['id'] for l in plan['lanes'] for q in l['files']}
    w('Outside the test class: addr %d, cpu %d, dispatch %d, image %d in %d files (`hits.by_file` has each by file and function). By file (function addr/dispatch/image):' % (
        sum(f['addr'] for f in nonint), sum(f['cpu'] for f in nonint), sum(f['dispatch'] for f in nonint), sum(f['image'] for f in nonint), len(nonint)))
    w('')
    for f in nonint:
        fn = ['%s %s' % (x['function'], '/'.join(str(x.get(k, 0)) for k in ('addr', 'dispatch', 'image'))) for x in f['functions']]
        w('- `%s` (%s): %s' % (f['file'], lane_by_file.get(f['file'], 'integrator'), '; '.join(fn[:14]) + (' ...' if len(fn) > 14 else '')))
    w('')
    r = plan['rom']
    nc = r['no_c_definition']
    ru = r['reached_unserved_addresses']
    w('**ROM / overlay functions with no C definition anywhere in game/** (`rom.no_c_definition`): %d, none of which needs C (%s). Of the %d addresses that game code reaches and no registration serves, %d have a function of the ROM name, %d have their C under a rest4 name (boot spine, VI manager, SI and timer routines) and %d have none. %d functions have their only C in registry glue (`rom.only_c_in_removed_glue`, each assigned to the lane of its file) and %d have typed C that nothing calls (`rom.typed_c_exists_but_nothing_calls_it`: libultra and battle inside-parent functions).' % (
        nc['count'], ', '.join(x['name'] for x in nc['functions']), ru['count'], ru['c_by_name'], ru['c_under_other_name'], ru['no_c_anywhere'],
        len(r['only_c_in_removed_glue']['functions']), len(r['typed_c_exists_but_nothing_calls_it']['functions'])))
    w('')
    ic = plan['iface']['callees']
    av = plan['address_view_users']
    bf = av['by_function']
    w('**Callees with an N64-address interface** (`iface`): %d callees outside the address view (%d are contracts: callers in more than one lane), %d primitives inside it. **Address words in real code** (`address_view_users`): %d uses in %d files outside a registry thunk (`nat_map_n64` %d, `nat_map_host` %d, `nat_obj_at` %d, `nat_ptr*` %d); %d more uses are inside registry thunks, and %d files define `pp_thunk_*` / `pp_info_*` (the integrator removes them mechanically). Registry: %d macros, %d macro sites and %d literal sites over %d callees.' % (
        len(ic), sum(1 for c in ic if c['contract']), len(plan['iface']['address_view_primitives']), av['uses'], av['files'], bf.get('nat_map_n64', 0), bf.get('nat_map_host', 0),
        bf.get('nat_obj_at', 0), sum(v for k, v in bf.items() if k.startswith('nat_ptr')), av['uses_inside_registry_thunks'], av['thunk_files']['count'],
        plan['registry']['macros_defined'], plan['registry']['macro_sites'], plan['registry']['literal_sites'], plan['registry']['callees']))
    w('')
    e = plan['early_test']
    w('**Early test pass** (`tools/native/early_test.json`, branch `native/early-test`, pass on `fb8e0cac`): failing functions mapped to files by ROM address: %s. Files of the categories fault, value, overrun, music and perturbed (%d fix rows) are lane files and each lane lists its rows (`lanes[].early_test_fixes`); the callee-replay, link, no-source and call-sequence failures are the harness lane\'s to re-triage (`early_test.recheck_after_harness`); the named failures have their lane in `early_test.not_function_failures`.' % (
        ', '.join('%s %d' % kv for kv in sorted(e['failing_functions'].items())), len(e['fix_rows'])))
    w('')
    w('**Lanes** (%d of at most %d; no lane over %d files or %d audit hits (addr + cpu + dispatch + image)):' % (len(plan['lanes']), MAX_LANES, MAX_FILES, MAX_HITS))
    w('')
    w('| lane | key | content | files | hits | macrocall | iface | address words | early fixes | glue functions |')
    w('|---|---|---|---:|---:|---:|---:|---:|---:|---:|')
    for l in plan['lanes']:
        w('| %s | %s | %s | %d | %d | %d | %d | %d | %d | %d |' % (l['id'], l['key'], l['title'][:150].replace('|', '/'), l['file_count'], l['audit_hits'], l['totals']['macrocall'], len(l['iface_callees']),
                                                                    sum(sum(v.values()) for v in l['address_word_users'].values()), len(l['early_test_fixes']), len(l['glue_functions'])))
    w('')
    t = plan['integrator']['totals']
    w('The integrator (not a lane) runs last: it deletes the address view, the registry, the thunks and `core/os_shim.c` (`integrator.job`; `integrator.files` has its files with their hits: addr %d, dispatch %d, image %d).' % (t['addr'], t['dispatch'], t['image']))
    open(path, 'a').write('\n'.join(L) + '\n')


def left_items(exceptions, lanes, early):
    items = [
        {'item': 'the final address-view and registry removal runs only in the integrator, not as a lane (owner rule): core/core.c accessors, pp_rt.h, native_ser.c nat_mem_* and the residue image, state.h / records.h, gc_mem_ops, nat.h and nat_thunk*.h, the registry and the pp_thunk_* / pp_info_* definitions of every file',
         'plan': 'integrator after the merge of every lane (see `integrator.job`); the lanes remove every user first'},
        {'item': 'a callee whose callers cannot all stay in one lane under the 25-file limit keeps its callers in other lanes (`iface.contracts`: %d rows)' % sum(1 for l in lanes for c in l['iface_callees'] if c['contract']),
         'plan': 'the owner lane writes the typed interface under the same exported name and converts its own callers; every other lane calls it through the contract (`contracts_used` per lane)'},
        {'item': 'no function has no C definition that needs writing: the 5 inventory entries without a function (4 compiler-support C operators, 1 tail inside a parent) need no C',
         'plan': 'recorded in `rom.no_c_definition.why_no_lane`; the Test phase verifies the wheel special-surface block of pa_wheel_force.c against the ROM'},
        {'item': 'early-test failures that the harness caused (callee replay, link, no-source, no recorded calls) cannot be decided before the harness lane runs',
         'plan': 'harness lane first; `early_test.recheck_after_harness` lists the functions to re-triage, each goes to the lane that owns its file when its diff persists'},
    ]
    if exceptions:
        items.append({'item': 'lanes over a limit: %s' % exceptions, 'plan': 'none'})
    return items


if __name__ == '__main__':
    main()
