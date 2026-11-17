/*
 * car_sound_reset — silences a car's sounds and clears its sound state.
 *
 * Takes a car index into the 2056-byte car records at 0x8014A250. Clears the
 * halfword at +1820, calls car_sounds_stop on the car, and zeroes the four
 * floats at +2040, +2044, +2048 and +2052.
 *
 * ROM: 0x800D5828 (100 bytes)
 */
#include "pp_rt.h"

void pp_car_sound_reset(s16 arg0);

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
