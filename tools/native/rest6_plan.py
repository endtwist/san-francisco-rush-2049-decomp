#!/usr/bin/env python3
"""tools/native/rest6_plan.py -- plan of the sixth round of the rest of the native conversion (code only).

    python3 tools/native/rest6_plan.py [--doc]   (from anywhere in the repo; writes tools/native/rest6_plan.json, --doc appends the plan section to plans/native-conversion.md)

Reuses the measurement of tools/native/rest5_plan.py / rest4_plan.py / rest3_plan.py (same audit patterns, same raw-line counting, so the
totals reconcile with tools/native/end_state_audit.py) and reports, for the state after the merge of rest round 5 (native/rest5):
  1. hits    every remaining addr / cpu / dispatch / image hit outside the test class, by file and function
  2. rom     the ROM / overlay functions without a C definition (reached by game code and without any C; the wider inventory without a
             function of the ROM name, with its disposition), the functions whose only C is registry glue, the addresses whose C has another name
  3. iface   callees that still take or return an N64 address, and every file that still reads or builds an address word in real code
  4. member_families  u32 address-word members of shared records that become typed pointers / function pointers (one owner lane edits every file)
  5. early   the failures of tools/native/early_test.json (branch native/early-test) turned into per-file fix lists
  6. lanes   at most 24 lanes of whole files, no lane over 25 files or 150 audit hits (addr + cpu + dispatch + image): the dedicated lanes (function
             pointers, kernel, front-end ports, boot spine, Controller Pak, resources, field-302 audio, memory-image readers, first-race crash), the
             subsystem lanes (registry call sites, address words and early-test failures of one subsystem), the harness lane and the gates lane
"""
import collections, csv, fnmatch, json, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import rest4_plan as P4          # imports rest3_plan, which chdirs to the repo root
R = P4.R
E = P4.E
INTEG, GLUE, hits, HIT_CATS = P4.INTEG, P4.GLUE, P4.hits, P4.HIT_CATS

BRANCH = 'native/rest6-plan'
BASE = 'native/rest5 daae55d8b3ea141e73768958d7cafd58819cafee'
MAX_FILES, MAX_HITS, MAX_LANES = 25, 150, 24
OUT = 'tools/native/rest6_plan.json'


def L(*pats):
    return list(pats)


# ------------------------------------------------------------------------------------------------------------------ seeds
# first matching seed wins; every file of an ALWAYS seed is a lane file, hit or not
SEEDS = [
    ('fnptr', 'function-pointer members: the callbacks held as ROM address words (Blit.anim_func and the procedural-blit function of Blit.info, the sprite callback of ui_frame_draw.c, the overlay wrapper, CarSlot.cb) become typed function pointers, with every file that stores, compares or calls one', L(
        'game/hud/NewMultiBlit.c', 'game/hud/blit_native.h', 'game/boot/boot_overlay.c', 'game/boot/blit_hide_callback.c', 'game/boot/struct_callback_init.c',
        'game/boot/callback_init.c', 'game/boot/boot_online.c', 'game/frontend/fe10_ptpak.c', 'game/frontend/ui_box_create.c', 'game/frontend/ui_frame_draw.c',
        'game/frontend/fe10_cardraw.c', 'game/race/finish_state_alt.c', 'game/battle/battle_hud_attach.c',
        'game/render/car_trail_slot_init.c', 'game/render/car_visuals_hide.c', 'game/render/car_anim_slot_init.c', 'game/render/car_part_slots_init.c',
        'game/render/car_native.h', 'game/objects/car_effects_update.c', 'game/objects/car_anim_slot_update.c',
        'game/audio/car_scene_slots_init.c', 'game/audio/car_models_quads_create.c', 'game/save/car_slot_nodes_init.c')),
    ('kernel', 'kernel: threads, message queues, timers, scheduler and the PI / SP / VI devices as native platform code (nat_platform, typed handles) and the converted units that name queues or threads', L(
        'game/boot/boot_os.c', 'game/boot/boot_sched.c', 'game/boot/boot_vi.*', 'game/boot/boot_gfx.c', 'game/libultra/*',
        'game/native/nat_platform.*', 'game/native/nat_hw.*', 'game/native/nat_host.*', 'game/native/nat_locks.*', 'game/native/nat_queues.*')),
    ('feports', 'front-end ports of game/boot (boot_frontend, boot_menu, boot_mode, boot_players: fe_menu_*, fe_players_*, fe_mode_*, fe_startup_*, fe_after_title_*, fe_pak_check_text) as end-state definitions under their ROM names, with their callers in game/frontend', L(
        'game/boot/boot_frontend.c', 'game/boot/boot_menu.c', 'game/boot/boot_mode.c', 'game/boot/boot_players.c', 'game/frontend/fe10_menudraw.c')),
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
    ('crash', 'first-race crash: the NaN in the AnimObj matrix that scene_mtx_instance reads (find the writer, fix the cause); the unsafe LevelObject cast of the battle adapters', L(
        'game/render/scene_mtx_instance.c', 'game/camera/anim_object_start.c', 'game/camera/camera_native.h', 'game/objects/anim_path_reset.c',
        'game/math/quat_to_mat3.c', 'game/audio/venue_placements_spawn.c', 'game/frontend/fe10_attract.c', 'game/physics/venue_native.h',
        'game/render/scene_mtx_*.c', 'game/render/anim_state_update.c', 'game/camera/level_object_pools_init.c', 'game/physics/venue_ids_init_and_spawn.c',
        'game/physics/venue_object_node_activate.c', 'game/native/nat_level_obj.h', 'game/battle/battle_adapters.c', 'game/battle/src/battle_main2.c')),
]
SEED_MIN = {'resources': 2}     # loaders and road tables are split in two
ALWAYS = ('fnptr', 'feports', 'kernel', 'music302', 'image', 'crash')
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
        sub = pack(sorted(by_seed[key], key=lambda a: a[0]), wt, meas, SEED_MIN.get(key, 1))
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
    'image': ['Rush2049-Mac/Sources/GameCoreBridge/gcb.c', 'Rush2049-Mac/Sources/GameCoreBridge/include', 'Rush2049-Mac/Sources/RenderHLE',
              'Rush2049-Mac/Sources/Game/GameCore.swift', 'Rush2049-Mac/Sources/Game/Game.swift', 'Rush2049-Mac/Sources/Game/SelfTest.swift',
              'Rush2049-Mac/Tests/Rush2049Tests/GameCoreTests.swift'],
    'kernel': ['tools/playable/run.c', 'tools/sbs', 'tools/standalone', 'tools/native/design_decisions.tsv', 'game/native/nat_audio_task.c', 'game/native/nat_libc.c', 'game/native/nat_libm.c'],
    'spine': ['tools/playable/run.c (the BootConfig hook users)'],
    'crash': ['tools/native/heap_types.spec', 'tools/native/pointer_types_extra.tsv', 'game/battle/battle_adapters.c (lines 57-58)', 'game/battle/src/battle_main2.c (line 37)'],
    'resources': ['tools/native/heap_types.spec'],
    'fnptr': ['tools/native/heap_types.spec', 'tools/native/gen_native.py', 'tools/native/native_model.md', 'game/native/native_ser.c (the callback table of nat_export / nat_import, a new file game/native/nat_callbacks.c)'],
    'music302': ['tools/native/heap_types.spec'],
}
HARNESS_FILES = ['tools/native/dc.py', 'tools/native/diffcheck', 'tools/native/harness/dc_iface.h', 'tools/native/harness/dc_main.c',
                 'tools/native/harness/state_identity.c', 'tools/native/harness/state_native.c', 'tools/native/integrate/dcdrive.py',
                 'tools/native/record_calls.py', 'tools/native/core_tests.sh', 'tools/native/res_test.c', 'tools/native/platform_test.c',
                 'tools/native/platform_ref.c', 'tools/native/mem_ops_stub.c', 'tools/native/README.md', 'tools/native/integrate/README.md',
                 'tools/playable/run', 'tools/refactor/gram.py']
