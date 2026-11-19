/*
 * load_frame — race-frame ports that the first seconds after a race load reach.
 *
 * race_frame_human_visibility (registry name camera_position_update) clears the
 * 4 x 4 line-of-sight matrix at 0x801613C0 every frame. In battle mode (game
 * mode 6, with the flag at 0x801613A8 set), for each pair of human players it
 * casts a world ray between their eye points (5.0 above each record's position)
 * and sets the pair's matrix entries to 1 when the test returns nonzero. The ROM
 * starts the inner loop at 1 for every i, so i == j is tested and a pair can be
 * tested twice; the C keeps that.
 *
 * ROM: 0x800AEB54 (452 bytes)  race_frame_human_visibility
 */
#include "runtime/pp_rt.h"
#include "rom_calls.h"
#include "state.h"

#define LOS 0x801613C0u
#define PREC 0x80152818u      /* player records, 0x3B8 bytes */

/* 0x800AEB54 */
void race_frame_human_visibility(void)
{
    PP_FRAME_ROM(sp, 0xB0);   /* frame */
    for (u32 a = LOS; a < LOS + 16u; a++) pp_st_u8(a, 0);
    if (pp_ld_s8(0x801613A8u) == 0) return;
    if (LD(g_game_mode) != 6) return;
    s32 n = LD(g_num_humans);
    s32 last = n - 1;
    if (last <= 0) return;
    s32 i = 0;
    u32 pi = PREC;
    do {
        f32 yi = pp_ld_f32(pi + 0xC) + 5.0f;
        pp_st_f32(sp + 0x98, pp_ld_f32(pi + 8));
        pp_st_f32(sp + 0x9C, yi);
        pp_st_f32(sp + 0xA0, pp_ld_f32(pi + 0x10));
        if (n >= 2) {
            pp_st_u32(sp + 0x5C, pi);
            s32 j = 1;
            u32 pj = PREC + 0x3B8u;
            do {
                f32 yj = pp_ld_f32(pj + 0xC) + 5.0f;
                pp_st_u32(sp + 0x14, 0xFFFFu);
                pp_st_f32(sp + 0x90, yj);
                pp_st_u32(sp + 0x10, 0);
                pp_st_f32(sp + 0x8C, pp_ld_f32(pj + 8));
                pp_st_f32(sp + 0x94, pp_ld_f32(pj + 0x10));
                if (world_raycast(sp + 0x98, sp + 0x8C, sp + 0x68, 0.5f, 0, 0xFFFFu) != 0) {
                    pp_st_u8(LOS + 4u * (u32)i + (u32)j, 1);
                    pp_st_u8(LOS + 4u * (u32)j + (u32)i, 1);
                }
                n = LD(g_num_humans);
                j++;
                pj += 0x3B8u;
            } while (j < n);
            last = n - 1;
            pi = pp_ld_u32(sp + 0x5C);
        }
        i++;
        pi += 0x3B8u;
    } while (i < last);
}

/* 0x800AD4C8 trk_edge_near: native, in trk_edge_near.c */
