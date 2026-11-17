/*
 * init_collision — clears a car's collision accumulators at race start.
 *
 * Takes the car. Zeroes the five float vectors at car+292, +328, +340, +352 and
 * +364 and the four 12-byte vectors at car+196, and points each of the four
 * per-wheel grid-cell words at car+928 (0x3A0) back at the track grid base
 * (word at 0x80124EEC) so the next collision lookup starts from the root.
 * Called by initialize.
 *
 * ROM: 0x800D0810 (132 bytes)
 */
#include "pp_rt.h"

void pp_init_collision(u32 p);

void pp_init_collision(u32 p)
{
    {
        s32 i;
        s32 j;
        for (i = 0; i < 3; i++)
            {
                pp_st_f32(p + 292 /*State.first*/ + (u32)i * 4u, 0.0f);
                pp_st_f32(p + 352 /*State.fourth*/ + (u32)i * 4u, 0.0f);
                pp_st_f32(p + 364 /*State.fifth*/ + (u32)i * 4u, 0.0f);
                pp_st_f32(p + 328 /*State.second*/ + (u32)i * 4u, 0.0f);
                pp_st_f32(p + 340 /*State.third*/ + (u32)i * 4u, 0.0f);
            }
        for (i = 0; i < 4; i++)
            {
                pp_st_s32(p + 928 /*State.state*/ + (u32)i * 4u, pp_ld_s32(0x80124EECu));
                j = 0;
                do
                    {
                        j++;
                        pp_st_f32(p + 196 /*State.matrix*/ + (u32)i * 12u + (u32)(j - 1) * 4u, 0.0f);
                    }
                while (j < 3);
            }
    }
}

PPRet pp_thunk_init_collision(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_init_collision(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_init_collision = { "init_collision", 0x800D0810u, "i", 'v', 32, pp_thunk_init_collision, 'g' };