GATE_FILES = ['game/run_all.sh', 'game/audio/test/test_mixer.c', 'game/battle/src/battle_rules.c', 'game/crash/test/oracle_crash.c', 'game/physics/test/oracle_physai.c',
              'game/race/test_race.c', 'game/race/rftest/oracle_rf.c', 'game/unlocks/test/unlocks.h', 'game/frontend/test (fe10 oracle link)', 'game/boot/test (boot link)',
              'tools/render/rdl_frame_oracle.c', 'game/tests/oracle_loop', 'game/tests/oracle_ui', 'game/tests/oracle_world', 'game/tests/oracle_vehicle',
              'game/tests/oracle_musyx', 'game/tests/prodcheck', 'game/runtime/Makefile (regcheck, prodcheck: -lz)', 'tools/port/data/regcheck_allow.txt', 'tools/port/regcheck.py',
              'tools/refactor/gram.py (message "no NATIVE-IMAGE line")', 'game/physics/test/tools/wall_dumps.c', 'tools/audio/app/appaudio.c', 'tools/gate/crash_compare.c',
              'tools/gate/crash_drive.c', 'tools/gate/main_thread_oracle.c', 'tools/gate/standalone_app.c', 'tools/gate/standalone_drive.c', 'tools/gate/walls_rom.c',
              'tools/xtrack/drive_cmp.c', 'tools/xtrack/proto_drive.c']

