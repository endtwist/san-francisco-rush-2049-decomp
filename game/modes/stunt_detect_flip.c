/*
 * stunt_detect_flip — detects a flip (rotation about the car's x axis) and awards type 0 or 1.
 *
 * While the car is airborne and the x-axis angular rate is larger than the y and z rates
 * it starts tracking (detector flag 64): each frame it adds the car's angular rates to
 * the player's accumulated x, y and z totals. Tracking is cancelled when the y or z total
 * becomes too large or the car lands. When the x total is within the window around a
 * turn it awards back flip (type 0) when the x total is positive and front flip (type 1)
 * when it is negative, subtracts a turn from the x total, zeros y and z and clears
 * flag 128. The file holds a private copy of stunt_award (ROM 0x800C1B60).
 *
 * ROM: 0x800C2430 (660 bytes)  stunt_detect_flip
 * ROM: 0x800C1B60 (1188 bytes)  stunt_award
 */
#include "pp_rt.h"

static void pp_stunt_award(s32 idx, s32 code, s32 hits);
void pp_stunt_detect_flip(s32 idx);

/* NOTE: stunt_detect_flip: call to stunt_award with 2 of 3 args, missing args passed as 0 */

/* NOTE: stunt_detect_flip: call to stunt_award with 2 of 3 args, missing args passed as 0 */

/* NOTE: stunt_award.i: ROM stack slot 24(sp) of the 32-byte frame (data/romslots.txt, verified in retail code) */

