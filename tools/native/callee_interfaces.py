#!/usr/bin/env python3
"""tools/native/callee_interfaces.py -- tools/native/callee_interfaces.tsv: one row per callee that takes an address and is not a
registry unit of the schedule (host / runtime functions and ROM-only functions), with what it becomes in the native branch.

    python3 tools/native/callee_interfaces.py        (writes the .tsv, prints the counts per disposition)

Disposition (schedule.py reads the .tsv; native / platform / scalar clear the escape of every caller, dispatch clears it when
every observed target of the caller is convertible, the others keep it):
  native    a native-pointer version exists (libc, a typed accessor of game/native, the native heap / loaders): callers pass `T *`
  platform  libultra / platform layer: the standard typed prototype (OSMesgQueue *, OSThread *, OSPfs *, ...); the object it takes
            is platform state outside the sim-state model (not hashed, not serialized). `where` names the file that has it today
            (game/core/os_shim.c) or says "at the switch" when only the prototype exists (game/native/nat_platform.h)
  scalar    takes no address: the scan counted a scalar expression
  dispatch  a call through a computed target (pp_call_*): judged by the targets the 22 sessions observed
  convert   a game function without a registry entry (hand port, host function of boot/): must become a unit or be converted
            where it is; callers stay blocked until then
  keep      still takes addresses; reason and how callers pass them in the last column

Data below is the single source; counts come from schedule.py.
"""
import collections, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

# ---- host / runtime callees: name -> (disposition, native interface, why)
HOST = {
    'pp_call_i': ('dispatch', 'direct C call of the callee, or a function pointer / enum + table where the target is data',
                  'the callee is the escape, not pp_call: judged by the targets observed for the caller'),
    'pp_call_v': ('dispatch', 'as pp_call_i', 'as pp_call_i'),
    'pp_call_f': ('dispatch', 'as pp_call_i', 'as pp_call_i'),
    'pp_copy': ('native', 'memcpy(dst, src, n) on typed pointers, or struct assignment', 'a copy of N bytes between two typed objects'),
    'pp_copy_block': ('native', 'memcpy / struct assignment', 'as pp_copy'),
    'pp_strcpy_': ('native', 'strcpy on char *', 'libc'),
    'pp_read_buf': ('native', 'loader accessor: nl_* reads the resource into a typed buffer', 'resource read; game/native/loaders'),
    'pp_list_head_clear': ('native', 'list_head_clear(ListHead *)', 'typed list head of the record the caller owns'),
    'pp_list_head_init': ('native', 'list_head_init(ListHead *)', 'as pp_list_head_clear'),
    'pp_list_init': ('native', 'list_init(List *)', 'as pp_list_head_clear'),
    'pp_pool_init': ('native', 'pool_init(Pool *, ...)', 'typed pool record'),
    'pp_mem_free': ('native', 'nat_heap_free(addr, tag) / free', 'game/native/nat_heap.h'),
    'pp_heap_resolve_arg': ('native', 'nat_heap_find(addr) returns Heap *', 'game/native/nat_heap.h'),
    'pp_heap_resolve_arg_compact': ('native', 'nat_heap_find(addr)', 'game/native/nat_heap.h'),
    'pp_heap_or_default': ('native', 'nat_heap_default()', 'game/native/nat_heap.h'),
    'pp_irand': ('native', 'irand() on the game RNG state (g_seed): no address', 'the argument is a scalar'),
    'pp_rand_r': ('native', 'rand_r(unsigned *seed) on the native seed member', 'typed pointer to the seed'),
    'pp_mmio_note': ('platform', 'vanishes: hardware register note, no game state', 'DMA_CACHE_SEG rule: game code never touches MMIO'),
    'pp_guPerspectiveF': ('platform', 'guPerspectiveF(float mf[4][4], ...)', 'libultra gu with a native float matrix'),
    'pp_guOrthoF': ('platform', 'guOrthoF(float mf[4][4], ...)', 'libultra gu with a native float matrix'),
    'pp___write_exponent': ('native', 'static helper of the printf formatter; snprintf on char *', 'host printf'),
    '__builtin_va_start': ('scalar', 'va_start', 'compiler builtin'),
    '__builtin_va_end': ('scalar', 'va_end', 'compiler builtin'),
    'osRecvMesg': ('platform', 'osRecvMesg(OSMesgQueue *, OSMesg *, s32)', 'game/core/os_shim.c'),
    'osSendMesg': ('platform', 'osSendMesg(OSMesgQueue *, OSMesg, s32)', 'game/core/os_shim.c'),
    'pp_interp': ('keep', 'none: runs ROM machine code in the MIPS interpreter', 'no ROM code exists in the end state; the caller must not need it (the interpreter hosts the ROM-only functions that no hand port replaces)'),
    'pp_Hidden': ('keep', 'none', 'a hidden-argument shim of the registry (runtime/): vanishes with the registry at the switch; callers pass the typed argument directly'),
}
HOST_DEFAULT = ('keep', 'none', 'not classified: runtime helper that takes an address; no native counterpart recorded')