SPECIFIC = {
    'fnptr': [
        'Typed function pointers. The callbacks that the shared records hold as ROM address words are called through pp_call_* by address today: `Blit.anim_func` (game/hud/NewMultiBlit.c `blit_anim_run`: a table of ported callbacks keyed by ROM word, then `pp_call_i(blit->anim_func, ...)` for the callbacks that are static thunks in front-end and battle files), the procedural-blit function that `NewMultiBlit` stores in `Blit.info` (`nat_ptr(d->animfunc)`), the sprite callback of ui_frame_draw.c `sprites_draw` (`pp_call_v(e->tex, ...)` for a slot with SPRITE_CALLBACK, the palette word is its argument), `CarSlot.cb` (render/car_visuals_hide.c switches on the ROM word, objects/car_effects_update.c `slot_callback_fn(callback->cb)`, seven writers store literal ROM addresses), the overlay entry table of boot_overlay.c (`pp_unported_call(e->w.addr)`).',
        'Model change first (this lane owns it, commit it before the rest): a member kind for a function pointer in tools/native/heap_types.spec and gen_native.py (generated member of a typed function-pointer type; the same spec line gives the ROM address of each callback in a small table in a new file game/native/nat_callbacks.c, which only nat_export / nat_import and the diffcheck state module read to compose the N64 image word; no game code reads a code address). Retype `Blit.anim_func`, `CarSlot.cb`, the `animfunc` word of BlitDescriptor and the callback member of the sprite table; `Blit.info` of a procedural blit holds the draw function through the same kind, `Blit.name` and `Blit.image` become a typed name pointer and a typed image pointer (the heap-word members of the pool, see `member_families`). Regenerate (gen_native.py), then convert every user: the stores take the callback by its C name, the comparisons compare pointers, `blit_anim_run` calls the pointer, nothing dispatches on a ROM word.',
        'The callbacks that are static thunks of front-end and battle files (fe10_cardraw.c, fe10_ptpak.c e_draw, battle_hud_attach.c, ui_box_create.c word40 and the hud *_anim.c files that NewMultiBlit lists) are exported under their C names with the signature the pointer type names; a file of another lane that only clears or compares the member (`anim_func = 0`, `cb != 0`) needs no change.',
        'The Mac bridge and the harness keep seeing ROM address words only through nat_callbacks.c (G-ram compares the composed image), never through game code.'],
    'kernel': [
        'The kernel runs on game/native/nat_platform.c, nat_hw.c, nat_host.c, nat_locks.c, nat_queues.c; what is left here is every N64-address identity: boot_os.c (`STACK_REGION_BASE` 0x80800000, `BOOT_STACK_TOP`, `PP_STACK_TOP` and `pp_scratch`: the shadow stacks of the emulated frames; `boot_os_stack_high_water`, `boot_os_stack_slice` are read by tools/playable/run.c and the BootStats report; once no NAT_FRAME_* user remains the shadow stack region and these two accessors go and the runner stops printing stack_hw), `gc_pi_dma_to_rdram(u32 rom, u32 address, u32 size)` (weak, host pointer destination: its callers are boot_res.c, nat_hw.c and tools), `n64_of` and `boot_os_set_host_pri(u32 t)` of boot_sched.c (OSScTask / OSThread pointers), the BootConfig hook arguments of boot.h (`present(…, u32 framebuffer, …)` and the SP task hook: typed handles and pointers, with tools/playable/run.c, tools/sbs and tools/standalone changed in this lane).',
        'The functions of `glue_functions` (osScAddClient, viUpdateTime, viGetTimeToDeadline, viDeadlinePassed, update_viewport, __isnan, __isinf, bzero_alt: today only game/runtime/shims/shims.c and shims/gen/*.c define them, as pp_shim_* with PPArg) get their end-state definition under the ROM name, typed, in nat_platform.c / nat_libc.c / nat_libm.c; the registry entries go with the integrator.',
        'audio=0 in the boot SUMMARY line, diagnosed by reading: tools/playable/run.c prints `boot_stats.audio_tasks`, which boot_os.c counts for `NAT_STAT_AUDIO_TASK`; nat_hw.c raises that stat at lines 240-241 only for an OSTask of type 2 that reaches `osSpTaskLoad`, and the audio task no longer does: hw_task_submit / audio_task_submit.c hand the AudioBlocks to `nat_audio_task_submit` (game/native/nat_audio_task.c), which raises no stat. Count a non-empty task in nat_audio_task_submit (a stat through the same device hook) and let `ai_events` count the AI buffer events; then check by reading that the audio thread posts and the sink receives the blocks.',
        'Every wait or send on a queue that nat_host.c / nat_queues.c owns uses the platform lock (rest3 found one such queue only by running the game): read every os*Mesg and lock site of the files of this lane and the spine lane and give every user of one object the same lock.',
        'G-ram field-1 differences of the early pass (7 sessions, 26,124 differing bytes in 855 rdram ranges: gViewportPendingFrames 0x8002B011, gDmaInitialized 0x8002B030, gEventTypeFlag+3 0x8002C353, `initialized` 0x8002C630, gScheduler+0x1 and +0x21, dl_buffer 0x8002EBB0, gDmaMessageQueue 0x8002F190, gLzssSrc+1 0x800354A1, pool list 0x800426B0): the native boot and scheduler init must write every member the original writes; find each writer in the ROM (tools/dc, names.tsv) and write it in the init.',
        'Unverified by the code phase, for the Test phase: taskrec as OSScTask (rdp_size points at a zero OSScSize), the audio path with no scheduler task, osAiSetNextBuffer taking a host pointer, the controller power-on wait on a local queue.'],
    'spine': [
        'Boot spine: `boot_spine.c` (main, game_init, game_thread, loader_thread_main, render_thread_entry, game_loop, decomp_lock_*, __setfpcsr, lzss / inflate entries, vi_mode_index), `boot_adapters.c` (osCreateScheduler, the __sc* scheduler routines, viScheduleTick, viAddTicks, display_mode_tick, entrypoint, res_request, voice_manager_start: registered by ROM address with PPArg thunks) and boot.h: the thread entries and callbacks are function pointers handed to the platform, nothing registers them by ROM address; the 29 addresses that game code reaches and no registration serves are the entries of this file and of boot_vi.c / boot_libultra.c / nat_hw.c under their rest4 names (`rom.reached_unserved_addresses.renamed`): each gets its end-state definition under the ROM name or its caller calls the rest4 name directly.',
        '`bsp_inflate(u32 rom, void *dst, u32 alloc)`, `bsp_lzss(u32 rom, void *dst)`, `inflate_rom_to` / `lzss_decode_to` (u32 dst), `load_overlay(u32 dst, ..., u32 clear_start)` of modes/playgame_state_change.c: typed destination pointers and typed resource handles (a (bank, index) of the resources, not a cartridge address) with the callers of this lane.',
        'The glue functions of `glue_functions` of this lane (boot_adapters.c, viewport_setup.c, title_pos_calc.c, frame_callback*.c, callback_*.c, game_late_init.c, sfx_flag_set_effects_volume.c) are ROM functions whose only C is the registry glue: each gets a typed end-state definition under the ROM name (parameters and result as the ROM function has them), called directly by its callers with no PPArg thunk.'],
    'feports': [
        'The front-end ports that live in game/boot (boot_frontend.c: fe_after_title_screen, fe_menu_row_enabled, fe_menu_screen, fe_startup_screen, fe_startup_text, fe_after_title_text, fe_pak_check_text; boot_menu.c: fe_menu_update, fe_menu_enter, fe_menu_draw_3d, fe_menu_draw; boot_mode.c: fe_mode_enabled, fe_mode_animate, fe_mode_setup, fe_mode_screen; boot_players.c: fe_players_row_flags, fe_players_pad_status, fe_players_leave, fe_players_set_substate, fe_players_car_taken, fe_players_other_in_car, fe_players_other_in_name, fe_players_choose, fe_players_entry_init, fe_players_setup, fe_players_screen, func_80395E8C, func_803968C0) are overlay-1 ROM functions (0x8038F454..0x803AF744) whose only C is that registry glue (`glue_functions`): each gets a typed end-state definition under its ROM name (parameters and result as the ROM function has them), with its callers calling it directly (fe10_menudraw.c calls fe_mode_enabled, fe_players_car_taken and the fe_players_other_* checks; it is in this lane), no PPArg thunk and no registration by ROM address. Read each against the ROM disassembly (tools/dc): behaviour-identical, structured control flow, real locals, typed pointers.',
        'The two ROM functions that have no name in the inventory (func_80395E8C 2604 bytes and func_803968C0 1560 bytes of the players screen) are named after what the code does (tools/refactor/names conventions; rushtherock for names and facts only) while keeping the ROM name in the `ROM:` comment.'],
    'pak': [
        'Controller Pak / SI / PIF on typed platform objects: boot_libultra.c, boot_pfs_rom.c, boot_pfs.c, boot_pak.c are the native pak model after rest5 (0 addr hits); what is left is the address words their callers hold: `ghost_slot_arg(u32 n64)` (native/nat_ghost.h, 6 caller files), `block_find` / `heap_free_here(u32 address)` (frontend/ghost_entry_images_release.c), `note_in_port(s32 id)`, the `note_n64` word of the PakNoteHandle (audio/profile_track_option_set.c), `NAT_FRAME_ADDR` in fe10_carfns1.c `t_ff04`, the macro sites of pak_ghost_compress.c / pak_ghost_save.c and the ghost stream words: give the note image, the ghost stream and the pak handles typed members and byte buffers (records in tools/native/heap_types.spec) and pass pointers.',
        'boot_online.c is in the function-pointer lane (its draw callback); its pak and byte-buffer address words are converted there.',
        'rumble_thread_main.c and pak_system_init.c: the early pass found Controller Pak sessions never leaving state 2 with rumble_thread_main blocked in a single-threaded osRecvMesg: every wait of the rumble, pak and SI path waits on the typed platform queue the matching sender uses.'],
    'resources': [
        'boot_res.c (`put_res_boot(…, u32 at)` writes a resource by N64 address; `load_sections`, `boot_res_power_on`, `boot_res_load_code(u32 rom, u32 dst)` fill the memory image that `nat_boot_import` reads; `boot_res_pi_read_n64` / `boot_res_load_by_rom_n64` take a host destination under an N64-named wrapper): loader output goes straight into the native heap / typed records (game/native/loaders), nothing is written into an image that is imported afterwards; the start-image loader that the snapshot path of the bridge used is removed with it.',
        'nat_res_fill.c (`nat_res_fill`, `nat_res_write`: a resource written into a block that is still addressed by its N64 word, `nat_res_log_addr`), res_slot_fixup.c (`res_word`, `res_word_add`: words of the slot header by address), res_chunks_init.c, race_load.c (the ghost header and list tables, `heap_alloc_at`), road_data_load.c / track_blob.h (`section_points_set(…, u32 points)`, `track_blob_set_word`), track/road_tables_init.c, native/nat_road_table.h: the road tables, point lists and the loader-owned chunk-table words get typed members and records in tools/native/heap_types.spec (RoadGraph branch table, route points, section points, chunk-table entries) so that the three registry wrappers that remain in rom_calls.h (`road_graph_link_build`, `track_bounds_compute`, `track_point_list_advance`) are called directly with typed arguments; their definitions (physics/road_graph_link_build.c, track/track_bounds_compute.c, track/track_point_list_advance.c) are in the same family and this lane edits their parameter lines.'],
    'music302': [
        'Every scripted session with input died at field 302: music_start.c called `pp_sndSeqPlayEx(u16, u16, u32 context, u32 option)` with an N64 address word where the definition takes host pointers (`const u8 *stream`, `const SequenceOptions *options`). rest5 changed this chain; re-read music_start.c, sndSeqPlayEx.c, seqPlaySong.c and seqStartPlay.c against each other and the ROM (tools/dc) and make every caller of sndSeqPlayEx / seqPlaySong / seqStartPlay pass the typed stream and options.',
        'hw_sample_cache_resolve.c: `piece_ram[4]`, `piece_src[4]`, `piece_len[4]` are indexed by a count >= 4 (request a1=0x6C8, a2=0x78, tag=0x100, left=0x40) and smash the stack (SIGABRT in the audio thread): size the arrays to the true maximum piece count of the ROM function or bound the loop exactly as the ROM does (read the ROM disassembly with tools/dc, no unproven guard: a guard made the early pass hang after field 302).',
        'osPiStartDma overrun: hw_codebook_fetch.c appends PI requests whose source is the SampleSource word 0x100 (the sample-directory word) and dma_list_next.c passes it to osPiStartDma, which wants the cartridge range 0x000100..0x000200 that the resources folder does not ship (a ROM-read fallback is barred): the source of a sample PI request is a typed (bank, offset) that the typed sample loader (game/native/loaders/nl_samplebank.h) resolves, not a cartridge address word; the PI request carries it as such.',
        'Audio start-up faults on recorded cases: hw_codebook_cache_init, hw_voices_alloc, hw_init_common, hw_dma_init (signal 11), synthInit (assertion snd_engine.voice_count in 1..MX_COUNT, voiceInit.c:38), tree_insert (comparator is not snd_priority_cmp), hwIRQEnterCritical / hwIRQLeaveCritical (the critical section returns a stale word; os_shim recv with OS_MESG_BLOCK returned -1): each is listed in `early_test_fixes` with its evidence; find the cause by reading the code against the ROM.',
        'The pool, list and heap-word members of the sound engine that are still u32 address words (`snd_sources.table`, `snd_voices.table`, `events.pool`, `voice_req.pool`, `snd_priority_tree.nodes`, the list head / tail words of voice_req_free_list): see `member_families` (this lane owns the family `sound`).'],
    'image': [
        'Memory-image readers that remain: `mxr_ptr` of audio/musyx/musyx_native.h (`nat_residue(n64, 0x100)`: the sample bytes read through the residue image; the mixer reads them through a typed sample bank), the display-list reader (rdl_*.c, dl_bytes.h, tex_dl_set_image.c, tex_tlut_load.c) which reads GBI commands from a native command array and display-list command words (`GfxCmd`) by address, audio_out.c `sample_host_bytes` (`nat_map_host(0x80000000 | phys)`), and the Mac bridge (gcb.c, Swift files in `extra_files`): gcb_hle_build takes the array, the pad_read stage and nat_audio_set_sink stay; the residue image (`nat_residue`, gc_rdram) has no reader left after this lane, which is what lets the integrator delete it.',
        'The heap-word and display-list-word members (Blit.image, texture word of a tile, `nat_scene_cursor` words of native/nat_render_glue.h) are typed pointers or GfxCmd cursors, see `member_families`.'],
    'crash': [
        'First-race crash: race.txt died in the first racing frame in scene_mtx_instance (render/scene_mtx_instance.c) with a float-to-integer fault. The matrix of a path-animated level object (scene node 36878, bank 36 record 14, flags 0x20) reads `0.866025 -0 nan -2.8e-45 1 -0 -0.5 -0 0.866025` where `0.866 0 0.5 0 1 0 -0.5 0 0.866` belongs: the diagonal and two cosine terms are right, the rest is a NaN, a denormal and signed zeros. Find the writer of that AnimObj matrix and fix the cause, not the reader. Writers: anim_object_start (camera/), anim_path_reset (objects/), quat_to_mat3 (math/), anim_scene_key, venue_placements_spawn, fe10_attract. The pool bytes are read through the Target and AnimObj views (tools/native/heap_types.spec: struct AnimObj, struct Target; the dormant views of rest2 are the first suspect, then the key words `key_word` / `key_word_set` of venue_placements_spawn.c and `venue_scene_key` of venue_native.h). Evidence by code reading: the spec offsets against the ROM disassembly of the writers (tools/dc), then the fix in the spec or the writer. The early pass never reached the first racing frame (field-302 abort), so the reproduction is race.txt after the music302 lane; scene_mtx_instance 0x8009D45C also fails 303 of 869 perturbed cases with idx 0x32 (native index out of range) in `early_test_fixes`.',
        'The same unsafe `LevelObject *` cast that lane L08 of rest5 found remains in game/battle/battle_adapters.c lines 57-58 and game/battle/src/battle_main2.c line 37: a pointer to another pool object is read as a LevelObject (the pool element size differs); read both against the spec structs and the ROM and give them the typed pointer of the object they hold.']}