static /* stunt_award @ 0x800C1B60 */
void pp_stunt_award(s32 idx, s32 code, s32 hits)
{
    PP_FRAME(_fp, 32);
    u32 _fp_rom = _fp + 0;   /* the ROM's 32-byte frame (data/romslots.txt) */
    {
        u32 p;
        p = 0x80152038u + (u32)idx * 120u;
        pp_st_s32(p + 116 /*Stunt.flag*/, 0);
        pp_st_s16(p + 0 /*Stunt.active*/, 1);
        pp_st_f32(p + 4 /*Stunt.time*/, pp_ld_f32(0x801543CCu));
        if (code != 11)
            {
                if (pp_ld_s16(p + 32 /*Stunt.cnt*/ + (u32)code * 2u) == 0 && pp_ld_s32(p + 24 /*Stunt.count*/) > 0)
                    {
                        pp_st_s32(p + 104 /*Stunt.mult*/, pp_ld_s32(p + 104 /*Stunt.mult*/) + 1);
                        pp_st_s32(p + 112 /*Stunt.s70*/, pp_ld_s32(p + 112 /*Stunt.s70*/) + 1);
                    }
                pp_st_s16(p + 32 /*Stunt.cnt*/ + (u32)code * 2u, (s16)(pp_ld_s16(p + 32 /*Stunt.cnt*/ + (u32)code * 2u) + 1));
            }
        if (code != pp_ld_s32(p + 28 /*Stunt.lastcode*/))
            {
                pp_st_s32(p + 28 /*Stunt.lastcode*/, code);
                pp_st_s32(p + 24 /*Stunt.count*/, pp_ld_s32(p + 24 /*Stunt.count*/) + 1);
            }
        switch (code)
            {
                case 0:
                    case 1:
                        case 2:
                            case 3:
                                case 4:
                                    case 7:
                                        case 8:
                                            pp_st_s32(_fp_rom + 24, 5);
                break;
                case 5:
                    case 6:
                        pp_st_s32(_fp_rom + 24, 3);
                break;
                case 9:
                    pp_st_s32(_fp_rom + 24, 5);
                break;
                case 11:
                    pp_st_s32(p + 116 /*Stunt.flag*/, 1);
                pp_st_s32(_fp_rom + 24, 0);
                break;
            }
        pp_st_s32(p + 12 /*Stunt.cur*/, pp_ld_s32(p + 12 /*Stunt.cur*/) + pp_ld_s32(_fp_rom + 24));
        pp_st_s32(p + 108 /*Stunt.prev*/, pp_ld_s32(p + 104 /*Stunt.mult*/));
        if (code == 11)
            {
                hits = 0;
                if (pp_ld_s16(p + 2 /*Stunt.done*/) == 0)
                    {
                        for (pp_st_s32(_fp_rom + 24, 0); pp_ld_s32(_fp_rom + 24) < 10; pp_st_s32(_fp_rom + 24, pp_ld_s32(_fp_rom + 24) + 1))
                            {
                                if (pp_ld_s16(p + 32 /*Stunt.cnt*/ + (u32)pp_ld_s32(_fp_rom + 24) * 2u) > 0)
                                    {
                                        hits++;
                                    }
                                ({ u32 _t7 = p + 72 /*Stunt.hist*/ + (u32)pp_ld_s32(_fp_rom + 24) * 2u; pp_st_s16(_t7, (s16)(pp_ld_s16(_t7) + pp_ld_s16(p + 32 /*Stunt.cnt*/ + (u32)pp_ld_s32(_fp_rom + 24) * 2u))); });
                            }
                        if ((pp_ld_s16(p + 32 /*Stunt.cnt*/ + 0 * 2u) != 0 || pp_ld_s16(p + 32 /*Stunt.cnt*/ + 1 * 2u) != 0 || pp_ld_s16(p + 32 /*Stunt.cnt*/ + 2 * 2u) != 0 || pp_ld_s16(p + 32 /*Stunt.cnt*/ + 3 * 2u) != 0 || pp_ld_s16(p + 32 /*Stunt.cnt*/ + 4 * 2u) != 0) && pp_ld_f32(p + 96 /*Stunt.f60*/) <= 1.0f && (hits == 1 || (hits == 2 && pp_ld_s16(p + 32 /*Stunt.cnt*/ + 9 * 2u) != 0)))
                            {
                                if (pp_ld_s16(p + 32 /*Stunt.cnt*/ + 4 * 2u) != 0)
                                    {
                                        pp_st_s8(p + 102 /*Stunt.s66*/, 11);
                                        pp_st_s32(p + 104 /*Stunt.mult*/, pp_ld_s32(p + 104 /*Stunt.mult*/) + 15);
                                    }
                                else
                                    if (pp_ld_s16(p + 32 /*Stunt.cnt*/ + 0 * 2u) != 0 || pp_ld_s16(p + 32 /*Stunt.cnt*/ + 1 * 2u) != 0)
                                        {
                                            pp_st_s32(p + 104 /*Stunt.mult*/, pp_ld_s32(p + 104 /*Stunt.mult*/) + 25);
                                            pp_st_s8(p + 102 /*Stunt.s66*/, 13);
                                        }
                                    else
                                        {
                                            pp_st_s32(p + 104 /*Stunt.mult*/, pp_ld_s32(p + 104 /*Stunt.mult*/) + 25);
                                            pp_st_s8(p + 102 /*Stunt.s66*/, 12);
                                        }
                            }
                        else
                            if (pp_ld_s16(p + 32 /*Stunt.cnt*/ + 9 * 2u) != 0 || pp_ld_s16(p + 32 /*Stunt.cnt*/ + 5 * 2u) != 0 || pp_ld_s16(p + 32 /*Stunt.cnt*/ + 0 * 2u) != 0 || pp_ld_s16(p + 32 /*Stunt.cnt*/ + 1 * 2u) != 0 || pp_ld_s16(p + 32 /*Stunt.cnt*/ + 2 * 2u) != 0 || pp_ld_s16(p + 32 /*Stunt.cnt*/ + 3 * 2u) != 0 || pp_ld_s16(p + 32 /*Stunt.cnt*/ + 4 * 2u) != 0)
                                {
                                    if (pp_ld_f32(p + 96 /*Stunt.f60*/) == 0.0f)
                                        {
                                            pp_st_s32(p + 104 /*Stunt.mult*/, pp_ld_s32(p + 104 /*Stunt.mult*/) + 7);
                                            pp_st_s8(p + 100 /*Stunt.s64*/, 1);
                                        }
                                    else
                                        if (pp_ld_f32(p + 96 /*Stunt.f60*/) <= 3.0f)
                                            {
                                                pp_st_s32(p + 104 /*Stunt.mult*/, pp_ld_s32(p + 104 /*Stunt.mult*/) + 2);
                                                pp_st_s8(p + 100 /*Stunt.s64*/, 2);
                                            }
                                }
                        if (hits >= 3)
                            {
                                pp_st_s8(p + 102 /*Stunt.s66*/, (s8)hits);
                                switch (hits)
                                    {
                                        case 3:
                                            pp_st_s32(p + 104 /*Stunt.mult*/, pp_ld_s32(p + 104 /*Stunt.mult*/) + 10);
                                        break;
                                        case 4:
                                            pp_st_s32(p + 104 /*Stunt.mult*/, pp_ld_s32(p + 104 /*Stunt.mult*/) + 20);
                                        break;
                                        case 5:
                                            pp_st_s32(p + 104 /*Stunt.mult*/, pp_ld_s32(p + 104 /*Stunt.mult*/) + 40);
                                        break;
                                        case 6:
                                            pp_st_s32(p + 104 /*Stunt.mult*/, pp_ld_s32(p + 104 /*Stunt.mult*/) + 60);
                                        break;
                                        case 7:
                                            pp_st_s32(p + 104 /*Stunt.mult*/, pp_ld_s32(p + 104 /*Stunt.mult*/) + 80);
                                        break;
                                        case 8:
                                            pp_st_s32(p + 104 /*Stunt.mult*/, pp_ld_s32(p + 104 /*Stunt.mult*/) + 100);
                                        break;
                                        case 9:
                                            pp_st_s32(p + 104 /*Stunt.mult*/, pp_ld_s32(p + 104 /*Stunt.mult*/) + 500);
                                        break;
                                        case 10:
                                            pp_st_s32(p + 104 /*Stunt.mult*/, pp_ld_s32(p + 104 /*Stunt.mult*/) + 1000);
                                        break;
                                    }
                            }
                        if (pp_ld_s32(p + 104 /*Stunt.mult*/) >= 2)
                            {
                                pp_st_s32(p + 12 /*Stunt.cur*/, pp_ld_s32(p + 12 /*Stunt.cur*/) * pp_ld_s32(p + 104 /*Stunt.mult*/));
                            }
                        pp_st_s32(p + 20 /*Stunt.total*/, pp_ld_s32(p + 20 /*Stunt.total*/) + pp_ld_s32(p + 12 /*Stunt.cur*/));
                        if (pp_ld_s32(p + 8 /*Stunt.best*/) < pp_ld_s32(p + 12 /*Stunt.cur*/))
                            {
                                pp_st_s32(p + 8 /*Stunt.best*/, pp_ld_s32(p + 12 /*Stunt.cur*/));
                            }
                    }
                pp_st_s8(p + 103 /*Stunt.s67*/, pp_ld_s8(p + 102 /*Stunt.s66*/));
                pp_st_s32(p + 16 /*Stunt.last*/, pp_ld_s32(p + 12 /*Stunt.cur*/));
                pp_st_s8(p + 101 /*Stunt.s65*/, pp_ld_s8(p + 100 /*Stunt.s64*/));
                for (pp_st_s32(_fp_rom + 24, 0); pp_ld_s32(_fp_rom + 24) < 10; pp_st_s32(_fp_rom + 24, pp_ld_s32(_fp_rom + 24) + 1))
                    {
                        pp_st_s16(p + 52 /*Stunt.prevcnt*/ + (u32)pp_ld_s32(_fp_rom + 24) * 2u, pp_ld_s16(p + 32 /*Stunt.cnt*/ + (u32)pp_ld_s32(_fp_rom + 24) * 2u));
                        pp_st_s16(p + 32 /*Stunt.cnt*/ + (u32)pp_ld_s32(_fp_rom + 24) * 2u, 0);
                    }
                pp_st_s8(p + 102 /*Stunt.s66*/, 0);
                pp_st_s8(p + 100 /*Stunt.s64*/, 0);
                pp_st_s32(p + 104 /*Stunt.mult*/, 1);
                pp_st_s32(p + 112 /*Stunt.s70*/, 0);
                pp_st_s32(p + 24 /*Stunt.count*/, 0);
                pp_st_s32(p + 12 /*Stunt.cur*/, 0);
                pp_st_f32(p + 96 /*Stunt.f60*/, 0.0f);
                pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(0x801569B8u + (u32)idx * 124u), pp_ai(0), pp_ai(124));
                pp_st_s32(0x801569B8u + (u32)idx * 124u + 0 /*Ply.flags*/, pp_ld_s32(0x801569B8u + (u32)idx * 124u + 0 /*Ply.flags*/) | 352321536);
            }
    }
}