# ---- ROM-only callees (no registry unit): address -> (disposition, native interface, why)
LIBULTRA_SHIM = 'host shim in game/runtime/shims/shims.c (HLE)'
ROM = {
    '0x800075E0': ('platform', 'osSendMesg(OSMesgQueue *, OSMesg, s32)', 'game/core/os_shim.c has it with native pointers; queue objects are platform state'),
    '0x80007270': ('platform', 'osRecvMesg(OSMesgQueue *, OSMesg *, s32)', 'game/core/os_shim.c; queue objects are platform state, declared as OSMesgQueue (not a sim-state block)'),
    '0x80006A00': ('platform', 'osCreateMesgQueue(OSMesgQueue *, OSMesg *, s32)', 'game/core/os_shim.c'),
    '0x80004990': ('native', 'snprintf / sprintf on char *', 'libc; the ROM sprintf is a host shim'),
    '0x80007080': ('platform', 'osStartThread(OSThread *)', 'prototype in game/native/nat_platform.h, at the switch (host thread layer)'),
    '0x8000BD90': ('platform', 'osStopThread(OSThread *)', 'prototype in game/native/nat_platform.h; the shim is a no-op'),
    '0x80006F30': ('platform', 'osCreateThread(OSThread *, OSId, void (*)(void *), void *, void *, OSPri)', 'prototype in game/native/nat_platform.h, at the switch'),
    '0x800084E0': ('platform', 'osInvalDCache(void *, s32)', 'game/native/nat_platform.h: no-op on the host (cache op vanishes)'),
    '0x80008460': ('platform', 'osInvalICache(void *, s32)', 'game/native/nat_platform.h: no-op'),
    '0x80007CA0': ('platform', 'osWritebackDCache(void *, s32)', 'game/native/nat_platform.h: no-op'),
    '0x8000D5C0': ('platform', 'osVirtualToPhysical(void *)', 'vanishes: no physical addresses in native code; DMA is the loader'),
    '0x80008630': ('platform', 'osPiStartDma(OSIoMesg *, s32, s32, u32, void *, u32, OSMesgQueue *)', 'vanishes into the loaders: nat_res_load / nl_res_load take the file, not a DMA'),
    '0x80008590': ('native', 'memset(p, 0, n)', 'libc'),
    '0x8000A194': ('platform', 'osMotorInit(OSMesgQueue *, OSPfs *, int)', 'prototype in game/native/nat_platform.h, at the switch (rumble pak)'),
    '0x80009F20': ('platform', '__osMotorAccess(OSPfs *, s32)', 'prototype in game/native/nat_platform.h, at the switch'),
    '0x80009450': ('platform', 'osContInit(OSMesgQueue *, u8 *, OSContStatus *)', 'prototype in game/native/nat_platform.h, at the switch'),
    '0x8000A520': ('platform', 'osPfsFileState(OSPfs *, s32, OSPfsState *)', 'prototype in game/native/nat_platform.h, at the switch (Controller Pak)'),
    '0x8000B240': ('platform', 'osPfsFreeBlocks(OSPfs *, s32 *)', 'prototype in game/native/nat_platform.h, at the switch'),
    '0x8000A700': ('platform', 'osPfsDeleteFile(OSPfs *, u16, u32, u8 *, u8 *)', 'prototype in game/native/nat_platform.h, at the switch'),
    '0x80009C10': ('platform', 'osPfsInitPak(OSMesgQueue *, OSPfs *, int)', 'prototype in game/native/nat_platform.h, at the switch'),
    '0x8000AEC4': ('platform', 'osPfsReadWriteFile(OSPfs *, s32, u8, int, int, u8 *)', 'prototype in game/native/nat_platform.h, at the switch'),
    '0x80097798': ('native', 'nat_res_load(heap, id, file, size, flags, mirror, &err)', 'boot host function res_request; the native loaders replace it (game/native/nat_res.h)'),
    '0x800026C0': ('native', 'the native inflate of game/native/loaders', 'boot host function inflate_decompress'),
    '0x80002660': ('native', 'the native lzss of game/native/loaders', 'boot host function lzss_decompress'),
    '0x8000697C': ('native', 'the native inflate of game/native/loaders (nl_save: ghost data)', 'boot host function inflate_ram'),
    '0x800E2F00': ('native', 'engine(Car *)', 'converted, native signature (engine: game/physics/pa_input_smooth.c); diffcheck + mutation V3 (round 1, U3-handports)'),
    '0x800E31D4': ('native', 'autoshift(Car *)', 'converted, native signature (autoshift: game/physics/pa_pre_sub.c); diffcheck + mutation V3 (round 1, U3-handports)'),
    '0x800CF290': ('native', 'car_orientation_renormalize(Car *)', 'converted, native signature (car_orientation_renormalize: game/physics/pa_flag_reset.c); diffcheck + mutation V3 (round 1, U3-handports)'),
    '0x800D138C': ('native', 'crash_wreck_timer(s32 index)', 'converted, native signature (crash_wreck_timer: game/crash/crash_wreck.c); diffcheck + mutation V3 (round 1, U3-handports)'),
    '0x80096130': ('native', 'res_slot_release(s32 slot)', 'converted, native signature (res_slot_release: game/race/res_slot_release.c); diffcheck + mutation V3 (round 1, U3-handports)'),
    '0x800CF604': ('native', 'race_car_tracked(s32 slot)', 'converted, native signature (race_car_tracked: game/race/race_car_tracked.c); diffcheck + mutation V3 (round 1, U3-handports)'),
    '0x800D4D84': ('native', 'race_car_snapshot(s32 car_index, s32 unused)', 'converted, native signature (race_car_snapshot: game/race/race_car_snapshot.c); diffcheck + mutation V3 (round 1, U3-handports)'),
    '0x800E543C': ('native', 'race_car_reset(s32 action, s32 index)', 'converted, native signature (race_car_reset: game/race/race_car_reset.c); diffcheck + mutation V3 (round 1, U3-handports)'),
    '0x800AD4C8': ('native', 'trk_edge_near(const f32 *e, const f32 *p, f32 *out, f32 tol)', 'converted, native signature (trk_edge_near: game/race/trk_edge_near.c); diffcheck + mutation V3 (round 1, U3-handports)'),
    '0x80001B44': ('convert', 'viewport_setup(Viewport *, ...)', 'host function of boot/boot_adapters.c: no registry entry, takes the viewport record'),
}
CONVERT_WHY = {
    '0x800B4360': 'sprintf wrapper of the text renderer (render/render_adapters.c, frontend/fe_ext.c)',
    '0x800BE9E8': 'text printf (render/render_adapters.c)',
    '0x800A6244': 'title_pos_calc: hand port in boot/boot_menu.c',
    '0x800A2378': 'pak_note_flush_locked: hand port (frontend/fe10_ptpak.c, save/)',
    '0x8008EA10': 'crash_effect_spawn: hand port crash/crash10_adapters.c',
    '0x80104704': 'highscore_name_entry_draw: hand port (frontend/fe10_ptend.c)',
    '0x8038CA24': 'battle_player_reset: battle/battle_adapters.c',
    '0x8009EBC0': 'trk_scenery_cull: render/render_adapters.c',
    '0x8038A408': 'battle_scorch_place: battle/battle_adapters.c',
    '0x8038C910': 'battle_hud_attach: battle/battle_adapters.c',
    '0x800DFBA0': 'rf_car_surface_layers: race/raceframe_adapters.c',
    '0x800B9F60': 'race_road_next: runtime/hand_adapters.c',
    '0x800D3430': 'race_branch_remap: race/race_adapters.c',
    '0x8039156C': 'battle overlay function (battle/src)',
    '0x800E4B58': 'ai_drive: physics/physai_adapters.c',
    '0x8038D3A4': 'battle_apply_damage: battle/battle_adapters.c',
    '0x800CF06C': 'road: physics/physai_adapters.c',
    '0x800A1DD4': 'pak_dirty_mark: modes/pak.c',
    '0x800C7EC8': 'pak_ghost_entry_add: save/pak_note_scan.c',
    '0x800C7818': 'pak_note_check_repair: frontend/fe10_ptu.c / ptpak',
    '0x800A1F18': 'pak_note_flush: save/pak_port_flush.c',
    '0x800CC040': 'pak_ghost_save: save/ghost_save_update.c',
}