GENERIC = {
    'fe': 'The frontend ports that live in game/boot (boot_frontend.c, boot_menu.c, boot_mode.c, boot_players.c) are in the spine lane; the screens of game/frontend call them directly after that lane. Retyping `Blit.anim_func`, `CarSlot.cb` and the sprite callback of ui_frame_draw.c is the function-pointer lane\'s: a frontend file that only calls a ported function directly needs nothing from it.',
}


# ------------------------------------------------------------------------------------------------------------------ member families
# u32 address-word members of shared records that a later round types (the Left list of the rest5 integration): every file that names the member
FAMILIES = [
    ('sound', r'\b(snd_sources|snd_voices|voice_req|voice_req_free_list|snd_priority_tree|event_list)\b|\bevents\.pool', 'music302',
     'snd_sources.table, snd_voices.table, events.pool, voice_req.pool, snd_priority_tree.nodes, the head / tail / link words of the event and voice request lists (u32 address words of pool and list members) become typed pointers (heap_types.spec `ptr TARGET`)'),
    ('rank_ids', r'\brank_ids\b', None,
     'rank_ids[].id (a u32 that holds the address of a player record, `race_stats_commit_mode2.c` stores `nat_map_n64(record->handle_48)`) becomes a typed pointer to the record (or the record index when the ROM compares indices)'),
    ('blit', r'\b(anim_func|blit_anim_run)\b', 'fnptr',
     'Blit.anim_func, Blit.info (procedural draw function), Blit.name and Blit.image (the name word and the image word of a blit): function pointers and typed pointers'),
]


