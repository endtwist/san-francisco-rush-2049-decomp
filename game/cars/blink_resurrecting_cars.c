/*
 * blink_resurrecting_cars — per-frame blink of cars that have just
 * respawned.
 *
 * For each of the six cars that is in the game and whose player record
 * (0x80152818 + 952 * i, byte +236) is set: while the byte at +777 is 0,
 * counts down the byte at +784. When it goes below 0, steps the blink
 * phase byte (+785): on an odd phase it resets the countdown and clears
 * bit 3 (value 8) of the car's flags word (+2004); otherwise it reloads the
 * countdown from the integer part of the difference between two floats
 * (car +1812 minus player +780): 0 or 1 gives 2, 2 or 3 gives 1, anything
 * else 0. Bit 3 is set again only while the byte at +857 is not positive.
 * If the byte at +777 is set, bit 3 is cleared.
 *
 * ROM: 0x800CFCA8 (324 bytes)
 */
#include "pp_rt.h"

void pp_blink_resurrecting_cars(void);

void pp_blink_resurrecting_cars(void)
{
    {
        u32 temp_a0;
        s16 var_v0;
        f32 new_var;
        u32 temp_f8;
        u32 temp_v1;
        for (var_v0 = 0; var_v0 < 6; var_v0++)
            {
                temp_v1 = 0x8014A250u + (u32)(var_v0 * 2056) * 1u;
                if (pp_ld_s16(temp_v1 + 1992 * 1u) != 0)
                    {
                        temp_a0 = 0x80152818u + (u32)var_v0 * 952u;
                        if ((s8)pp_ld_u8(temp_a0 + 236 /*.pad0EC*/ + 0 * 1u) != 0)
                            {
                                if ((s8)pp_ld_u8(temp_a0 + 236 /*.pad0EC*/ + 541 * 1u) == 0)
                                    {
                                        pp_st_u8(temp_a0 + 236 /*.pad0EC*/ + 548 * 1u, (u8)((s8)pp_ld_u8(temp_a0 + 236 /*.pad0EC*/ + 548 * 1u) - 1));
                                        new_var = pp_ld_f32(temp_v1 + 1812 * 1u) - pp_ld_f32(temp_a0 + 780 * 1u);
                                        if ((s8)pp_ld_u8(temp_a0 + 236 /*.pad0EC*/ + 548 * 1u) < 0)
                                            {
                                                pp_st_u8(temp_a0 + 236 /*.pad0EC*/ + 549 * 1u, (u8)((s8)pp_ld_u8(temp_a0 + 236 /*.pad0EC*/ + 549 * 1u) + 1));
                                                if ((s8)pp_ld_u8(temp_a0 + 236 /*.pad0EC*/ + 549 * 1u) & 1)
                                                    {
                                                        pp_st_u8(temp_a0 + 236 /*.pad0EC*/ + 548 * 1u, 0);
                                                        pp_st_s32(temp_v1 + 2004 * 1u, pp_ld_s32(temp_v1 + 2004 * 1u) & ~8);
                                                    }
                                                else
                                                    {
                                                        temp_f8 = (u32)pp_f2i_s32(new_var);
                                                        switch (temp_f8)
                                                            {
                                                                default:
                                                                    pp_st_u8(temp_a0 + 236 /*.pad0EC*/ + 548 * 1u, 0);
                                                                break;
                                                                case ((u32)0):
                                                                    case ((u32)1):
                                                                        pp_st_u8(temp_a0 + 236 /*.pad0EC*/ + 548 * 1u, 2);
                                                                break;
                                                                case ((u32)2):
                                                                    case ((u32)3):
                                                                        pp_st_u8(temp_a0 + 236 /*.pad0EC*/ + 548 * 1u, 1);
                                                                break;
                                                            }
                                                        if ((s8)pp_ld_u8(temp_a0 + 236 /*.pad0EC*/ + 621 * 1u) <= 0)
                                                            {
                                                                pp_st_s32(temp_v1 + 2004 * 1u, pp_ld_s32(temp_v1 + 2004 * 1u) | 8);
                                                            }
                                                    }
                                            }
                                    }
                                else
                                    {
                                        pp_st_s32(temp_v1 + 2004 * 1u, pp_ld_s32(temp_v1 + 2004 * 1u) & ~8);
                                    }
                            }
                    }
            }
    }
}

PPRet pp_thunk_blink_resurrecting_cars(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_blink_resurrecting_cars();
    return r;
}
const PPPortInfo pp_info_blink_resurrecting_cars = { "blink_resurrecting_cars", 0x800CFCA8u, "", 'v', 32, pp_thunk_blink_resurrecting_cars, 'g' };
