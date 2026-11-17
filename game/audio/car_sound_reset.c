/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_sound_reset
 *   ROM addr : 0x800D5828   size: 100 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800D5828.c (byte-matched; lock src/blob/func_800D5828.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/car_sound_reset.c (see docs/058). */
#include "pp_rt.h"

void pp_car_sound_reset(s16 arg0);

/* car_sound_reset @ 0x800D5828: mechanically ported by port.py */
void pp_car_sound_reset(s16 arg0)
{
    {
        u32 sp1C;
        u32 temp_a0;
        temp_a0 = (u32)(arg0 * 2056) * 1u + 0x8014A250u;
        if (1)
            {
                pp_st_s16(temp_a0 + 1820 * 1u, 0);
                sp1C = temp_a0;
                pp_call_v(0x800D5524u, "i", "car_sounds_stop", 1, pp_ai(temp_a0));
                pp_st_f32(temp_a0 + 2044 * 1u, 0.0f);
                pp_st_f32(temp_a0 + 2048 * 1u, 0.0f);
            }
        pp_st_f32(temp_a0 + 2052 * 1u, 0.0f);
        pp_st_f32(temp_a0 + 2040 * 1u, 0.0f);
    }
}

PPRet pp_thunk_car_sound_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_sound_reset((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_sound_reset = { "car_sound_reset", 0x800D5828u, "i", 'v', 32, pp_thunk_car_sound_reset, 'g' };