def member_families(meas, lane_of, ids_by_key):
    out = []
    for name, rx, owner_key, members in FAMILIES:
        pat = re.compile(rx)
        fl = sorted(p for p, d in meas.items() if d['class'] != 'test' and not INTEG.match(p) and not p.startswith(('game/native/types.h', 'game/native/native_layout'))
                    and p != 'game/runtime/records.h' and pat.search(d['blank']))
        by_lane = collections.Counter(lane_of.get(p) for p in fl if lane_of.get(p))
        owner = ids_by_key.get(owner_key) if owner_key else None
        if owner is None and by_lane:
            owner = by_lane.most_common(1)[0][0]
        hands = collections.defaultdict(list)
        for p in fl:
            if lane_of.get(p) and lane_of.get(p) != owner:
                hands[lane_of[p]].append(p)
        out.append({'family': name, 'members': members, 'owner_lane': owner, 'files': [{'file': p, 'lane': lane_of.get(p)} for p in fl],
                    'files_in_owner_lane': sum(1 for p in fl if lane_of.get(p) == owner), 'hands_off': dict(hands),
                    'files_outside_any_lane': [p for p in fl if not lane_of.get(p)]})
    return out



def attach_tasks(out_lanes, rows, contract, lane_of, glue_only, typed_unc, rom, early_files, early_rows, recheck, users, fams):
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
        for f in fams:
            if f['owner_lane'] == l['id']:
                oth = {q: [x for x in v] for q, v in f['hands_off'].items()}
                l['tasks'].append('Member family `%s` (this lane owns it): %s. Files of the family (`member_families`): %d in this lane%s; edit the member lines of every one of them in this lane, also those of other lanes (%s), then regenerate with tools/native/gen_native.py.%s' % (
                    f['family'], f['members'], f['files_in_owner_lane'], '' if not oth else ', %d in other lanes' % sum(len(v) for v in oth.values()),
                    '; '.join('%s: %s' % (q, ', '.join(x.replace('game/', '') for x in v)) for q, v in sorted(oth.items())) or 'none',
                    (' %d files of the family belong to no lane (no other work in them): this lane edits them: %s.' % (len(f['files_outside_any_lane']), ', '.join(x.replace('game/', '') for x in f['files_outside_any_lane']))) if f['files_outside_any_lane'] else ''))
            elif f['family'] and l['id'] in f['hands_off']:
                l['tasks'].append('Member family `%s` is owned by lane %s: leave the lines of these files that name its members (%s) to that lane; every other line of the files is this lane\'s.' % (
                    f['family'], f['owner_lane'], ', '.join(x.replace('game/', '') for x in f['hands_off'][l['id']])))
        base_key = l.get('dedicated') or l['key']
        if l.get('dedicated') and l['key'] != l['dedicated'] and l['kind'] == 'dedicated':
            l['tasks'].append('This lane is one part of the dedicated job `%s` (see its title): of the items below do those whose files are in `files` of this lane; the other part has the rest and no file is in both.' % l['dedicated'])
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
    'Early-test failures (tools/native/early_test.json, branch native/early-test, pass on fb8e0cac = native/rest2): a lane that owns a failing file fixes the cause in code (`early_test_fixes`); the failures that the harness itself caused (callee-log replay, link, no-source) were the harness work of rest5 and are re-triaged by the Test phase (`early_test.recheck_after_harness`).',
    'Address words of the shared model: a callee that takes or returns an N64 address gets a typed interface in the lane that owns it and all its callers change in the same lane; a callee whose callers cannot all stay in one lane is a contract callee (`iface.contracts`): the owner lane defines the typed function under the same exported name, every other lane calls it.',
    'Member families (`member_families`): a u32 address-word member of a shared record that becomes a typed pointer or function pointer breaks every file that reads it as a word. The owner lane of the family changes the member in tools/native/heap_types.spec, regenerates (tools/native/gen_native.py) and edits the member lines of EVERY file of the family, also files that belong to another lane; the lane that owns such a file does not touch those lines (`hands_off`), so the two merge cleanly line by line.',
    'No test during the code phase, including regcheck-style program runs: a lane checks that its files compile (-fsyntax-only for files that include native/types.h) and that `make -C game/runtime lib`, `make -C game lib` and `tools/playable/run --build-only` still build (-j2, build dir /tmp/<lane branch>, removed afterwards). A function that has a diffcheck row keeps its recorded-call entry (thunk or symbol) until the Test phase has run.',
    'Interface changes touch the callee_interfaces.tsv rows (tools/native/callee_interfaces.tsv) and the converted.tsv / design_decisions.tsv row of the function in the same commit.',
]


