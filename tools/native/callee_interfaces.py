#!/usr/bin/env python3
"""tools/native/callee_interfaces.py -- tools/native/callee_interfaces.tsv: one row per callee that takes an address and is not a
registry unit of the schedule (host / runtime functions and ROM-only functions), with what it becomes in the native branch.

    python3 tools/native/callee_interfaces.py        (writes the .tsv, prints the counts per disposition)

Disposition (schedule.py reads the .tsv; native / platform / scalar clear the escape of every caller, dispatch clears it when
every static target of the site is convertible, the others keep it):
  native    a native-pointer version exists (libc, a typed accessor of game/native, the native heap / loaders): callers pass `T *`
  platform  libultra / platform layer: the standard typed prototype (OSMesgQueue *, OSThread *, OSPfs *, ...); the object it takes
            is platform state outside the sim-state model (not hashed, not serialized). Implemented in game/native/nat_platform.c
            (prototypes and objects in nat_platform.h); a call that vanishes in the end state (cache ops, MMIO notes, physical
            addresses, PI DMA) says so in `implemented_in`
  scalar    takes no address: the scan counted a scalar expression
  dispatch  a call through the registry (pp_call_*): a literal address is judged with its callee's own row; a computed target by the static
            target set of its site (dispatch_sites.tsv: code flow, cross-checked against the observed edges)
  convert   a game function without a registry entry (hand port, host function of boot/): must become a unit or be converted
            where it is; callers stay blocked until then
  keep      still takes addresses; reason and how callers pass them in the last column
Column implemented_in: where the native interface lives -- `file:function` (game/native), `libc:name` / `libz:name` (the C library),
`vanishes` (the call is deleted by the callers), `-` (dispatch / convert / keep rows). `python3 tools/native/callee_interfaces.py
--check` verifies every platform / native / scalar row: the function exists in the header, and platform_test.c refers to it.

Data below is the single source; counts come from schedule.py.
"""
import collections, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

def _keep_callers():
    """the functions that call pp_interp / pp_Hidden, read from tools/native/callgraph_static.tsv (tools/native/callgraph.py)"""
    out = collections.defaultdict(list)
    path = os.path.join(HERE, 'callgraph_static.tsv')
    if os.path.exists(path):
        for l in open(path):
            p = l.rstrip('\n').split('\t')
            if len(p) >= 5 and p[3] in ('pp_interp', 'pp_Hidden'):
                out[p[3]].append('%s (%s, %s site%s)' % (p[0], p[1], p[4], '' if p[4] == '1' else 's'))
    return {k: '; '.join(sorted(v)) if v else 'none' for k, v in ((k, out.get(k, [])) for k in ('pp_interp', 'pp_Hidden'))}


KEEP_CALLERS = _keep_callers()