def classify_host(nm):
    return HOST.get(nm, HOST_DEFAULT)


def rows(C):
    """C = schedule.analyze() context -> list of (callee, kind, name, units, disposition, interface, why)"""
    sys.setrecursionlimit(10000)
    names = {}
    for l in open(os.path.join(HERE, '..', 'refactor', 'data', 'call_wrappers.tsv')):
        if not l.startswith('#'):
            p = l.rstrip('\n').split('\t')
            names[p[0].upper().replace('0X', '0x')] = p[4]
    sites = collections.defaultdict(lambda: collections.defaultdict(set))
    host_re = re.compile(r'^(pp_|gc_|mem|str|os[A-Z]|__)')
    U, uf, local, byname, c_unit = C['U'], C['uf'], C['local'], C['byname'], C['c_unit']
    for a in C['todo']:
        fn = {f for (_fl, f) in uf[a]}
        for kind_, callee, addr in local.get(a, []):
            nm = callee[2:] if callee.startswith('c:') else callee
            internal = nm and (nm in fn or ('pp_' + nm) in fn or (nm.startswith('pp_') and nm[3:] in fn))
            v = c_unit.get(nm) or c_unit.get('pp_' + nm) or byname.get(nm)
            if v is None:
                m = re.match(r'rom:(0x[0-9A-Fa-f]+)', callee)
                v = int(m.group(1), 16) if m else None
            if v is None:
                if host_re.match(nm) or not nm:
                    sites[nm or '<unresolved>']['internal' if internal else 'host'].add(a)
            elif v not in U:
                sites['0x%08X' % v]['rom'].add(a)
    out = []
    for k, d in sorted(sites.items()):
        if 'host' in d:
            disp, itf, why = classify_host(k)
            out.append((k, 'host', k, len(d['host']), disp, itf, why))
        elif 'internal' in d and k in HOST:      # a runtime helper that the unit's own file also defines: listed for completeness
            disp, itf, why = classify_host(k)
            out.append((k, 'host', k, 0, disp, itf, why + ' (also defined in the caller\'s file: a same-file call, not an escape)'))
        if 'rom' in d:
            if k in ROM:
                disp, itf, why = ROM[k]
            else:
                disp, itf, why = 'convert', 'native signature when the function is converted', CONVERT_WHY.get(k, 'ROM function with no registry entry (hand port or host function)')
            out.append((k, 'rom', names.get(k, '?'), len(d['rom']), disp, itf, why))
    return out


def main():
    import schedule
    C = schedule.analyze()
    out = rows(C)
    out.sort(key=lambda r: (-r[3], r[0]))
    with open(os.path.join(HERE, 'callee_interfaces.tsv'), 'w') as f:
        f.write('callee\tkind\tname\tunits_with_site\tdisposition\tnative_interface\twhy\n')
        for r in out:
            f.write('\t'.join(str(x) for x in r) + '\n')
    cnt = collections.Counter((r[1], r[4]) for r in out)
    for k, v in sorted(cnt.items()):
        print('%-5s %-9s %d callees' % (k[0], k[1], v))
    print('%d callees (%d host, %d rom)' % (len(out), sum(1 for r in out if r[1] == 'host'), sum(1 for r in out if r[1] == 'rom')))


if __name__ == '__main__':
    main()
