/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_angular_velocity_clamp
 *   ROM addr : 0x800AAE68   size: 804 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/groups/codex_heap_release_a25/deflate_mem.c (byte-matched; lock src/blob/groups/codex_heap_release_a25/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/car_angular_velocity_clamp.c (see docs/058). */
#include "pp_rt.h"

static void pp_heap_free_locked(u32 address);
static void pp_mem_free(u32 address);
static void pp_zcfree(u32 ptr);
u32 pp_car_angular_velocity_clamp(u32 next_in, u32 avail_in, u32 next_out, u32 avail_out, s32 level, s32 windowBits, s32 memLevel);

static /* heap_free_locked @ 0x00000000: mechanically ported by port.py */
void pp_heap_free_locked(u32 address)
{
    {
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80152770u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
        pp_call_v(0x80095FD8u, "ii", "audio_reverb_update", 2, pp_ai((u32)(address)), pp_ai((u32)(0)));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80152770u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
    }
}

static /* mem_free @ 0x00000000: mechanically ported by port.py */
void pp_mem_free(u32 address)
{
    {
        pp_heap_free_locked(address);
    }
}

static /* zcfree @ 0x00000000: mechanically ported by port.py */
void pp_zcfree(u32 ptr)
{
    {
        pp_mem_free(((u32)(ptr)));
    }
}

/* car_angular_velocity_clamp @ 0x800AAE68: mechanically ported by port.py */
u32 pp_car_angular_velocity_clamp(u32 next_in, u32 avail_in, u32 next_out, u32 avail_out, s32 level, s32 windowBits, s32 memLevel)
{
    PP_FRAME(_fp, 32);
    {
        u32 s;
        u32 overlay;
        pp_st_u32(((_fp + 0) + 0 /*z_stream_s.next_in*/), next_in);
        pp_st_u32(((_fp + 0) + 4 /*z_stream_s.avail_in*/), avail_in);
        pp_st_u32(((_fp + 0) + 12 /*z_stream_s.next_out*/), next_out);
        pp_st_u32(((_fp + 0) + 16 /*z_stream_s.avail_out*/), avail_out);
        (s = (u32)(((u32)(pp_call_i(0x80097470u, "ii", "audio_dma_sync", 2, pp_ai((u32)(((u32)(0)))), pp_ai((u32)((5800u))))))));
        pp_st_u32(((_fp + 0) + 8 /*z_stream_s.total_in*/), ((u32)(0)));
        pp_st_u32(((_fp + 0) + 20 /*z_stream_s.total_out*/), ((u32)(0)));
        pp_st_u32(((_fp + 0) + 24 /*z_stream_s.state*/), s);
        pp_st_u32((s + 0 /*internal_state.strm*/), (_fp + 0));
        pp_st_u32((s + 24 /*internal_state.w_bits*/), ((u32)(windowBits)));
        pp_st_u32((s + 20 /*internal_state.w_size*/), ((u32)((1 << ((pp_ld_u32((s + 24 /*internal_state.w_bits*/))) & 31)))));
        pp_st_u32((s + 28 /*internal_state.w_mask*/), (pp_ld_u32((s + 20 /*internal_state.w_size*/)) - ((u32)(1))));
        pp_st_u32((s + 56 /*internal_state.hash_bits*/), ((u32)((memLevel + 7))));
        pp_st_u32((s + 52 /*internal_state.hash_size*/), ((u32)((1 << ((pp_ld_u32((s + 56 /*internal_state.hash_bits*/))) & 31)))));
        pp_st_u32((s + 60 /*internal_state.hash_mask*/), (pp_ld_u32((s + 52 /*internal_state.hash_size*/)) - ((u32)(1))));
        pp_st_u32((s + 64 /*internal_state.hash_shift*/), (pp_div_u32((((pp_ld_u32((s + 56 /*internal_state.hash_bits*/)) + ((u32)(3))) - ((u32)(1)))), ((u32)(3)))));
        pp_st_u32((s + 32 /*internal_state.window*/), ((u32)(pp_call_i(0x80097470u, "ii", "audio_dma_sync", 2, pp_ai((u32)(((u32)(0)))), pp_ai((u32)((((pp_ld_u32((s + 20 /*internal_state.w_size*/)) * ((u32)(2))) * 1u))))))));
        pp_st_u32((s + 40 /*internal_state.prev*/), ((u32)(pp_call_i(0x80097470u, "ii", "audio_dma_sync", 2, pp_ai((u32)(((u32)(0)))), pp_ai((u32)(((pp_ld_u32((s + 20 /*internal_state.w_size*/)) * 2u))))))));
        pp_st_u32((s + 44 /*internal_state.head*/), ((u32)(pp_call_i(0x80097470u, "ii", "audio_dma_sync", 2, pp_ai((u32)(((u32)(0)))), pp_ai((u32)(((pp_ld_u32((s + 52 /*internal_state.hash_size*/)) * 2u))))))));
        pp_st_u32((s + 5760 /*internal_state.lit_bufsize*/), ((u32)((1 << ((((memLevel + 6))) & 31)))));
        (overlay = (u32)(((u32)(pp_call_i(0x80097470u, "ii", "audio_dma_sync", 2, pp_ai((u32)(((u32)(0)))), pp_ai((u32)(((pp_ld_u32((s + 5760 /*internal_state.lit_bufsize*/)) * ((2u + ((u32)(2)))))))))))));
        pp_st_u32((s + 4 /*internal_state.pending_buf*/), ((u32)(overlay)));
        pp_st_u32((s + 5768 /*internal_state.d_buf*/), ((u32)(overlay) + (u32)(pp_div_u32(pp_ld_u32((s + 5760 /*internal_state.lit_bufsize*/)), 2u)) * 2u));
        pp_st_u32((s + 5756 /*internal_state.l_buf*/), ((u32)(pp_ld_u32((s + 4 /*internal_state.pending_buf*/))) + (u32)((((((u32)(1)) + 2u)) * pp_ld_u32((s + 5760 /*internal_state.lit_bufsize*/)))) * 1u));
        pp_st_s32((s + 108 /*internal_state.level*/), level);
        pp_st_u32((s + 112 /*internal_state.good_match*/), ((u32)(pp_ld_u16(((0x8011E838u + (u32)(level) * 8u) + 0 /*config_s.good_length*/)))));
        pp_st_u32((s + 104 /*internal_state.max_lazy_match*/), ((u32)(pp_ld_u16(((0x8011E838u + (u32)(level) * 8u) + 2 /*config_s.max_lazy*/)))));
        pp_st_s32((s + 116 /*internal_state.nice_match*/), ((s32)(pp_ld_u16(((0x8011E838u + (u32)(level) * 8u) + 4 /*config_s.nice_length*/)))));
        pp_st_u32((s + 100 /*internal_state.max_chain_length*/), ((u32)(pp_ld_u16(((0x8011E838u + (u32)(level) * 8u) + 6 /*config_s.max_chain*/)))));
        (s = (u32)(pp_ld_u32(((_fp + 0) + 24 /*z_stream_s.state*/))));
        pp_st_s32((s + 12 /*internal_state.pending*/), 0);
        pp_st_u32((s + 8 /*internal_state.pending_out*/), pp_ld_u32((s + 4 /*internal_state.pending_buf*/)));
        pp_call_v(0x800AAB3Cu, "i", "func_800AAB3C", 1, pp_ai((u32)(s)));
        pp_st_u32((s + 36 /*internal_state.window_size*/), (((u32)(2)) * ((u32)(pp_ld_u32((s + 20 /*internal_state.w_size*/))))));
        pp_st_u16((pp_ld_u32((s + 44 /*internal_state.head*/)) + (u32)((pp_ld_u32((s + 52 /*internal_state.hash_size*/)) - ((u32)(1)))) * 2u), ((u16)(0)));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(((u32)(pp_ld_u32((s + 44 /*internal_state.head*/)))))))), pp_ai((u32)(0)), pp_ai((u32)((((u32)(((pp_ld_u32((s + 52 /*internal_state.hash_size*/)) - ((u32)(1)))))) * 2u))));
        pp_st_u32((s + 84 /*internal_state.strstart*/), ((u32)(0)));
        pp_st_s32((s + 68 /*internal_state.block_start*/), 0);
        pp_st_u32((s + 92 /*internal_state.lookahead*/), ((u32)(0)));
        pp_st_u32((s + 72 /*internal_state.match_length*/), pp_st_u32((s + 96 /*internal_state.prev_length*/), ((u32)((3 - 1)))));
        pp_st_s32((s + 80 /*internal_state.match_available*/), 0);
        pp_st_u32((s + 48 /*internal_state.ins_h*/), ((u32)(0)));
        ((s32)pp_call_i(0x800AA708u, "i", "car_spawn_at_checkpoint", 1, pp_ai((u32)(pp_ld_u32(((_fp + 0) + 24 /*z_stream_s.state*/))))));
        {
            if (pp_ld_u32((s + 4 /*internal_state.pending_buf*/)))
                pp_zcfree(((u32)(pp_ld_u32((s + 4 /*internal_state.pending_buf*/)))));
        }
        ;
        {
            if (pp_ld_u32((s + 44 /*internal_state.head*/)))
                pp_zcfree(((u32)(pp_ld_u32((s + 44 /*internal_state.head*/)))));
        }
        ;
        {
            if (pp_ld_u32((s + 40 /*internal_state.prev*/)))
                pp_zcfree(((u32)(pp_ld_u32((s + 40 /*internal_state.prev*/)))));
        }
        ;
        {
            if (pp_ld_u32((s + 32 /*internal_state.window*/)))
                pp_zcfree(((u32)(pp_ld_u32((s + 32 /*internal_state.window*/)))));
        }
        ;
        {
            if (s)
                pp_zcfree(((u32)(s)));
        }
        ;
        return pp_ld_u32(((_fp + 0) + 20 /*z_stream_s.total_out*/));
    }
}

PPRet pp_thunk_car_angular_velocity_clamp(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_car_angular_velocity_clamp((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i, (s32)a[4].v.i, (s32)a[5].v.i, (s32)a[6].v.i);
    return r;
}
const PPPortInfo pp_info_car_angular_velocity_clamp = { "car_angular_velocity_clamp", 0x800AAE68u, "iiiiiii", 'i', 32, pp_thunk_car_angular_velocity_clamp, 'g' };