# ---- host / runtime callees: name -> (disposition, native interface, why)
HOST = {
    'pp_call_i': ('dispatch', 'direct C call of the callee, or a function pointer / enum + table where the target is data',
                  'the callee is the escape, not pp_call: a literal target is judged as a direct call; a computed one by the static target set of its site (dispatch_sites.tsv)'),
    'pp_call_v': ('dispatch', 'as pp_call_i', 'as pp_call_i'),
    'pp_call_f': ('dispatch', 'as pp_call_i', 'as pp_call_i'),
    'pp_copy': ('native', 'nat_copy(void *dst, const void *src, size_t n): memmove on typed objects, or struct assignment', 'a copy of N bytes between two typed objects (regions may overlap)'),
    'pp_copy_block': ('native', 'nat_copy_block(void *dst, const void *src, size_t n)', 'as pp_copy'),
    'pp_strcpy_': ('native', 'nat_strcpy(char *dst, const char *src)', 'libc strcpy'),
    'pp_read_buf': ('native', 'none: zlib\'s read_buf is internal to libz; the game\'s deflate files (game/inflate) are replaced by zlib', 'a static helper of the deflate port; the native build calls deflate() of libz (nl_save.c already uses libz for the ghost frames)'),
    'pp_list_head_clear': ('native', 'nat_list_head_clear(NatList *)', 'typed list header of the record the caller owns'),
    'pp_list_head_init': ('native', 'nat_list_head_init(NatList *, s8 a, s8 b)', 'as pp_list_head_clear'),
    'pp_list_init': ('native', 'nat_list_init(NatList *, s8 indirect, s8 doubly)', 'as pp_list_head_clear'),
    'pp_pool_init': ('native', 'nat_pool_init(NatPool *, void *mem, s32 count, s32 size) / nat_pool_header_init(NatPool *, void *mem, s32 size, s32 count, u8 doubly); nat_pool_alloc, nat_pool_node_remove', 'typed pool record over a caller-owned slot array; ALLOC_ORDER: ascending free list at start, first free taken, LIFO after remove'),
    'pp_mem_free': ('native', 'nat_heap_free_locked(void *payload) = heap lock, nat_heap_free(payload, 0), unlock', 'game/native/nat_host.h over nat_heap.h and the platform lock queue'),
    'pp_heap_resolve_arg': ('native', 'nat_heap_resolve_arg(Heap *) returns the heap or the default heap', 'game/native/nat_host.h over nat_heap_default()'),
    'pp_heap_resolve_arg_compact': ('native', 'nat_heap_resolve_arg_compact(Heap *)', 'as pp_heap_resolve_arg'),
    'pp_heap_or_default': ('native', 'nat_heap_or_default(Heap *)', 'as pp_heap_resolve_arg'),
    'pp_irand': ('native', 'nat_irand(u32 *seed, u16 max)', 'the seed is a typed word of the session generator'),
    'pp_rand_r': ('native', 'nat_rand_r(u32 *seed)', 'typed pointer to the seed'),
    'pp_mmio_note': ('platform', 'vanishes: hardware register note, no game state', 'DMA_CACHE_SEG rule: game code never touches MMIO; the AI registers are the host variables nat_ai_dacrate / nat_ai_bitrate of osAiSetFrequency'),
    'pp_guPerspectiveF': ('platform', 'guPerspectiveF(float mf[4][4], u16 *persp_norm, float fovy, float aspect, float near, float far, float scale)', 'libultra gu with a native float matrix (game/native/nat_host.c; the ROM sinf / cosf bit for bit)'),
    'pp_guOrthoF': ('platform', 'guOrthoF(float mf[4][4], float l, float r, float b, float t, float n, float f, float scale)', 'libultra gu with a native float matrix'),
    'pp___write_exponent': ('native', 'snprintf on char * (libc)', 'a static helper of the ROM printf formatter; the native build formats with the C library (nat_sprintf)'),
    '__builtin_va_start': ('scalar', 'va_start', 'compiler builtin'),
    '__builtin_va_end': ('scalar', 'va_end', 'compiler builtin'),
    'osRecvMesg': ('platform', 'osRecvMesg(OSMesgQueue *, OSMesg *, s32)', 'game/native/nat_platform.c (semantics of game/core/os_shim.c, plus blocking)'),
    'osSendMesg': ('platform', 'osSendMesg(OSMesgQueue *, OSMesg, s32)', 'game/native/nat_platform.c'),
    'pp_interp': ('keep', 'none: no ROM code in the end state', 'a static helper of the caller\'s own file (s16 interp(a, b, rem, total) of physics/enginetorque.c), not the MIPS interpreter: it converts with its file. Callers still reaching it (tools/native/callgraph.py): ' + KEEP_CALLERS['pp_interp']),
    'pp_Hidden': ('keep', 'none: no ROM code in the end state', 'a static helper of the caller\'s own file (s32 Hidden(blt, hide)), not a registry shim: it converts with its file. Callers still reaching it (tools/native/callgraph.py): ' + KEEP_CALLERS['pp_Hidden']),
}
HOST_DEFAULT = ('keep', 'none', 'not classified: runtime helper that takes an address; no native counterpart recorded')

