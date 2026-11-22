/*
 * boot_gfx — start-up of the display-list machinery and audio command list.
 *
 * bg_gfx_init (ROM 0x800C8B8C; called voice_manager_start in the registry) sets up the
 * sound command lock (nat_snd_lock_create), the audio start-up (0x800A5D34), the graphics thread (id 10,
 * entry 0x800992AC, priority 10) and the task and command pools. Its arguments are as every
 * caller passes them (game_late_init and the state change code): (32, 16, 16, 5, 64, 1.0, 200.0, 0)
 * or (8, 8, 0, 0, 0, 1.0, 200.0, 0); the first three are used as u8 and the last four go
 * on to 0x800C84FC unchanged.
 *
 * ROM: 0x800C8B8C  bg_gfx_init
 */
#include "boot.h"
#include "rom_calls.h"
#include "state.h"
void pp_heap_block_use_count_adjust(u32 address, s32 decrement);
void pp_audio_init(u32 a0, u32 a1, u32 a2);
void pp_snd_listener_voice_pools_init(s32 numA, s32 numB, f32 arg2, f32 arg3, s32 arg4);
s32 pp_highest_set_bit(s32 arg0);
void voice_manager_shutdown(void);
void nat_snd_lock_create(void);   /* game/native/nat_host.c: the sound command lock (one token) */

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

static void list_head_init(u32 h)
{
    pp_st_u8(h + 1, 1);
    pp_st_u8(h + 0, 0);
    pp_st_u32(h + 8, 0);
    pp_st_u32(h + 0xC, 0);
    pp_st_u32(h + 4, 0);
}

void bg_gfx_init(u32 a0, u32 a1, u32 a2, u32 a3, u32 s4, f32 f5, f32 f6, u32 s7)
{
    PP_FRAME_ROM(fp, 0x40);
    u32 n1 = a1 & 0xFF, n2 = a2 & 0xFF;
    pp_st_u32(fp + 0x38, 0);
    if (LD(snd_manager.running) != 0) {
        pp_st_u32(fp + 0x38, 1);
        if (pp_ld_u32(0x80146200u) == n1 && pp_ld_u32(0x80149410u) == n2) return;
        voice_manager_shutdown();
    }
    pp_st_u32(0x80146200u, n1);
    pp_st_u32(0x80149410u, n2);
    for (u32 v = 0x80142DD8u + 0x18u;; v += 0x18u) {
        pp_st_u8(v - 0x15u, 0);
        if (!(v < 0x801439D8u)) break;
    }
    if (pp_ld_s8(0x80110274u) == 0) {
        pp_st_u8(0x80110274u, 1);
        nat_snd_lock_create();
    }
    pp_audio_init(a0 & 0xFF, n1, n2);
    if (pp_ld_u32(fp + 0x38) == 0) {
        osCreateThread(0x80034F00u, 10, 0x800992ACu, 0, 0x800339F0u, 10);
        osStartThread(0x80034F00u);
    }
    const u32 cnt = 0x80110264u;
    s32 v1 = LD(snd_manager.voice_limit);
    s32 v0 = v1 << 1;
    ST(snd_sources.capacity, v0 < 0x40 ? v0 : 0x40);
    {
        s32 c = LD(snd_sources.capacity), s = v1 + (s32)s4;
        ST(snd_sources.capacity, s < c ? c : s);
    }
    u32 pool = heap_alloc(0, LD(snd_sources.capacity) * 0x44);
    ST(snd_sources.table, pool);
    pp_heap_block_use_count_adjust(pool, 0);
    s32 n = LD(snd_sources.capacity);
    const u32 l1 = 0x80143FF8u;
    list_head_init(l1);
    list_head_init(0x80144020u);
    list_head_init(0x80144C50u);
    u32 pool2 = heap_alloc(0, n * 3 * 4);
    ST(snd_priority_tree.nodes, pool2);
    pp_heap_block_use_count_adjust(pool2, 0);
    pp_st_u32(0x80143F58u, 0x8009539Cu);
    ST(snd_priority_tree.root, 0);
    pp_st_u32(0x80143F58u + 4, 0);
    pp_st_u32(0x80110250u, 0);
    pp_st_u32(0x8011024Cu, 0);
    s32 i = 0;
    u32 off = 0;
    s32 vcount = LD(snd_sources.capacity);
    if (vcount > 0) {
        do {
            pp_st_s32(LD(snd_sources.table) + off + 0xC, i);
            list_insert_before(l1, off + LD(snd_sources.table), LD(snd_free_list.head));
            i++;
            pp_st_u32(LD(snd_sources.table) + off + 8, l1);
            vcount = LD(snd_sources.capacity);
            off += 0x44;
        } while (i < vcount);
        i = 0;
    }
    s32 sh = pp_highest_set_bit(vcount);
    s32 lim = 1 << sh;
    ST(snd_handle.serial_shift, sh);
    if (lim < LD(snd_sources.capacity)) {
        sh = sh + 1;
        lim = 1 << sh;
        ST(snd_handle.serial_shift, sh);
    }
    ST(snd_handle.index_mask, lim - 1);
    u32 pool3 = heap_alloc(0, 0x168);
    ST(g_events.pool, pool3);
    pp_heap_block_use_count_adjust(pool3, 0);
    const u32 l3 = 0x80149808u;
    list_head_init(l3);
    list_head_init(0x80149860u);
    off = 0;
    for (; i != 6; i++, off += 0x3C) {
        pp_st_s32(LD(g_events.pool) + off + 8, i);
        pp_st_u8(LD(g_events.pool) + off + 0xC, 1);
        pp_st_u8(LD(g_events.pool) + off + 0xD, 0);
        list_insert_before(l3, off + LD(g_events.pool), LD(event_free_list.head));
    }
    pp_snd_listener_voice_pools_init(a3, s4, f5, f6, s7);
    pp_st_u8(0x8011023Cu, 1);
}
