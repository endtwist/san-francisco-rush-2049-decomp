/*
 * car_sounds_stop — stops every sound layer of a car and clears its handles.
 *
 * Only acts if the slot's ready byte (0x8010FFC4) is set; it clears that byte
 * and sets the slot's update toggle (0x8010FFCC) to 1 for even slots. The two
 * engine layers, the fourth record of the sound set (0x80140420 + slot*84) and
 * the wheel layer (0x80140640) are stopped if they hold a handle, with
 * voice_release for positioned voices or snd_free for sound mode 2 (+1996), and
 * reset by snd_layer_state_init. For mode 2 cars it also frees the three
 * layers at 0x801406C0 and the handles at 0x80140AE0, 0x801407E0 and 0x801407C0
 * (each set to -1), and clears the halfword 0x80140A08 and the float 0x80140B10
 * of that slot.
 *
 * The static helper (ROM 0x800D54E0) does the stop and reset of one layer.
 *
 * ROM: 0x800D5524 (628 bytes)  car_sounds_stop
 */
#include "pp_rt.h"

static void pp_player_conditional_check(u32 rec, s32 arg1);
void pp_car_sounds_stop(u32 m);

static
void pp_player_conditional_check(u32 rec, s32 arg1)
{
    {
        if (arg1 != 0)
            {
                pp_call_v(0x800BF024u, "i", "voice_release", 1, pp_ai((u32)pp_ld_s32(rec + 0 /*.handle*/)));
            }
        else
            {
                pp_call_v(0x80091C04u, "i", "snd_free", 1, pp_ai((u32)pp_ld_s32(rec + 0 /*.handle*/)));
            }
        pp_call_v(0x800D54BCu, "i", "snd_layer_state_init", 1, pp_ai(rec));
    }
}

void pp_car_sounds_stop(u32 m)
{
    {
        s32 slot = pp_ld_s16(m + 1990 /*.slot*/);
        s32 i;
        if (pp_ld_s8(0x8010FFC4u + (u32)slot * 1u))
            {
                pp_st_s8(0x8010FFC4u + (u32)slot * 1u, 0);
                pp_st_s8(0x8010FFCCu + (u32)slot * 1u, (s8)((slot & 1) == 0));
                for (i = 0; i < 2; i++)
                    {
                        if (i)
                            {
                            }
                        if (pp_ld_s32(0x80140420u + (u32)slot * 84u + 4 /*.rec*/ + (u32)i * 20u + 0 /*.handle*/) != -1)
                            {
                                pp_player_conditional_check(0x80140420u + (u32)slot * 84u + 4 /*.rec*/ + (u32)i * 20u, pp_ld_s8(m + 1996 /*.unk7CC*/) != 2);
                            }
                    }
                if (pp_ld_s32(0x80140420u + (u32)slot * 84u + 4 /*.rec*/ + 3 * 20u + 0 /*.handle*/) != -1)
                    {
                        pp_player_conditional_check(0x80140420u + (u32)slot * 84u + 4 /*.rec*/ + 3 * 20u, pp_ld_s8(m + 1996 /*.unk7CC*/) != 2);
                    }
                pp_player_conditional_check(0x80140640u + (u32)slot * 20u, pp_ld_s8(m + 1996 /*.unk7CC*/) != 2);
                if (pp_ld_s8(m + 1996 /*.unk7CC*/) == 2)
                    {
                        pp_player_conditional_check(0x801406C0u + (u32)slot * 60u + 0 * 20u, 0);
                        pp_player_conditional_check(0x801406C0u + (u32)slot * 60u + 1 * 20u, 0);
                        pp_player_conditional_check(0x801406C0u + (u32)slot * 60u + 2 * 20u, 0);
                        pp_call_v(0x80091C04u, "i", "snd_free", 1, pp_ai((u32)pp_ld_s32(0x80140AE0u + (u32)slot * 4u)));
                        pp_st_s32(0x80140AE0u + (u32)slot * 4u, -1);
                        pp_st_s16(0x80140A08u + (u32)slot * 2u, 0);
                        pp_st_f32(0x80140B10u + (u32)slot * 4u, 0.0f);
                        pp_call_v(0x80091C04u, "i", "snd_free", 1, pp_ai((u32)pp_ld_s32(0x801407E0u + (u32)slot * 4u)));
                        pp_st_s32(0x801407E0u + (u32)slot * 4u, -1);
                        pp_call_v(0x80091C04u, "i", "snd_free", 1, pp_ai((u32)pp_ld_s32(0x801407C0u + (u32)slot * 4u)));
                        pp_st_s32(0x801407C0u + (u32)slot * 4u, -1);
                    }
            }
    }
}

PPRet pp_thunk_car_sounds_stop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_sounds_stop(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_sounds_stop = { "car_sounds_stop", 0x800D5524u, "i", 'v', 32, pp_thunk_car_sounds_stop, 'g' };