# ---- ROM-only callees (no registry unit): address -> (disposition, native interface, why)
LIBULTRA_SHIM = 'host shim in tools/native/harness/shims/shims.c (HLE)'
ROM = {
    '0x800075E0': ('platform', 'osSendMesg(OSMesgQueue *, OSMesg, s32)', 'game/native/nat_platform.c; queue objects are platform state'),
    '0x80007270': ('platform', 'osRecvMesg(OSMesgQueue *, OSMesg *, s32)', 'game/native/nat_platform.c; queue objects are platform state, declared as OSMesgQueue (not a sim-state block)'),
    '0x80006A00': ('platform', 'osCreateMesgQueue(OSMesgQueue *, OSMesg *, s32)', 'game/native/nat_platform.c'),
    '0x80004990': ('native', 'nat_sprintf(char *dst, const char *fmt, ...)', 'libc vsnprintf; the ROM sprintf is a host shim (game/native/nat_host.c)'),
    '0x80007080': ('platform', 'osStartThread(OSThread *)', 'game/native/nat_platform.c: the deterministic thread scheduler (host threads under one baton)'),
    '0x8000BD90': ('platform', 'osStopThread(OSThread *)', 'game/native/nat_platform.c'),
    '0x80006F30': ('platform', 'osCreateThread(OSThread *, OSId, void (*)(void *), void *, void *, OSPri)', 'game/native/nat_platform.c'),
    '0x800084E0': ('platform', 'osInvalDCache(void *, s32)', 'game/native/nat_platform.h: inline no-op (cache op vanishes)'),
    '0x80008460': ('platform', 'osInvalICache(void *, s32)', 'game/native/nat_platform.h: no-op'),
    '0x80007CA0': ('platform', 'osWritebackDCache(void *, s32)', 'game/native/nat_platform.h: no-op'),
    '0x8000D5C0': ('platform', 'osVirtualToPhysical(void *)', 'vanishes: no physical addresses in native code; DMA is the loader'),
    '0x80008630': ('platform', 'osPiStartDma(OSIoMesg *, s32, s32, u32, void *, u32, OSMesgQueue *)', 'vanishes into the loaders: nat_res_load / nl_res_load take the file, not a DMA; no cartridge address exists natively'),
    '0x80008590': ('native', 'nat_bzero(void *p, size_t n)', 'libc memset 0 (game/native/nat_host.h)'),
    '0x8000A194': ('platform', 'osMotorInit(OSMesgQueue *, OSPfs *, int)', 'game/native/nat_platform.c: the host rumble sink (nat_rumble_set_sink / nat_rumble_log)'),
    '0x80009F20': ('platform', '__osMotorAccess(OSPfs *, s32)', 'game/native/nat_platform.c'),
    '0x80009450': ('platform', 'osContInit(OSMesgQueue *, u8 *, OSContStatus *)', 'game/native/nat_platform.c'),
    '0x8000A520': ('platform', 'osPfsFileState(OSPfs *, s32, OSPfsState *)', 'game/native/nat_platform.c: the host pak image (32 KB, libultra page layout)'),
    '0x8000B240': ('platform', 'osPfsFreeBlocks(OSPfs *, s32 *)', 'game/native/nat_platform.c'),
    '0x8000A700': ('platform', 'osPfsDeleteFile(OSPfs *, u16, u32, u8 *, u8 *)', 'game/native/nat_platform.c'),
    '0x80009C10': ('platform', 'osPfsInitPak(OSMesgQueue *, OSPfs *, int)', 'game/native/nat_platform.c'),
    '0x8000AEC4': ('platform', 'osPfsReadWriteFile(OSPfs *, s32, u8, int, int, u8 *)', 'game/native/nat_platform.c'),
    '0x80097798': ('native', 'nat_res_load(heap, id, file, size, flags, mirror, &err)', 'boot host function res_request; the native loaders replace it (game/native/nat_res.h; nat_host.h names it nat_res_request)'),
    '0x800026C0': ('native', 'nat_inflate_decompress(const u8 *src, size_t srclen, u8 *dst, size_t dstcap)', 'boot host function inflate_decompress: a raw DEFLATE stream in a buffer (game/native/nat_host.c; equal to the game\'s output on all 134 deflate resources)'),
    '0x80002660': ('native', 'nat_lzss_decompress(const u8 *src, size_t srclen, u8 *dst, size_t dstcap)', 'boot host function lzss_decompress: the game\'s LZSS in a buffer (game/native/nat_host.c; equal to the game\'s output on all 48 lzss resources)'),
    '0x8000697C': ('native', 'nat_inflate_ram(const u8 *src, size_t srclen, u8 *dst, size_t dstcap)', 'boot host function inflate_ram: RAM to RAM raw DEFLATE (ghost data, text); nl_save.c uses the same libz stream'),
    '0x800E2F00': ('native', 'engine(Car *)', 'converted, native signature (engine: game/physics/pa_input_smooth.c); diffcheck + mutation V3 (round 1, U3-handports)'),
    '0x800E31D4': ('native', 'autoshift(Car *)', 'converted, native signature (autoshift: game/physics/pa_pre_sub.c); diffcheck + mutation V3 (round 1, U3-handports)'),
    '0x800CF290': ('native', 'car_orientation_renormalize(Car *)', 'converted, native signature (car_orientation_renormalize: game/physics/pa_flag_reset.c); diffcheck + mutation V3 (round 1, U3-handports)'),
    '0x800D138C': ('native', 'crash_wreck_timer(s32 index)', 'converted, native signature (crash_wreck_timer: game/crash/crash_wreck.c); diffcheck + mutation V3 (round 1, U3-handports)'),
    '0x80096130': ('native', 'res_slot_release(s32 slot)', 'converted, native signature (res_slot_release: game/race/res_slot_release.c); diffcheck + mutation V3 (round 1, U3-handports)'),
    '0x800CF604': ('native', 'race_car_tracked(s32 slot)', 'converted, native signature (race_car_tracked: game/race/race_car_tracked.c); diffcheck + mutation V3 (round 1, U3-handports)'),
    '0x800D4D84': ('native', 'race_car_snapshot(s32 car_index, s32 unused)', 'converted, native signature (race_car_snapshot: game/race/race_car_snapshot.c); diffcheck + mutation V3 (round 1, U3-handports)'),
    '0x800E543C': ('native', 'race_car_reset(s32 action, s32 index)', 'converted, native signature (race_car_reset: game/race/race_car_reset.c); diffcheck + mutation V3 (round 1, U3-handports)'),
    '0x800AD4C8': ('native', 'trk_edge_near(const f32 *e, const f32 *p, f32 *out, f32 tol)', 'converted, native signature (trk_edge_near: game/race/trk_edge_near.c); diffcheck + mutation V3 (round 1, U3-handports)'),
    '0x800A6244': ('native', 'title_pos_calc(s32 idx, const f32 *node, const f32 *gfx, f32 *cam, s16 *xy)', 'converted, native signature (title_pos_calc: game/boot/title_pos_calc.c); diffcheck + mutation V3 (round 2, U1-platform-handports)'),
    '0x800B9F60': ('native', 'race_road_next(s32 branch, s32 idx, s32 *out_branch, s32 *out_idx)', 'converted, native signature (race_road_next: game/race/race_road_next.c); diffcheck + mutation V3 (round 2, U1-platform-handports)'),
    '0x800A1DD4': ('native', 'pak_dirty_mark(PakNoteHandle *h, u32 addr, u32 len, s32 set)', 'converted, native signature (pak_dirty_mark: game/save/pak_dirty_mark.c); diffcheck + mutation V3 (round 3, U1-platform-handports)'),
    '0x800A1F18': ('native', 'pak_note_flush(PakNoteHandle *h, s32 mode)', 'converted, native signature (pak_note_flush: game/save/pak_note_flush.c); diffcheck + seeds + mutation V3 (round 3, U1-platform-handports)'),
    '0x800A2378': ('native', 'pak_note_flush_locked(PakNoteHandle *h, s32 mode)', 'converted, native signature (pak_note_flush_locked: game/save/pak_note_flush_locked.c); diffcheck + seeds + mutation V3 (round 3, U1-platform-handports)'),
    '0x800B4360': ('native', 'pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args)', 'converted, native signature (text_sprintf: game/render/rdl_text_sprintf.c; the arguments are the typed list of game/render/rdl_text.h, one per conversion of the format); diffcheck + mutation V3 (round 4, U1-platform-handports)'),
    '0x800BE9E8': ('native', 'pp_text_printf(s32 x, s32 y, const u8 *fmt, const RdlArg *args)', 'converted, native signature (text_printf: game/render/rdl_text_printf.c; typed argument list as text_sprintf); diffcheck + seeds + mutation V3 (round 4, U1-platform-handports)'),
    '0x80001B44': ('native', 'pp_viewport_setup(u32 tv, u32 mode, s32 w, s32 h)', 'converted, native signature (viewport_setup: game/boot/viewport_setup.c; the VI mode table is ROM data read through nat_peek_u32); diffcheck + seeds + mutation V3 (round 4, U1-platform-handports)'),
    '0x8008EA10': ('native', 'crash_effect_spawn(s32 slot, u32 type, s32 alt, const f32 *vec)', 'converted, native signature (crash_effect_spawn: game/crash/crash_effect.c); diffcheck + mutation V3 (round 4, U3-handports-cars-crash)'),
    '0x800CF06C': ('native', 'road(Car *car)', 'converted, native signature (road: game/physics/pa_phase_a.c); diffcheck + mutation V3 (round 4, U3-handports-cars-crash)'),
    '0x800D3430': ('native', 'race_branch_remap(s32 node, s32 pos, s32 *out_node, s32 *out_pos, s32 stop_typed)', 'converted, native signature (race_branch_remap: game/race/branch.c); diffcheck + mutation V3 (round 4, U3-handports-cars-crash)'),
    '0x800D2FA8': ('native', 'race_branch_map(s32 node, s32 pos, s32 *out_node, s32 *out_pos, s32 stop_typed, s32 depth)', 'converted, native signature (race_branch_map: game/race/branch.c); reached only through race_branch_remap (round 4, U3-handports-cars-crash)'),
    '0x8009EBC0': ('native', 'trk_scenery_cull(s32 vp, const f32 *pos, s32 force_all)', 'converted, native signature (trk_scenery_cull: game/track/trk_scenery_cull.c; the view index and the eye position as a float vector); round 5, U1-render-chain'),
    '0x800E4B58': ('native', 'ai_drive(Car *car)', 'converted, native signature (ai_drive: game/ai/ai_drive.c); diffcheck + mutation V3 (round 4, U3-handports-cars-crash)'),
    '0x800DFBA0': ('native', 'rf_car_surface_layers(Car *car)', 'converted, native signature (rf_car_surface_layers: game/race/rf_sound.c); diffcheck + mutation V3 (round 4, U3-handports-cars-crash)'),

    '0x8038A408': ('native', 'battle_scorch_place(const f32 *pos, s32 car)', 'converted, native signature (battle_scorch_place: game/battle/battle_scorch_place.c); diffcheck + seeds + mutation V3 (round 4, U6-objects-race-battle)'),
    '0x8038C910': ('native', 'battle_hud_attach(s32 player)', 'converted, native signature (battle_hud_attach: game/battle/battle_hud_attach.c); diffcheck + seeds + mutation V3 (round 4, U6-objects-race-battle)'),
    '0x8038CA24': ('native', 'battle_player_reset(s32 player)', 'converted, native signature (battle_player_reset: game/battle/battle_player_reset.c); diffcheck + mutation V3 (round 4, U6-objects-race-battle)'),
    '0x8038D3A4': ('native', 'battle_apply_damage(CarData *source, CarData *target, s32 amount)', 'converted, native signature (battle_apply_damage: game/battle/battle_apply_damage.c); diffcheck + seeds + mutation V3 (round 4, U6-objects-race-battle)'),
    '0x8039156C': ('native', 'fe_car_slots_reset(void)', 'converted, native signature (fe_car_slots_reset: game/frontend/fe_car_slots_reset.c); diffcheck + mutation V3 (round 4, U6-objects-race-battle)'),
    '0x800C7EC8': ('native', 'pak_ghost_entry_add(PakNoteHandle *entry)', 'converted, native signature (pak_ghost_entry_add: game/save/pak_ghost_entry_add.c; returns the ProfileRef cell of the ghost profile, NULL for none); diffcheck + seeds + mutation V3 (round 5, U3-pak-save)'),
    '0x800CC040': ('native', 'pak_ghost_save(s32 port, default_car_t *profile, PakEntrySlot *slot, s32 discard)', 'converted, native signature (pak_ghost_save: game/save/pak_ghost_save.c); diffcheck + seeds + mutation V3 (round 5, U3-pak-save)'),
    '0x800C7818': ('native', 'pak_note_check_repair(ProfileRef *handle, s32 repair)', 'converted, native signature (pak_note_check_repair: game/save/pak_note_check_repair.c); diffcheck + seeds + mutation V3 (round 5, U3-pak-save)'),
}
CONVERT_WHY = {
        '0x800A2378': 'pak_note_flush_locked: hand port (frontend/fe10_ptpak.c, save/)',
    '0x8008EA10': 'crash_effect_spawn: hand port crash/crash10_adapters.c',
    '0x80104704': 'highscore_name_entry_draw: hand port (frontend/fe10_ptend.c)',
    '0x800DFBA0': 'rf_car_surface_layers: race/raceframe_adapters.c',
    '0x800D3430': 'race_branch_remap: race/race_adapters.c',
    '0x800E4B58': 'ai_drive: physics/physai_adapters.c',
    '0x800CF06C': 'road: physics/physai_adapters.c',
    '0x800A1DD4': 'pak_dirty_mark: modes/pak.c',
    '0x800C7EC8': 'pak_ghost_entry_add: save/pak_note_scan.c',
    '0x800C7818': 'pak_note_check_repair: frontend/fe10_ptu.c / ptpak',
    '0x800A1F18': 'pak_note_flush: save/pak_port_flush.c',
    '0x800CC040': 'pak_ghost_save: save/ghost_save_update.c',
}


