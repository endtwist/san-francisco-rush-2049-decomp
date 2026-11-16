/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : display_settings
 *   ROM addr : 0x800DDFAC   size: 608 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/display_settings.c (byte-matched; lock src/blob/display_settings.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/display_settings.c (see docs/058). */
#include "pp_rt.h"

void pp_display_settings(s32 player, s32 mode, s32 arg2, s32 arg3, s32 arg4, s32 arg5);

/* NOTE: static local D_80116DB8 mapped to its address */

/* display_settings @ 0x800DDFAC: mechanically ported by port.py */
void pp_display_settings(s32 player, s32 mode, s32 arg2, s32 arg3, s32 arg4, s32 arg5)
{
    {
        s32 i;
        s32 j;
        s8 present;
        if ((mode == 10))
            {
                pp_st_s8(0x80116DB4u, ((s8)(1)));
            }
        if ((!pp_ld_s8(0x80116DB8u)))
            {
                for ((j = (s32)(0)); (j < 4); (j++))
                    {
                        for ((i = (s32)(0)); (i < 2); (i++))
                            {
                                pp_st_s32((((0x80153FD8u + (u32)(j) * 88u) + (u32)(i) * 44u) + 20 /*.mode*/), 0);
                                pp_st_s8((((0x80153FD8u + (u32)(j) * 88u) + (u32)(i) * 44u) + 0 /*.busy*/), ((s8)(1)));
                            }
                    }
                pp_st_s8(0x80116DB8u, ((s8)(1)));
            }
        for ((j = (s32)(0)); (j < 2); (j++))
            {
                if ((pp_ld_s32((((0x80153FD8u + (u32)(player) * 88u) + (u32)(j) * 44u) + 20 /*.mode*/)) == 0))
                    {
                        break;
                    }
            }
        pp_st_s8((((0x80153FD8u + (u32)(player) * 88u) + (u32)(j) * 44u) + 0 /*.busy*/), ((s8)(0)));
        pp_st_u32((((0x80153FD8u + (u32)(player) * 88u) + (u32)(j) * 44u) + 40 /*.deadline*/), (((u32)(pp_f2i_s32(((0x1.8000000000000p+1f * pp_ld_f32(0x8002AFB4u)))))) + pp_ld_u32((0x8002E8E8u + 636 /*.unk27C*/))));
        pp_st_s8((((0x80153FD8u + (u32)(player) * 88u) + (u32)(j) * 44u) + 1 /*.enabled*/), ((s8)(1)));
        pp_st_s8((((0x80153FD8u + (u32)(player) * 88u) + (u32)(j) * 44u) + 2 /*.unk2*/), ((s8)(0)));
        pp_st_s32((((0x80153FD8u + (u32)(player) * 88u) + (u32)(j) * 44u) + 20 /*.mode*/), mode);
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                pp_st_u8(((((0x80153FD8u + (u32)(player) * 88u) + (u32)(j) * 44u) + 4 /*.primary*/) + (u32)(i) * 1u), ((u8)(((s8)pp_call_i(0x800DDF28u, "i", "func_800DDF28", 1, pp_ai((u32)(i)))))));
                pp_st_u8(((((0x80153FD8u + (u32)(player) * 88u) + (u32)(j) * 44u) + 8 /*.secondary*/) + (u32)(i) * 1u), ((u8)(((s8)pp_call_i(0x800DDEA4u, "i", "func_800DDEA4", 1, pp_ai((u32)(i)))))));
                pp_st_u8(((((0x80153FD8u + (u32)(player) * 88u) + (u32)(j) * 44u) + 12 /*.previous*/) + (u32)(i) * 1u), ((u8)(0)));
            }
        pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)((-1))), pp_ai((u32)(0)));
        pp_call_v(0x800C84C0u, "ii", "player_mode_set", 2, pp_ai((u32)((-1))), pp_ai((u32)(0)));
        if ((mode == 1))
            {
                pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)((-1))), pp_ai((u32)(1)));
                pp_call_v(0x800C84C0u, "ii", "player_mode_set", 2, pp_ai((u32)((-1))), pp_ai((u32)(1)));
            }
        else
            {
                pp_st_s8((((0x80153FD8u + (u32)(player) * 88u) + (u32)(j) * 44u) + 3 /*.player*/), ((s8)(player)));
                if ((mode == 2))
                    {
                        pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)((-1))), pp_ai((u32)(1)));
                        pp_call_v(0x800C84C0u, "ii", "player_mode_set", 2, pp_ai((u32)((-1))), pp_ai((u32)(1)));
                    }
                else
                    {
                        pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)(((s32)(pp_ld_s8((((0x80153FD8u + (u32)(player) * 88u) + (u32)(j) * 44u) + 3 /*.player*/)))))), pp_ai((u32)(1)));
                        pp_call_v(0x800C84C0u, "ii", "player_mode_set", 2, pp_ai((u32)(((s32)(pp_ld_s8((((0x80153FD8u + (u32)(player) * 88u) + (u32)(j) * 44u) + 3 /*.player*/)))))), pp_ai((u32)(1)));
                    }
            }
        (present = (s8)(pp_ld_s8(((0x80144030u + (u32)(player) * 772u) + 6 /*.present*/))));
        pp_st_s16(((((0x80153FD8u + (u32)(player) * 88u) + (u32)(j) * 44u) + 24 /*.arg*/) + (u32)(0) * 2u), ((s16)(arg2)));
        pp_st_s8((((0x80153FD8u + (u32)(player) * 88u) + (u32)(j) * 44u) + 16 /*.present*/), present);
        pp_st_s16(((((0x80153FD8u + (u32)(player) * 88u) + (u32)(j) * 44u) + 24 /*.arg*/) + (u32)(1) * 2u), ((s16)(arg3)));
        pp_st_s16(((((0x80153FD8u + (u32)(player) * 88u) + (u32)(j) * 44u) + 24 /*.arg*/) + (u32)(2) * 2u), ((s16)(arg4)));
        pp_st_s16(((((0x80153FD8u + (u32)(player) * 88u) + (u32)(j) * 44u) + 24 /*.arg*/) + (u32)(3) * 2u), ((s16)(arg5)));
    }
}

PPRet pp_thunk_display_settings(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_display_settings((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i, (s32)a[5].v.i);
    return r;
}
const PPPortInfo pp_info_display_settings = { "display_settings", 0x800DDFACu, "iiiiii", 'v', 32, pp_thunk_display_settings, 'g' };