/* stunt_detect_flip @ 0x800C2430 */
void pp_stunt_detect_flip(s32 idx)
{
    PP_FRAME(_fp, 16);
    {
        u32 p;
        u32 c;
        s32 fl;
        p = 0x801569B8u + (u32)idx * 124u;
        fl = pp_ld_s32(p + 0 /*Ply.flags*/);
        if (fl & 64)
            {
                if (pp_ld_s32(0x80156BC8u) != 0 || pp_ld_s32(0x80157238u) >= 3)
                    {
                        pp_st_s32(p + 0 /*Ply.flags*/, fl & ~64);
                    }
                else
                    {
                        c = 0x80152818u + (u32)idx * 952u;
                        pp_st_f32(p + 16 /*Ply.a10*/, pp_ld_f32(p + 16 /*Ply.a10*/) + pp_ld_f32(c + 872 /*PCar.vx*/));
                        pp_st_f32(p + 20 /*Ply.a14*/, pp_ld_f32(p + 20 /*Ply.a14*/) + pp_ld_f32(c + 876 /*PCar.vy*/));
                        pp_st_f32(p + 24 /*Ply.a18*/, pp_ld_f32(p + 24 /*Ply.a18*/) + pp_ld_f32(c + 880 /*PCar.vz*/));
                    }
                pp_st_f32(_fp + 0 + 0 * 4u, fabsf(pp_ld_f32(p + 16 /*Ply.a10*/)));
                pp_st_f32(_fp + 0 + 1 * 4u, fabsf(pp_ld_f32(p + 20 /*Ply.a14*/)));
                pp_st_f32(_fp + 0 + 2 * 4u, fabsf(pp_ld_f32(p + 24 /*Ply.a18*/)));
                if (pp_ld_f32(0x80123EECu) < pp_ld_f32(_fp + 0 + 1 * 4u) || pp_ld_f32(0x80123EECu) < pp_ld_f32(_fp + 0 + 2 * 4u))
                    {
                        pp_st_s32(p + 0 /*Ply.flags*/, pp_ld_s32(p + 0 /*Ply.flags*/) & ~64);
                        return;
                    }
                if ((pp_ld_f32(0x80123EF0u) < pp_ld_f32(_fp + 0 + 0 * 4u) && pp_ld_f32(_fp + 0 + 0 * 4u) < pp_ld_f32(0x80123EF4u)) || ((pp_ld_s32(0x80156BC8u) != 0 || pp_ld_s32(0x80157238u) > 0 || (pp_ld_s32((c = 0x80152818u + (u32)idx * 952u) + 232 /*PCar.fE8*/) & 1048576)) && pp_ld_f32(0x80123EF8u) < pp_ld_f32(_fp + 0 + 0 * 4u)))
                    {
                        pp_st_s32(p + 0 /*Ply.flags*/, pp_ld_s32(p + 0 /*Ply.flags*/) & ~128);
                        if (pp_ld_f32(p + 16 /*Ply.a10*/) > 0.0f)
                            {
                                pp_stunt_award(idx, 0, 0);
                                pp_st_f32(p + 16 /*Ply.a10*/, pp_ld_f32(p + 16 /*Ply.a10*/) + pp_ld_f32(0x80123EFCu));
                            }
                        else
                            {
                                pp_stunt_award(idx, 1, 0);
                                pp_st_f32(p + 16 /*Ply.a10*/, pp_ld_f32(p + 16 /*Ply.a10*/) + pp_ld_f32(0x80123F00u));
                            }
                        pp_st_f32(p + 24 /*Ply.a18*/, 0.0f);
                        pp_st_f32(p + 20 /*Ply.a14*/, 0.0f);
                    }
            }
        else
            if (pp_ld_s32(0x80161360u) != 0 && pp_ld_f32(0x80161388u + 1 * 4u) < pp_ld_f32(0x80161388u + 0 * 4u) && pp_ld_f32(0x80161388u + 2 * 4u) < pp_ld_f32(0x80161388u + 0 * 4u))
                {
                    pp_st_s32(p + 0 /*Ply.flags*/, fl | 64);
                    c = 0x80152818u + (u32)idx * 952u;
                    pp_st_f32(p + 16 /*Ply.a10*/, pp_ld_f32(c + 872 /*PCar.vx*/));
                    pp_st_f32(p + 20 /*Ply.a14*/, pp_ld_f32(c + 876 /*PCar.vy*/));
                    pp_st_f32(p + 24 /*Ply.a18*/, pp_ld_f32(c + 880 /*PCar.vz*/));
                }
    }
}

PPRet pp_thunk_stunt_detect_flip(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_stunt_detect_flip((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_stunt_detect_flip = { "stunt_detect_flip", 0x800C2430u, "i", 'v', 32, pp_thunk_stunt_detect_flip, 'g' };