# Where each platform / native / scalar callee is implemented: `file:function` (game/native), libc:/libz: names, `vanishes`
IMPL = {
    '0x80001B44': 'converted:game/boot/viewport_setup.c',
    '0x800B4360': 'converted:game/render/rdl_text_sprintf.c', '0x800BE9E8': 'converted:game/render/rdl_text_printf.c',
    'pp_copy': 'game/native/nat_host.h:nat_copy', 'pp_copy_block': 'game/native/nat_host.h:nat_copy_block',
    'pp_strcpy_': 'game/native/nat_host.h:nat_strcpy', 'pp_read_buf': 'libz:deflate',
    'pp_list_head_clear': 'game/native/nat_host.h:nat_list_head_clear', 'pp_list_head_init': 'game/native/nat_host.h:nat_list_head_init',
    'pp_list_init': 'game/native/nat_host.h:nat_list_init', 'pp_pool_init': 'game/native/nat_host.h:nat_pool_init',
    'pp_mem_free': 'game/native/nat_host.h:nat_heap_free_locked', 'pp_heap_resolve_arg': 'game/native/nat_host.h:nat_heap_resolve_arg',
    'pp_heap_resolve_arg_compact': 'game/native/nat_host.h:nat_heap_resolve_arg_compact',
    'pp_heap_or_default': 'game/native/nat_host.h:nat_heap_or_default', 'pp_irand': 'game/native/nat_host.h:nat_irand',
    'pp_rand_r': 'game/native/nat_host.h:nat_rand_r', 'pp_mmio_note': 'vanishes',
    'pp_guPerspectiveF': 'game/native/nat_host.h:guPerspectiveF', 'pp_guOrthoF': 'game/native/nat_host.h:guOrthoF',
    'pp___write_exponent': 'libc:snprintf', '__builtin_va_start': 'compiler:va_start', '__builtin_va_end': 'compiler:va_end',
    'osRecvMesg': 'game/native/nat_platform.h:osRecvMesg', 'osSendMesg': 'game/native/nat_platform.h:osSendMesg',
    '0x800075E0': 'game/native/nat_platform.h:osSendMesg', '0x80007270': 'game/native/nat_platform.h:osRecvMesg',
    '0x80006A00': 'game/native/nat_platform.h:osCreateMesgQueue', '0x80004990': 'game/native/nat_host.h:nat_sprintf',
    '0x80007080': 'game/native/nat_platform.h:osStartThread', '0x8000BD90': 'game/native/nat_platform.h:osStopThread',
    '0x80006F30': 'game/native/nat_platform.h:osCreateThread', '0x800084E0': 'game/native/nat_platform.h:osInvalDCache',
    '0x80008460': 'game/native/nat_platform.h:osInvalICache', '0x80007CA0': 'game/native/nat_platform.h:osWritebackDCache',
    '0x8000D5C0': 'vanishes', '0x80008630': 'vanishes', '0x80008590': 'game/native/nat_host.h:nat_bzero',
    '0x8000A194': 'game/native/nat_platform.h:osMotorInit', '0x80009F20': 'game/native/nat_platform.h:__osMotorAccess',
    '0x80009450': 'game/native/nat_platform.h:osContInit', '0x8000A520': 'game/native/nat_platform.h:osPfsFileState',
    '0x8000B240': 'game/native/nat_platform.h:osPfsFreeBlocks', '0x8000A700': 'game/native/nat_platform.h:osPfsDeleteFile',
    '0x80009C10': 'game/native/nat_platform.h:osPfsInitPak', '0x8000AEC4': 'game/native/nat_platform.h:osPfsReadWriteFile',
    '0x80097798': 'game/native/nat_res.h:nat_res_load', '0x800026C0': 'game/native/nat_host.h:nat_inflate_decompress',
    '0x80002660': 'game/native/nat_host.h:nat_lzss_decompress', '0x8000697C': 'game/native/nat_host.h:nat_inflate_ram',
}