def harness_tasks(recheck):
    return [
        'The harness of rest5 (callees run for real through trampolines, link needs from the undefined symbols, reference tree with the recorder, stray-write rule, -t semantics; tools/native/README.md "Callees: the real callees") and the infrastructure of native/early-gates 5780a71f (mem_ops_stub.c, run.c --native-image, gram.py base_tools, res_test heap) and native/early-dc-4 488795a4 (physics_host.c in the runner link) are in the tree. Nothing of it has run: the code phase only builds. Check every part against the tree as the rest6 lanes leave it, by reading and by compiling only: `python3 -m py_compile tools/native/dc.py tools/native/record_calls.py tools/native/integrate/*.py tools/refactor/gram.py`, `cc -fsyntax-only` of harness/dc_main.c, state_native.c, state_identity.c with the include paths dc.py uses, `tools/native/diffcheck --help`, `BUILD_ONLY=1 sh tools/native/core_tests.sh` (8 programs, compiler and linker output shown on failure).',
        'core_tests.sh: the `gc_mem_ops` link is handled by tools/native/mem_ops_stub.c and stderr is shown (cc_q); both are in the tree. Remaining: heap_test and platform_test build only (running them is the Test phase).',
        'Callee symbol resolution, static: write tools/native/callee_symbols_check.py that takes every callee address of tools/native/callgraph_dynamic.tsv, maps it to its C symbol with the SAME mapping dc.py uses (callee_interfaces.tsv, levels.tsv, manifest.tsv, `ROM: 0xADDR` headers, nat_ / pp_ forms: factor the mapping out of dc.py into one function both use) and checks with `nm` of the production library (make -C game/runtime lib) that the symbol exists and is defined once; it prints the callees of a recorded function that resolve to nothing, to a registry thunk only, or to two definitions. The lanes of this round rename and retype callees; this check is what tells the Test phase which recorded calls the trampolines cannot answer, before any case runs. Run it at the end of the round (build-only check).',
        'Entry of the function under test: dc.py reaches it through its registry thunk (`pp_thunk_*` / `pp_info_*`, PPArg arguments) and names the thunk symbols in several places (dc.py lines 100, 179, 207-234, 310-387, 601-603, 898-911). Keep that until the Test phase has run (the integrator deletes the thunks after it), but isolate it behind one function of dc.py (`entry_symbol(target)`) and write down in tools/native/README.md what the harness needs once the thunks are gone: the C symbol of the function plus its signature from tools/coverage/data/functions.csv / callee_interfaces.tsv, so that the removal is one change.',
        'NoSource and hand-port callees (pak_dirty_next 0x800A1C6C, pak_dirty_mark 0x800A1DD4 and the callees of the rest5 hand tables, which rest6 lanes may convert): the glue unit includes the file that holds their `static const PPPortInfo` entry; when a lane converts such a callee the entry goes, so make dc.py resolve it by C symbol first and by the entry second.',
        'After the Test phase runs the harness, the recheck lists (`early_recheck` of this lane: %d functions with a callee sequence that differs, %d with no replayed callee, %d link failures, %d no-source callees, %d with no recorded calls) are re-triaged: a function whose diff persists with real callees goes to the lane that owns its file; a function with no recorded calls over the 22 sessions gets calls recorded by a session that reaches it (the scripts in tools/playable/scripts) or stays not-run with the reason written in converted.tsv. Write this procedure into tools/native/README.md (it is the Test phase\'s checklist) now.' % (
            len(recheck.get('callseq', [])), len(recheck.get('callee-replay', [])), len(recheck.get('link', [])), len(recheck.get('nosource', [])), len(recheck.get('nocases', []))),
    ]


