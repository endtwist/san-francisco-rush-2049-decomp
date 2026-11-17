/*
 * prompt_box_open — opens a timed prompt box for a player.
 *
 * The first call clears all slots (4 players x 2 slots of 44 bytes at
 * 0x80153FD8). A call picks the player's first free slot (mode 0) and fills it:
 * mode, the four arguments as s16, a deadline of three seconds (3 * the float at
 * 0x8002AFB4, added to the tick counter), a snapshot of each pad's enable and
 * stick/d-pad state, and the player's present flag. It then sets every player's
 * state and mode to 0 through player_state_set / player_mode_set and sets the
 * opened player (or, for modes 1 and 2, all players) to 1. Mode 10 also sets
 * 0x80116DB4. If both of the player's slots are busy the slot index runs to 2
 * and the write lands in the next player's first slot.
 *
 * ROM: 0x800DDFAC (608 bytes)
 */
#include "pp_rt.h"

void pp_prompt_box_open(s32 player, s32 mode, s32 arg2, s32 arg3, s32 arg4, s32 arg5);

void pp_prompt_box_open(s32 player, s32 mode, s32 arg2, s32 arg3, s32 arg4, s32 arg5)
{
    {
        s32 i;
        s32 j;
        s8 present;
        if (mode == 10)
            {
                pp_st_s8(0x80116DB4u, 1);
            }
        if (!pp_ld_s8(0x80116DB8u))
            {
                for (j = 0; j < 4; j++)
                    {
                        for (i = 0; i < 2; i++)
                            {
                                pp_st_s32(0x80153FD8u + (u32)j * 88u + (u32)i * 44u + 20 /*.mode*/, 0);
                                pp_st_s8(0x80153FD8u + (u32)j * 88u + (u32)i * 44u + 0 /*.busy*/, 1);
                            }
                    }
                pp_st_s8(0x80116DB8u, 1);
            }
        for (j = 0; j < 2; j++)
            {
                if (pp_ld_s32(0x80153FD8u + (u32)player * 88u + (u32)j * 44u + 20 /*.mode*/) == 0)
                    {
                        break;
                    }
            }
        pp_st_s8(0x80153FD8u + (u32)player * 88u + (u32)j * 44u + 0 /*.busy*/, 0);
        pp_st_u32(0x80153FD8u + (u32)player * 88u + (u32)j * 44u + 40 /*.deadline*/, (u32)pp_f2i_s32(3.0f * pp_ld_f32(0x8002AFB4u)) + pp_ld_u32(0x8002E8E8u + 636 /*.unk27C*/));
        pp_st_s8(0x80153FD8u + (u32)player * 88u + (u32)j * 44u + 1 /*.enabled*/, 1);
        pp_st_s8(0x80153FD8u + (u32)player * 88u + (u32)j * 44u + 2 /*.unk2*/, 0);
        pp_st_s32(0x80153FD8u + (u32)player * 88u + (u32)j * 44u + 20 /*.mode*/, mode);
        for (i = 0; i < 4; i++)
            {
                pp_st_u8(0x80153FD8u + (u32)player * 88u + (u32)j * 44u + 4 /*.primary*/ + (u32)i * 1u, (u8)(s8)pp_call_i(0x800DDF28u, "i", "in_any_enable_get", 1, pp_ai((u32)i)));
                pp_st_u8(0x80153FD8u + (u32)player * 88u + (u32)j * 44u + 8 /*.secondary*/ + (u32)i * 1u, (u8)(s8)pp_call_i(0x800DDEA4u, "i", "in_stick_dpad_get", 1, pp_ai((u32)i)));
                pp_st_u8(0x80153FD8u + (u32)player * 88u + (u32)j * 44u + 12 /*.previous*/ + (u32)i * 1u, 0);
            }
        pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)-1), pp_ai(0));
        pp_call_v(0x800C84C0u, "ii", "player_mode_set", 2, pp_ai((u32)-1), pp_ai(0));
        if (mode == 1)
            {
                pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)-1), pp_ai(1));
                pp_call_v(0x800C84C0u, "ii", "player_mode_set", 2, pp_ai((u32)-1), pp_ai(1));
            }
        else
            {
                pp_st_s8(0x80153FD8u + (u32)player * 88u + (u32)j * 44u + 3 /*.player*/, (s8)player);
                if (mode == 2)
                    {
                        pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)-1), pp_ai(1));
                        pp_call_v(0x800C84C0u, "ii", "player_mode_set", 2, pp_ai((u32)-1), pp_ai(1));
                    }
                else
                    {
                        pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)(s32)pp_ld_s8(0x80153FD8u + (u32)player * 88u + (u32)j * 44u + 3 /*.player*/)), pp_ai(1));
                        pp_call_v(0x800C84C0u, "ii", "player_mode_set", 2, pp_ai((u32)(s32)pp_ld_s8(0x80153FD8u + (u32)player * 88u + (u32)j * 44u + 3 /*.player*/)), pp_ai(1));
                    }
            }
        present = pp_ld_s8(0x80144030u + (u32)player * 772u + 6 /*.present*/);
        pp_st_s16(0x80153FD8u + (u32)player * 88u + (u32)j * 44u + 24 /*.arg*/ + 0 * 2u, (s16)arg2);
        pp_st_s8(0x80153FD8u + (u32)player * 88u + (u32)j * 44u + 16 /*.present*/, present);
        pp_st_s16(0x80153FD8u + (u32)player * 88u + (u32)j * 44u + 24 /*.arg*/ + 1 * 2u, (s16)arg3);
        pp_st_s16(0x80153FD8u + (u32)player * 88u + (u32)j * 44u + 24 /*.arg*/ + 2 * 2u, (s16)arg4);
        pp_st_s16(0x80153FD8u + (u32)player * 88u + (u32)j * 44u + 24 /*.arg*/ + 3 * 2u, (s16)arg5);
    }
}

PPRet pp_thunk_prompt_box_open(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_prompt_box_open((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i, (s32)a[5].v.i);
    return r;
}
const PPPortInfo pp_info_prompt_box_open = { "prompt_box_open", 0x800DDFACu, "iiiiii", 'v', 32, pp_thunk_prompt_box_open, 'g' };
