/*
 * stunt_detect_roll — detects a roll (rotation about the car's z axis) and awards type 2 or 3.
 *
 * Same method as stunt_detect_flip but for the z axis (detector flag 32): it starts when
 * the z-axis angular rate is the largest while airborne, accumulates the three rates,
 * and when the z total is within the window around a turn awards right roll (type 3)
 * for a positive total or left roll (type 2) for a negative one. The file holds a
 * private copy of stunt_award (ROM 0x800C1B60).
 *
 * ROM: 0x800C2944 (668 bytes)  stunt_detect_roll
 * ROM: 0x800C1B60 (1188 bytes)  stunt_award
 */
#include "pp_rt.h"

static void pp_stunt_award(s32 idx, s32 code, s32 hits);
void pp_stunt_detect_roll(s32 idx);

/* NOTE: stunt_detect_roll: call to stunt_award with 2 of 3 args, missing args passed as 0 */

/* NOTE: stunt_detect_roll: call to stunt_award with 2 of 3 args, missing args passed as 0 */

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

/* stunt_detect_roll @ 0x800C2944 */
void pp_stunt_detect_roll(s32 idx)
{
    PP_FRAME(_fp, 16);
    {
        u32 p;
        u32 c;
        s32 fl;
        p = 0x801569B8u + (u32)idx * 124u;
        fl = pp_ld_s32(p + 0 /*Ply.flags*/);
        if (fl & 32)
            {
                if (pp_ld_s32(0x80156CE4u) != 0 || pp_ld_s32(0x80157238u) >= 3)
                    {
                        pp_st_s32(p + 0 /*Ply.flags*/, fl & ~32);
                    }
                else
                    {
                        c = 0x80152818u + (u32)idx * 952u;
                        pp_st_f32(p + 4 /*Ply.a04*/, pp_ld_f32(p + 4 /*Ply.a04*/) + pp_ld_f32(c + 872 /*PCar.vx*/));
                        pp_st_f32(p + 8 /*Ply.a08*/, pp_ld_f32(p + 8 /*Ply.a08*/) + pp_ld_f32(c + 876 /*PCar.vy*/));
                        pp_st_f32(p + 12 /*Ply.a0C*/, pp_ld_f32(p + 12 /*Ply.a0C*/) + pp_ld_f32(c + 880 /*PCar.vz*/));
                    }
                pp_st_f32(_fp + 0 + 0 * 4u, fabsf(pp_ld_f32(p + 4 /*Ply.a04*/)));
                pp_st_f32(_fp + 0 + 1 * 4u, fabsf(pp_ld_f32(p + 8 /*Ply.a08*/)));
                pp_st_f32(_fp + 0 + 2 * 4u, fabsf(pp_ld_f32(p + 12 /*Ply.a0C*/)));
                if (pp_ld_f32(0x80123F1Cu) < pp_ld_f32(_fp + 0 + 0 * 4u) || pp_ld_f32(0x80123F20u) < pp_ld_f32(_fp + 0 + 1 * 4u))
                    {
                        pp_st_s32(p + 0 /*Ply.flags*/, pp_ld_s32(p + 0 /*Ply.flags*/) & ~32);
                        return;
                    }
                if ((pp_ld_f32(0x80123F24u) < pp_ld_f32(_fp + 0 + 2 * 4u) && pp_ld_f32(_fp + 0 + 2 * 4u) < pp_ld_f32(0x80123F28u)) || ((pp_ld_s32(0x80156CE4u) != 0 || pp_ld_s32(0x80157238u) > 0 || (pp_ld_s32(0x80152818u + (u32)idx * 952u + 232 /*PCar.fE8*/) & 1048576)) && pp_ld_f32(0x80123F2Cu) < pp_ld_f32(_fp + 0 + 2 * 4u)))
                    {
                        pp_st_s32(p + 0 /*Ply.flags*/, pp_ld_s32(p + 0 /*Ply.flags*/) & ~128);
                        if (pp_ld_f32(p + 12 /*Ply.a0C*/) > 0.0f)
                            {
                                pp_stunt_award(idx, 3, 0);
                                pp_st_f32(p + 12 /*Ply.a0C*/, pp_ld_f32(p + 12 /*Ply.a0C*/) + pp_ld_f32(0x80123F30u));
                            }
                        else
                            {
                                pp_stunt_award(idx, 2, 0);
                                pp_st_f32(p + 12 /*Ply.a0C*/, pp_ld_f32(p + 12 /*Ply.a0C*/) + pp_ld_f32(0x80123F34u));
                            }
                        pp_st_f32(p + 8 /*Ply.a08*/, 0.0f);
                        pp_st_f32(p + 4 /*Ply.a04*/, 0.0f);
                    }
            }
        else
            if (pp_ld_s32(0x80161360u) != 0 && pp_ld_f32(0x80161388u + 1 * 4u) < pp_ld_f32(0x80161388u + 2 * 4u) && pp_ld_f32(0x80161388u + 0 * 4u) < pp_ld_f32(0x80161388u + 2 * 4u))
                {
                    pp_st_s32(p + 0 /*Ply.flags*/, fl | 32);
                    c = 0x80152818u + (u32)idx * 952u;
                    pp_st_f32(p + 4 /*Ply.a04*/, pp_ld_f32(c + 872 /*PCar.vx*/));
                    pp_st_f32(p + 8 /*Ply.a08*/, pp_ld_f32(c + 876 /*PCar.vy*/));
                    pp_st_f32(p + 12 /*Ply.a0C*/, pp_ld_f32(c + 880 /*PCar.vz*/));
                }
    }
}

PPRet pp_thunk_stunt_detect_roll(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_stunt_detect_roll((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_stunt_detect_roll = { "stunt_detect_roll", 0x800C2944u, "i", 'v', 32, pp_thunk_stunt_detect_roll, 'g' };