def implemented_in(callee, disp):
    if disp in ('dispatch', 'convert', 'keep'):
        return '-'
    return IMPL.get(callee, '?')


def check():
    """every platform / native / scalar row names an implementation that exists in a header of game/native and that platform_test.c
    (or codec_check.c, res_test.c) refers to; vanishes / libc / libz / compiler are listed as such"""
    import csv
    root = os.path.abspath(os.path.join(HERE, '..', '..'))
    hdr = {}
    for h in ('nat_platform.h', 'nat_host.h', 'nat_res.h', 'nat_heap.h'):
        hdr[h] = open(os.path.join(root, 'game', 'native', h)).read()
    tests = ''.join(open(os.path.join(HERE, t)).read() for t in ('platform_test.c', 'platform_ref.c', 'res_test.c', 'codec_check.c'))
    bad = 0
    n = collections.Counter()
    for r in csv.DictReader(open(os.path.join(HERE, 'callee_interfaces.tsv')), delimiter='\t'):
        if r['disposition'] not in ('native', 'platform', 'scalar'):
            continue
        impl = r['implemented_in']
        kind = impl.split(':')[0]
        if impl in ('vanishes',) or kind in ('libc', 'libz', 'compiler', 'converted'):
            n[impl if impl == 'vanishes' else kind] += 1
            continue
        path, fn = impl.rsplit(':', 1)
        h = os.path.basename(path)
        ok_decl = re.search(r'\b' + re.escape(fn) + r'\b', hdr.get(h, '')) is not None
        ok_test = re.search(r'\b' + re.escape(fn) + r'\b', tests) is not None
        if not (ok_decl and ok_test):
            bad += 1
            print('CHECK FAIL %-28s %-45s declared %s, tested %s' % (r['callee'], impl, ok_decl, ok_test))
        else:
            n['function'] += 1
    print('callee_interfaces check: %s; %d problems' % (', '.join('%d %s' % (v, k) for k, v in sorted(n.items())), bad))
    return bad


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
        f.write('callee\tkind\tname\tunits_with_site\tdisposition\tnative_interface\twhy\timplemented_in\n')
        for r in out:
            f.write('\t'.join(str(x) for x in r + (implemented_in(r[0], r[4]),)) + '\n')
    cnt = collections.Counter((r[1], r[4]) for r in out)
    for k, v in sorted(cnt.items()):
        print('%-5s %-9s %d callees' % (k[0], k[1], v))
    print('%d callees (%d host, %d rom)' % (len(out), sum(1 for r in out if r[1] == 'host'), sum(1 for r in out if r[1] == 'rom')))


if __name__ == '__main__':
    if '--check' in sys.argv:
        sys.exit(1 if check() else 0)
    main()