GATE_TASKS = [
    'Build-only mode for the suites. game/run_all.sh runs 19 suites that build and run test programs; the code phase may only build. Add `--build-only` to game/run_all.sh (environment BUILD_ONLY=1 passed to every suite) and to each suite script (<subsystem>/test.sh, tests/oracle*/test.sh, tests/prodcheck): compile and link every test program, run none. The early pass of fb8e0cac found 15 of the 19 suites failing to build or link; rest5 changed the tree since (regcheck now has 0 errors, regcheck_boot_stub.c is gone): build each suite with `--build-only` and fix what still fails, using the early-pass list as the evidence of what to look for: audio test_mixer.c (gc_mixer_render_sfd undeclared, :301 too many arguments), battle/src/battle_rules.c (pp_rt.h not found), boot (255 undefined symbols: RemoveBlit, abort_flag, unk_801613E8, version_format, viewport_fullscreen_set, views, voice_manager_shutdown ...), crash oracle_crash.c:40,42 (int-to-pointer conversions), frontend fe10 oracle link (_view_fog_set, _viewport_fullscreen_set), physics oracle_physai.c (typedef Target redefinition, phys_phase_a..e, ai_steer_target undeclared), race test_race.c:283 (race_record_init) and rftest/oracle_rf.c, render tools/render/rdl_frame_oracle.c (mipsi.h not found), unlocks/test/unlocks.h:14 (../core/core.h), tests/prodcheck (no -lz), tests/oracle_loop / oracle_ui / oracle_world (no rule for rt/pp_fallback_rom.o: the runtime has pp_fallback_stub.c), oracle_vehicle (runtime/mipsi.h), oracle_musyx (rt/oracle_w2.c:47 mipsi.h), ai and hud (no test.sh), track (/tmp/m64ctl). A test program that needs the removed emulated kernel links game/core/os_shim.c, the reference kernel.',
    'Tools that call the removed gcb bridge API (the functions gcb_step, gcb_load_snapshot, gcb_standalone_start / _venue / _run, gcb_ru8 / ru16 / ru32 / wf32, gcb_framesync_*, gcb_live_*, gcb_audio_drive / _faults, gcb_xtrack_apply / _guard, gcb_test_main_thread_msg are in no header or definition of Rush2049-Mac/Sources/GameCoreBridge any more): game/physics/test/tools/wall_dumps.c, tools/audio/app/appaudio.c, tools/gate/crash_compare.c, crash_drive.c, main_thread_oracle.c, standalone_app.c, standalone_drive.c, walls_rom.c, tools/xtrack/drive_cmp.c, proto_drive.c: each is rewritten onto the current bridge (gcb_boot_start / gcb_boot_tick, gcb_hle_build and the typed accessors of gcb.h) or deleted together with its shell driver (crash_compare.sh, standalone_app.sh, main_thread_oracle.sh, the xtrack drivers) when it measures something the native state makes meaningless (a snapshot load of an emulated RDRAM image); the decision per file is written in the commit message. The oracle programs that link os_shim.c or call the removed kernel entries by address (game/boot/test/oracle_boot.c, mutate_boot.py, tools/standalone/equiv.sh, tools/audio/boot/bootaudio.c: gc_audio_sp_task_start takes an OSScTask *, shim_oracle.c, platform_test) build against the typed platform or the reference kernel.',
    'Stray files: the 12 BSD sed backups that an earlier round committed (game/audio/musyx/*.c-E, 11 files, and tools/native/core_tests.sh-E) are deleted by the rest6 plan commit; keep `git ls-files | grep -- -E$` empty (a sed -i call on macOS needs `-i \'\'`).',
    'tools/refactor/gram.py: the message "no NATIVE-IMAGE line: the head runner was built without game/native" is printed when the head runner dies at field 302 and wrote no hash line; make gram.py report the runner exit status and the last STATE line instead (gram.py already prints the last STATE line at line 329: check that the exit status is printed too).',
    'tools/native/converted.tsv and design_decisions.tsv: write the design_decisions rows of the interfaces rest4, rest5 and rest6 changed (heap and scene-node hub callees, the queue / thread handles of nat_platform.h, osAiSetNextBuffer host pointer, taskrec as OSScTask, the function-pointer member kind); converted.tsv itself is regenerated by the Test phase (a diffcheck run), not by hand.',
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
    lanes.append({'key': 'harness', 'dedicated': 'harness', 'title': 'diffcheck harness: the rest5 harness (callees run for real through trampolines, link needs from the undefined symbols, reference tree) and the native/early-gates + native/early-dc-4 infrastructure checked by reading and compiling against the tree the lanes leave, the static callee-symbol check, core_tests.sh builds, the Test phase checklist', 'files': [], 'kind': 'infrastructure'})
    lanes.append({'key': 'gates', 'dedicated': 'gates', 'title': 'gates: build-only mode for the 19 run_all suites and their build / link failures, the tools that call the removed gcb bridge API, oracle program wiring, design_decisions rows', 'files': [], 'kind': 'infrastructure'})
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
    fams = member_families(meas, lane_of, ids_by_key)
    attach_tasks(out_lanes, rows, contract, lane_of, glue_only, typed_unc, rom_all, early_by_file, early_rows, recheck, users, fams)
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
    def _disp(r):
        if r['name'] in R.NODEF_CLASS:
            return 'c-operator'
        return 'native-platform' if r['subsystem'] == 'libultra' else 'tail-inside-parent'
    noc_rows = [dict(r, disposition=_disp(r)) for r in strict]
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
                'no_c_definition': {'count': len(still_none),
                                    'definition': 'a ROM / overlay function that game code still reaches (a rom_calls.h macro, a literal pp_call address, a computed target, a target observed in the 22 sessions, a registry entry) and that has NO C definition anywhere in game/ (no function of that name, its pp_ / nat_ form or the alias of a `ROM: 0xADDR name (= alias)` comment, and no file that names its address): `reached_unserved_addresses.no_c_anywhere`',
                                    'functions': still_none,
                                    'inventory_without_named_c': {
                                        'count': no_c_total, 'by_disposition': dict(collections.Counter(r['disposition'] for r in noc_rows)),
                                        'definition': 'live ROM / overlay functions of tools/coverage/data/functions.csv that no PPPortInfo registration serves and that no function named like them defines anywhere in game/ (the wider count, whether or not anything reaches them)',
                                        'reached_by_game_code': sum(1 for r in noc_rows if int(r['address'], 16) in rom_all['reached']),
                                        'functions': noc_rows},
                                    'stub_prints_in_compiled_code': stubs,
                                    'needs_new_c': 0,
                                    'why_no_lane': ('No function that game code reaches lacks C (count 0), so the split rule of at most 10 functions per lane has nothing to split. Of the %d live ROM functions with no function of their name, none is reached by any call, address, registry entry or observed session edge. 4 are libgcc routines (__floatundisf, __udivdi3, __ashldi3, __muldi3): the C operator is the native form (design_decisions.tsv rows). %d are libultra internals that the native platform replaces as a whole (design_decisions.tsv rows with decision `platform`, owner decision: hardware-only libultra pieces become platform equivalents): thread queues and dispatch (nat_platform.c), TLB, CP0 and interrupt-mask registers (nat_hw.c osSetIntMask, no CPU registers), the PI / SP / DP / AI / SI device routines (nat_hw.c, nat_platform.c, boot_os.c: DMA served at once, no device registers), the VI contexts (nat_hw.c); rest5 deleted their typed C of game/libultra on KThread / KCpu / NatHwReg because nothing called it, and no second implementation of a ROM routine is kept. 1 (highscore_entry_anim 0x80104A58) is the tail of highscore_name_entry_draw (0x80104704) whose instructions are inside that function in fe10_ptend.c. The wheel special-surface block of entity_update (0x800C6AA0, a loud STUB in the host mirror tools/track/mirror/track_collision.c) is written in C in game/physics/pa_wheel_force.c; the Test phase verifies it against 0x800C6F20..0x800C7018. The functions whose only C is registry glue (`only_c_in_removed_glue`, %d) and the reached addresses whose C has another name (`reached_unserved_addresses.renamed`, %d) are not missing: they are tasks of the lane of their file (`glue_functions`).' % (
                                        no_c_total, sum(1 for r in noc_rows if r['disposition'] == 'native-platform'), len(glue_only), len(unserved_nodef) - len(still_none)))},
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
        'member_families': fams,
        'early_test': {'present': early['present'], 'source': 'tools/native/early_test.json and early_test.md on branch native/early-test, commit 193b7063 (pass on fb8e0cac = native/rest2; the lanes of rest5 changed the code since: the rows name functions, the lanes re-read them against the ROM)',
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
        'left_items': left_items(exceptions, out_lanes, early, no_c_total),
    }
    json.dump(plan, open(OUT, 'w'), indent=1)
    if '--doc' in sys.argv:
        doc_section(plan, audit_text)
    print(audit_text)
    print('rom: served %d reached %d live %d; no C definition %d (inventory without named C %d: %s); reached-unserved %d (C by name %d, under another name %d, none %d); typed C unconnected %d; only C in removed glue %d; stub prints %d' % (
        len(rom_all['served']), len(rom_all['reached']), rom_all['live'], len(still_none), no_c_total, ', '.join(r['name'] for r in noc_rows),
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
    head = '## Rest round 6, plan (branch `native/rest6-plan`'
    if head in text:
        return
    L = []
    w = L.append
    w('')
    w(head + ', from `native/rest5` daae55d8; code only, nothing run)')
    w('')
    w('`python3 tools/native/rest6_plan.py --doc` (from `rest5_plan.py`, `rest4_plan.py`, `rest3_plan.py`; writes `tools/native/rest6_plan.json`) measured the tree exactly as `native/rest5` leaves it. The generated files and `heap_types.spec` are unchanged by it.')
    w('')
    w('**Audit** (`end_state_audit.py`):')
    w('')
    w('```')
    w(audit_text.split('\n\n')[0])
    w('```')
    w('')
    nonint = [f for f in plan['hits']['by_file'] if f['class'] != 'test']
    lane_by_file = {q['file']: l['id'] for l in plan['lanes'] for q in l['files']}
    w('Outside the test class: addr %d, cpu %d, dispatch %d, image %d in %d files (`hits.by_file` has each by file and function). Files that lanes own (function addr/dispatch/image):' % (
        sum(f['addr'] for f in nonint), sum(f['cpu'] for f in nonint), sum(f['dispatch'] for f in nonint), sum(f['image'] for f in nonint), len(nonint)))
    w('')
    for f in nonint:
        if lane_by_file.get(f['file']) is None:
            continue
        fn = ['%s %s' % (x['function'], '/'.join(str(x.get(k, 0)) for k in ('addr', 'dispatch', 'image'))) for x in f['functions']]
        w('- `%s` (%s): %s' % (f['file'], lane_by_file.get(f['file']), '; '.join(fn[:14]) + (' ...' if len(fn) > 14 else '')))
    w('')
    integ = [f for f in nonint if lane_by_file.get(f['file']) is None]
    w('The other %d files (addr %d, dispatch %d, image %d) are the address view, the registry and the thunk machinery themselves and belong to the integrator, which deletes them after the lanes and the Test phase: %s.' % (
        len(integ), sum(f['addr'] for f in integ), sum(f['dispatch'] for f in integ), sum(f['image'] for f in integ), ', '.join('`%s`' % f['file'].replace('game/', '') for f in integ if not f['file'].startswith('game/runtime/shims/gen/')) + ', `runtime/shims/gen/*.c` (%d files)' % sum(1 for f in integ if f['file'].startswith('game/runtime/shims/gen/'))))
    w('')
    r = plan['rom']
    nc = r['no_c_definition']
    inv = nc['inventory_without_named_c']
    ru = r['reached_unserved_addresses']
    w('**ROM / overlay functions with no C definition anywhere in game/** (`rom.no_c_definition`): %d that game code reaches. The wider inventory of live functions with no function of their name has %d entries (%s), %d of them reached by anything; none needs C: %s' % (
        nc['count'], inv['count'], ', '.join('%s %d' % kv for kv in sorted(inv['by_disposition'].items())), inv['reached_by_game_code'], nc['why_no_lane']))
    w('')
    w('Of the %d addresses that game code reaches and no registration serves, %d have a function of the ROM name, %d have their C under another name (boot spine, VI manager, SI / timer routines), %d have none. %d functions have only registry glue as C (`rom.only_c_in_removed_glue`): the lane of their file writes the end-state definition under the ROM name (`lanes[].glue_functions`).' % (
        ru['count'], ru['c_by_name'], ru['c_under_other_name'], ru['no_c_anywhere'], len(r['only_c_in_removed_glue']['functions'])))
    w('')
    ic = plan['iface']['callees']
    av = plan['address_view_users']
    bf = av['by_function']
    w('**Callees with an N64-address interface** (`iface`): %d callees outside the address view (%d are contracts), %d primitives inside it. **Address words in real code** (`address_view_users`): %d uses in %d files outside a registry thunk (`nat_map_n64` %d, `nat_map_host` %d, `nat_obj_at` %d, `nat_ptr*` %d); %d more inside the registry thunks of %d files. **Registry call sites**: %d macros defined, %d sites, %d literal sites, %d callees.' % (
        len(ic), sum(1 for c in ic if c['contract']), len(plan['iface']['address_view_primitives']), av['uses'], av['files'], bf.get('nat_map_n64', 0), bf.get('nat_map_host', 0),
        bf.get('nat_obj_at', 0), sum(v for k, v in bf.items() if k.startswith('nat_ptr')), av['uses_inside_registry_thunks'], av['thunk_files']['count'],
        plan['registry']['macros_defined'], plan['registry']['macro_sites'], plan['registry']['literal_sites'], plan['registry']['callees']))
    w('')
    w('**Member families** (`member_families`: u32 address-word members that become typed pointers or function pointers, edited by one lane across files): %s.' % '; '.join(
        '%s (owner %s, %d files)' % (f['family'], f['owner_lane'], len(f['files'])) for f in plan['member_families']))
    w('')
    e = plan['early_test']
    w('**Early test pass** (`tools/native/early_test.json`, branch `native/early-test`, pass on `fb8e0cac`): failing functions mapped to files by ROM address: %s. Files of the categories fault, value, overrun, music and perturbed (%d fix rows) are lane files and each lane lists its rows (`lanes[].early_test_fixes`); the callee-replay, link, no-source and call-sequence failures were the harness work of rest5 and are the Test phase\'s to re-triage (`early_test.recheck_after_harness`).' % (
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
    w('The integrator (not a lane) runs last: it deletes the address view, the registry, the thunks and `core/os_shim.c` after the Test phase (`integrator.job`; `integrator.files` has its files with their hits: addr %d, dispatch %d, image %d).' % (t['addr'], t['dispatch'], t['image']))
    open(path, 'a').write('\n'.join(L) + '\n')


def left_items(exceptions, lanes, early, n_inventory):
    items = [
        {'item': 'the final address-view and registry removal runs only in the integrator, not as a lane (owner rule): core/core.c, core.h and pi_map.c (the emulated RDRAM, gc_mem_ops, the cartridge map), pp_rt.h pp_ld_* / pp_st_*, state.h and records.h address macros, native_ser.c / nat.h (the composer of the N64 image that diffcheck and G-ram read), runtime/shims/shims.c, pp_registry.c, pp_fallback_stub.c, shims/pp_shim_fallback.c, rom_calls.h, and every pp_thunk_* / pp_info_* (the entry points the diffcheck harness links by symbol)',
         'plan': 'integrator after the lanes AND after the Test phase (the thunks are the harness entry points); the lanes remove every user first (`address_view_users`, `registry`)'},
        {'item': 'a callee or member whose users cannot all stay in one lane under the 25-file limit keeps users in other lanes',
         'plan': 'callee: `iface.contracts` (owner lane defines the typed function, the others call it). Member: `member_families` (the owner lane edits the member lines of every file of the family, the other lane leaves them: `hands_off`)'},
        {'item': 'no function that game code reaches lacks a C definition (rom.no_c_definition.count 0); the %d inventory entries without a function of their name are libgcc operators, libultra internals replaced by the native platform and one tail inside its parent' % n_inventory,
         'plan': 'recorded in `rom.no_c_definition.why_no_lane`; the Test phase verifies the wheel special-surface block of pa_wheel_force.c against the ROM'},
        {'item': 'early-test failures that the harness caused (callee replay, link, no-source, no recorded calls) cannot be decided before the harness runs',
         'plan': 'harness lane keeps the harness buildable and writes the Test phase checklist; `early_test.recheck_after_harness` lists the functions to re-triage, each goes to the lane that owns its file when its diff persists'},
        {'item': 'early-test fixes that need a run (about 170 failing functions listed per lane in `early_test_fixes`) and core_tests.sh heap_test / platform_test, which only build in the code phase',
         'plan': 'Test phase: the lanes fix by reading; every listed function is re-run there'},
    ]
    if exceptions:
        items.append({'item': 'lanes over a limit: %s' % exceptions, 'plan': 'none'})
    return items


if __name__ == '__main__':
    main()
