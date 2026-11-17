/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : race_stunt_frame
 *   ROM addr : 0x800C2BE0   size: 2456 bytes   image: game (0x80086A50)
 *   subsystem: modes
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_camera_scene_manager/group.c (byte-matched; lock src/blob/groups/frontier_camera_scene_manager/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/race/race_stunt_frame.c (see docs/058). */
#include "pp_rt.h"

static void pp_stunt_award(s32 idx, s32 code, s32 hits);
static void pp_stunt_detect_flip(s32 idx);
static void pp_stunt_detect_spin(s32 idx);
static void pp_stunt_detect_roll(s32 idx);
static void pp_stunt_detect_wheelie(s32 idx);
static void pp_stunt_detect_endo(s32 idx);
static void pp_func_800C2418(s32 idx);
static void pp_func_800C2420(s32 idx);
static void pp_func_800C2428(s32 idx);
void pp_race_stunt_frame(void);

/* NOTE: race_stunt_frame: call to stunt_award with 2 of 3 args, missing args passed as 0 */

/* NOTE: func_800C2428: call to stunt_award with 2 of 3 args, missing args passed as 0 */

/* NOTE: func_800C2420: call to stunt_award with 2 of 3 args, missing args passed as 0 */

/* NOTE: func_800C2418: call to stunt_award with 2 of 3 args, missing args passed as 0 */

/* NOTE: stunt_detect_endo: call to stunt_award with 2 of 3 args, missing args passed as 0 */

/* NOTE: stunt_detect_wheelie: call to stunt_award with 2 of 3 args, missing args passed as 0 */

/* NOTE: stunt_detect_roll: call to stunt_award with 2 of 3 args, missing args passed as 0 */

/* NOTE: stunt_detect_roll: call to stunt_award with 2 of 3 args, missing args passed as 0 */

/* NOTE: stunt_detect_spin: call to stunt_award with 2 of 3 args, missing args passed as 0 */

/* NOTE: stunt_detect_flip: call to stunt_award with 2 of 3 args, missing args passed as 0 */

/* NOTE: stunt_detect_flip: call to stunt_award with 2 of 3 args, missing args passed as 0 */

/* NOTE: stunt_award.i: ROM stack slot 24(sp) of the 32-byte frame (data/romslots.txt, verified in retail code) */

static /* stunt_award @ 0x800C1B60: mechanically ported by port.py */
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

static /* stunt_detect_flip @ 0x800C2430: mechanically ported by port.py */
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

static /* stunt_detect_spin @ 0x800C26C4: mechanically ported by port.py */
void pp_stunt_detect_spin(s32 idx)
{
    PP_FRAME(_fp, 16);
    {
        u32 p;
        u32 c;
        f32 d;
        s32 fl;
        p = 0x801569B8u + (u32)idx * 124u;
        fl = pp_ld_s32(p + 0 /*Ply.flags*/);
        if (fl & 16)
            {
                if (pp_ld_s32(0x80156BD8u) != 0 || pp_ld_s32(0x80157238u) >= 3)
                    {
                        pp_st_s32(p + 0 /*Ply.flags*/, fl & ~16);
                    }
                else
                    {
                        c = 0x80152818u + (u32)idx * 952u;
                        pp_st_f32(p + 28 /*Ply.a1C*/, pp_ld_f32(p + 28 /*Ply.a1C*/) + pp_ld_f32(c + 872 /*PCar.vx*/));
                        pp_st_f32(p + 32 /*Ply.a20*/, pp_ld_f32(p + 32 /*Ply.a20*/) + pp_ld_f32(c + 876 /*PCar.vy*/));
                        pp_st_f32(p + 36 /*Ply.a24*/, pp_ld_f32(p + 36 /*Ply.a24*/) + pp_ld_f32(c + 880 /*PCar.vz*/));
                    }
                pp_st_f32(_fp + 0 + 0 * 4u, fabsf(pp_ld_f32(p + 28 /*Ply.a1C*/)));
                pp_st_f32(_fp + 0 + 1 * 4u, fabsf(pp_ld_f32(p + 32 /*Ply.a20*/)));
                pp_st_f32(_fp + 0 + 2 * 4u, fabsf(pp_ld_f32(p + 36 /*Ply.a24*/)));
                if (pp_ld_f32(0x80123F04u) < pp_ld_f32(_fp + 0 + 0 * 4u) || pp_ld_f32(0x80123F04u) < pp_ld_f32(_fp + 0 + 2 * 4u))
                    {
                        pp_st_s32(p + 0 /*Ply.flags*/, pp_ld_s32(p + 0 /*Ply.flags*/) & ~16);
                        return;
                    }
                if ((pp_ld_f32(0x80123F08u) < pp_ld_f32(_fp + 0 + 1 * 4u) && pp_ld_f32(_fp + 0 + 1 * 4u) < pp_ld_f32(0x80123F0Cu)) || ((pp_ld_s32(0x80156BD8u) != 0 || pp_ld_s32(0x80157238u) > 0 || (pp_ld_s32((c = 0x80152818u + (u32)idx * 952u) + 232 /*PCar.fE8*/) & 1048576)) && pp_ld_f32(0x80123F10u) < pp_ld_f32(_fp + 0 + 1 * 4u)))
                    {
                        pp_st_s32(p + 0 /*Ply.flags*/, pp_ld_s32(p + 0 /*Ply.flags*/) & ~128);
                        pp_stunt_award(idx, 4, 0);
                        d = pp_ld_f32(p + 32 /*Ply.a20*/) > 0.0f ? pp_ld_f32(0x80123F14u) : pp_ld_f32(0x80123F18u);
                        pp_st_f32(p + 36 /*Ply.a24*/, 0.0f);
                        pp_st_f32(p + 28 /*Ply.a1C*/, 0.0f);
                        pp_st_f32(p + 32 /*Ply.a20*/, pp_ld_f32(p + 32 /*Ply.a20*/) + d);
                    }
            }
        else
            if (pp_ld_s32(0x80161360u) != 0 && pp_ld_f32(0x80161388u + 0 * 4u) < pp_ld_f32(0x80161388u + 1 * 4u) && pp_ld_f32(0x80161388u + 2 * 4u) < pp_ld_f32(0x80161388u + 1 * 4u))
                {
                    pp_st_s32(p + 0 /*Ply.flags*/, fl | 16);
                    c = 0x80152818u + (u32)idx * 952u;
                    pp_st_f32(p + 28 /*Ply.a1C*/, pp_ld_f32(c + 872 /*PCar.vx*/));
                    pp_st_f32(p + 32 /*Ply.a20*/, pp_ld_f32(c + 876 /*PCar.vy*/));
                    pp_st_f32(p + 36 /*Ply.a24*/, pp_ld_f32(c + 880 /*PCar.vz*/));
                }
    }
}

static /* stunt_detect_roll @ 0x800C2944: mechanically ported by port.py */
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

static /* stunt_detect_wheelie @ 0x800C2004: mechanically ported by port.py */
void pp_stunt_detect_wheelie(s32 idx)
{
    {
        u32 p;
        u32 h;
        s32 fl;
        f32 r;
        f32 dt;
        f32 zero;
        p = 0x801569B8u + (u32)idx * 124u;
        h = 0x8014A250u + (u32)idx * 2056u;
        fl = pp_ld_s32(p + 0 /*Ply.flags*/);
        if (fl & 4)
            {
                if (pp_ld_s32(0x80157238u) >= 3 || pp_ld_s32(0x8015F730u) > 0 || pp_ld_f32(h + 1524 /*HudRec.f5F4*/) > 0.75f || pp_ld_f32(h + 1528 /*HudRec.f5F8*/) > 0.75f || pp_ld_f32(h + 1516 /*HudRec.f5EC*/) < 1.0f || pp_ld_f32(h + 1520 /*HudRec.f5F0*/) < 1.0f)
                    {
                        pp_st_s32(p + 0 /*Ply.flags*/, fl & ~4);
                        pp_st_f32(p + 80 /*Ply.t50*/, pp_ld_f32(0x801543CCu));
                        r = pp_ld_f32(p + 80 /*Ply.t50*/) - pp_ld_f32(p + 76 /*Ply.t4C*/);
                        if (r > 0.25f)
                            {
                                r = r - 0.25f;
                                while (r > 0.0f)
                                    {
                                        pp_stunt_award(idx, 7, 0);
                                        r = r - 0.15f;
                                    }
                            }
                    }
            }
        else
            if ((pp_ld_s32(0x80157238u) == 2 && pp_ld_s32(0x8015F728u) == 2) || ((pp_ld_f32(h + 1524 /*HudRec.f5F4*/) < 0.75f || pp_ld_f32(h + 1528 /*HudRec.f5F8*/) < 0.75f) && pp_ld_f32(h + 1516 /*HudRec.f5EC*/) > 2.5f && pp_ld_f32(h + 1520 /*HudRec.f5F0*/) > 2.5f))
                {
                    pp_st_s32(p + 0 /*Ply.flags*/, fl | 4);
                    pp_st_f32(p + 76 /*Ply.t4C*/, pp_ld_f32(0x801543CCu));
                    pp_st_f32(p + 80 /*Ply.t50*/, -1.0f);
                }
    }
}

static /* stunt_detect_endo @ 0x800C220C: mechanically ported by port.py */
void pp_stunt_detect_endo(s32 idx)
{
    {
        u32 p;
        u32 h;
        s32 fl;
        f32 r;
        f32 dt;
        f32 zero;
        p = 0x801569B8u + (u32)idx * 124u;
        h = 0x8014A250u + (u32)idx * 2056u;
        fl = pp_ld_s32(p + 0 /*Ply.flags*/);
        if (fl & 2)
            {
                if (pp_ld_s32(0x80157238u) >= 3 || pp_ld_s32(0x8015F728u) > 0 || pp_ld_f32(h + 1516 /*HudRec.f5EC*/) > 0.75f || pp_ld_f32(h + 1520 /*HudRec.f5F0*/) > 0.75f || pp_ld_f32(h + 1524 /*HudRec.f5F4*/) < 1.0f || pp_ld_f32(h + 1528 /*HudRec.f5F8*/) < 1.0f)
                    {
                        pp_st_s32(p + 0 /*Ply.flags*/, fl & ~2);
                        pp_st_f32(p + 72 /*Ply.t48*/, pp_ld_f32(0x801543CCu));
                        r = pp_ld_f32(p + 72 /*Ply.t48*/) - pp_ld_f32(p + 68 /*Ply.t44*/);
                        if (r > 0.25f)
                            {
                                r = r - 0.25f;
                                while (r > 0.0f)
                                    {
                                        pp_stunt_award(idx, 8, 0);
                                        r = r - 0.15f;
                                    }
                            }
                    }
            }
        else
            if ((pp_ld_s32(0x80157238u) == 2 && pp_ld_s32(0x8015F730u) == 2) || ((pp_ld_f32(h + 1516 /*HudRec.f5EC*/) < 0.75f || pp_ld_f32(h + 1520 /*HudRec.f5F0*/) < 0.75f) && pp_ld_f32(h + 1524 /*HudRec.f5F4*/) > 2.5f) || pp_ld_f32(h + 1528 /*HudRec.f5F8*/) > 2.5f)
                {
                    pp_st_s32(p + 0 /*Ply.flags*/, fl | 2);
                    pp_st_f32(p + 68 /*Ply.t44*/, pp_ld_f32(0x801543CCu));
                    pp_st_f32(p + 72 /*Ply.t48*/, -1.0f);
                }
    }
}

static /* func_800C2418 @ 0x800C2418: mechanically ported by port.py */
void pp_func_800C2418(s32 idx)
{
    {
        u32 p;
        f32 r;
        p = 0x801569B8u + (u32)idx * 124u;
        if (pp_ld_s32(p + 0 /*Ply.flags*/) & 1)
            {
                if (pp_ld_s32(0x80157238u) >= 3 || pp_ld_s32(0x80157238u) < 2)
                    {
                        pp_st_f32(p + 64 /*Ply.t40*/, pp_ld_f32(0x801543CCu));
                        r = pp_ld_f32(p + 64 /*Ply.t40*/) - pp_ld_f32(p + 60 /*Ply.t3C*/);
                        pp_st_s32(p + 0 /*Ply.flags*/, pp_ld_s32(p + 0 /*Ply.flags*/) & ~1);
                        if (r > 0.25f)
                            {
                                r = r - 0.25f;
                                while (r > 0.0f)
                                    {
                                        pp_stunt_award(idx, 6, 0);
                                        r = r - 0.15f;
                                    }
                            }
                    }
            }
        else
            if (pp_ld_s32(0x80157238u) == 2 && (pp_ld_s32(0x8015B248u) == 2 || pp_ld_s32(0x8015B258u) == 2))
                {
                    pp_st_s32(p + 0 /*Ply.flags*/, pp_ld_s32(p + 0 /*Ply.flags*/) | 1);
                    pp_st_f32(p + 64 /*Ply.t40*/, -1.0f);
                    pp_st_f32(p + 60 /*Ply.t3C*/, pp_ld_f32(0x801543CCu));
                }
    }
}

static /* func_800C2420 @ 0x800C2420: mechanically ported by port.py */
void pp_func_800C2420(s32 idx)
{
    {
        u32 p;
        f32 r;
        p = 0x801569B8u + (u32)idx * 124u;
        if (pp_ld_s32(p + 0 /*Ply.flags*/) & 256)
            {
                if (pp_ld_s32(0x80157238u) > 0 || (pp_ld_s32(0x80152818u + (u32)idx * 952u + 232 /*PCar.fE8*/) & 1048576))
                    {
                        pp_st_f32(p + 56 /*Ply.t38*/, pp_ld_f32(0x801543CCu));
                        r = pp_ld_f32(p + 56 /*Ply.t38*/) - pp_ld_f32(p + 52 /*Ply.t34*/);
                        pp_st_s32(p + 0 /*Ply.flags*/, pp_ld_s32(p + 0 /*Ply.flags*/) & ~256);
                        while (r > 5.0f)
                            {
                                pp_stunt_award(idx, 9, 0);
                                r = r - 1.0f;
                            }
                    }
            }
        else
            if (pp_ld_s32(0x80157238u) == 0)
                {
                    pp_st_s32(p + 0 /*Ply.flags*/, pp_ld_s32(p + 0 /*Ply.flags*/) | 256);
                    pp_st_f32(p + 56 /*Ply.t38*/, -1.0f);
                    pp_st_f32(p + 52 /*Ply.t34*/, pp_ld_f32(0x801543CCu));
                }
    }
}

static /* func_800C2428 @ 0x800C2428: mechanically ported by port.py */
void pp_func_800C2428(s32 idx)
{
    {
        u32 p;
        u32 c;
        s32 n;
        f32 s;
        p = 0x801569B8u + (u32)idx * 124u;
        c = 0x80152818u + (u32)idx * 952u;
        if (pp_ld_s32(p + 0 /*Ply.flags*/) & 128)
            {
                n = 0;
                if (pp_ld_s32(0x80157238u) >= 3)
                    {
                        pp_st_s32(p + 0 /*Ply.flags*/, pp_ld_s32(p + 0 /*Ply.flags*/) & ~128);
                    }
                else
                    if (pp_ld_s32(0x80157238u) == 0)
                        {
                            ({ u32 _t2 = p + 40 /*Ply.a28*/; pp_st_f32(_t2, pp_ld_f32(_t2) + fabsf(pp_ld_f32(c + 872 /*PCar.vx*/))); });
                            ({ u32 _t3 = p + 44 /*Ply.a2C*/; pp_st_f32(_t3, pp_ld_f32(_t3) + fabsf(pp_ld_f32(c + 876 /*PCar.vy*/))); });
                            ({ u32 _t4 = p + 48 /*Ply.a30*/; pp_st_f32(_t4, pp_ld_f32(_t4) + fabsf(pp_ld_f32(c + 880 /*PCar.vz*/))); });
                        }
                if (0.4712389f < pp_ld_f32(p + 40 /*Ply.a28*/))
                    {
                        n = 1;
                    }
                if (0.4712389f < pp_ld_f32(p + 44 /*Ply.a2C*/))
                    {
                        n++;
                    }
                if (0.4712389f < pp_ld_f32(p + 48 /*Ply.a30*/))
                    {
                        n++;
                    }
                if (n >= 2 && 3.1415927f <= (s = pp_ld_f32(p + 48 /*Ply.a30*/) + (pp_ld_f32(p + 40 /*Ply.a28*/) + pp_ld_f32(p + 44 /*Ply.a2C*/))))
                    {
                        pp_st_s32(p + 0 /*Ply.flags*/, pp_ld_s32(p + 0 /*Ply.flags*/) & ~112);
                        pp_stunt_award(idx, 5, 0);
                        pp_st_f32(p + 40 /*Ply.a28*/, 0.0f);
                        pp_st_f32(p + 44 /*Ply.a2C*/, 0.0f);
                        pp_st_f32(p + 48 /*Ply.a30*/, 0.0f);
                    }
            }
        else
            if (pp_ld_s32(0x80161360u) != 0)
                {
                    pp_st_s32(p + 0 /*Ply.flags*/, pp_ld_s32(p + 0 /*Ply.flags*/) | 128);
                    pp_st_f32(p + 40 /*Ply.a28*/, fabsf(pp_ld_f32(c + 872 /*PCar.vx*/)));
                    pp_st_f32(p + 44 /*Ply.a2C*/, fabsf(pp_ld_f32(c + 876 /*PCar.vy*/)));
                    pp_st_f32(p + 48 /*Ply.a30*/, fabsf(pp_ld_f32(c + 880 /*PCar.vz*/)));
                }
    }
}

/* race_stunt_frame @ 0x800C2BE0: mechanically ported by port.py */
void pp_race_stunt_frame(void)
{
    {
        u32 ply;
        u32 car;
        u32 hud;
        s32 i;
        s32 ok;
        u32 pdt;
        pdt = 0x8002EB94u;
        if (pp_ld_s8(0x8013FECBu) != 0)
            {
                ok = 1;
                for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
                    {
                        if (pp_ld_s32(0x801569B8u + (u32)i * 124u + 0 /*Ply.flags*/) & 503)
                            {
                                pp_st_f32(0x8016139Cu, 0.0f);
                                ok = 0;
                            }
                    }
                if (ok != 0)
                    {
                        pp_st_f32(0x8016139Cu, pp_ld_f32(0x8016139Cu) + pp_ld_f32(pdt));
                        if (2.69f <= pp_ld_f32(0x8016139Cu))
                            {
                                pp_st_s32(0x80152738u, 1);
                            }
                    }
            }
        for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
            {
                ply = 0x801569B8u + (u32)i * 124u;
                car = 0x80152818u + (u32)i * 952u;
                hud = 0x8014A250u + (u32)i * 2056u;
                if ((pp_ld_s32(ply + 0 /*Ply.flags*/) & 496) && pp_ld_s16(hud + 1016 /*HudRec.f3F8*/) != 0)
                    {
                        pp_st_f32(0x80152038u + (u32)i * 120u + 96 /*Stunt.f60*/, pp_ld_f32(0x80152038u + (u32)i * 120u + 96 /*Stunt.f60*/) + pp_ld_f32(pdt));
                    }
                if (((u32)pp_ld_s32(ply + 0 /*Ply.flags*/) & 3230662655u) && (pp_ld_s8(car + 856 /*PCar.f358*/) != 0 || pp_ld_s16(hud + 1732 /*HudRec.f6C4*/) != -1))
                    {
                        pp_st_s32(ply + 0 /*Ply.flags*/, 352321536);
                    }
                else
                    {
                        pp_st_s32(0x80157238u, pp_st_s32(0x8015B248u, pp_st_s32(0x8015B258u, pp_st_s32(0x8015F730u, pp_st_s32(0x8015F728u, 0)))));
                        if (pp_ld_u16(hud + 1564 /*HudRec.s61C*/) != 8)
                            {
                                pp_st_s32(0x80157238u, pp_ld_s32(0x80157238u) + 1);
                                pp_st_s32(0x8015B248u, pp_ld_s32(0x8015B248u) + 1);
                                pp_st_s32(0x8015F730u, pp_ld_s32(0x8015F730u) + 1);
                            }
                        if (pp_ld_u16(hud + 1566 /*HudRec.s61E*/) != 8)
                            {
                                pp_st_s32(0x80157238u, pp_ld_s32(0x80157238u) + 1);
                                pp_st_s32(0x8015B258u, pp_ld_s32(0x8015B258u) + 1);
                                pp_st_s32(0x8015F730u, pp_ld_s32(0x8015F730u) + 1);
                            }
                        if (pp_ld_u16(hud + 1568 /*HudRec.s620*/) != 8)
                            {
                                pp_st_s32(0x80157238u, pp_ld_s32(0x80157238u) + 1);
                                pp_st_s32(0x8015B248u, pp_ld_s32(0x8015B248u) + 1);
                                pp_st_s32(0x8015F728u, pp_ld_s32(0x8015F728u) + 1);
                            }
                        if (pp_ld_u16(hud + 1570 /*HudRec.s622*/) != 8)
                            {
                                pp_st_s32(0x80157238u, pp_ld_s32(0x80157238u) + 1);
                                pp_st_s32(0x8015B258u, pp_ld_s32(0x8015B258u) + 1);
                                pp_st_s32(0x8015F728u, pp_ld_s32(0x8015F728u) + 1);
                            }
                        pp_st_s32(0x80161360u, pp_ld_s32(0x80157238u) < 3 && pp_ld_s8(car + 856 /*PCar.f358*/) == 0 && pp_ld_s16(hud + 1732 /*HudRec.f6C4*/) == -1);
                        pp_st_f32(0x80161388u + 0 * 4u, fabsf(pp_ld_f32(car + 872 /*PCar.vx*/)));
                        pp_st_f32(0x80161388u + 1 * 4u, fabsf(pp_ld_f32(car + 876 /*PCar.vy*/)));
                        pp_st_f32(0x80161388u + 2 * 4u, fabsf(pp_ld_f32(car + 880 /*PCar.vz*/)));
                        pp_st_s32(0x80156BC8u, pp_st_s32(0x80156BD8u, pp_st_s32(0x80156CE4u, 0)));
                        if ((pp_ld_s32(ply + 0 /*Ply.flags*/) & 16777216) && pp_ld_f32(car + 872 /*PCar.vx*/) < 0.0f)
                            {
                                pp_st_s32(ply + 0 /*Ply.flags*/, (s32)((u32)pp_ld_s32(ply + 0 /*Ply.flags*/) & 4278190079u));
                                pp_st_s32(ply + 0 /*Ply.flags*/, pp_ld_s32(ply + 0 /*Ply.flags*/) | 33554432);
                                pp_st_s32(0x80156BC8u, 1);
                            }
                        else
                            if (pp_ld_s32(ply + 0 /*Ply.flags*/) & 33554432)
                                {
                                    if (pp_ld_f32(car + 872 /*PCar.vx*/) >= 0.0f)
                                        {
                                            pp_st_s32(ply + 0 /*Ply.flags*/, (s32)((u32)pp_ld_s32(ply + 0 /*Ply.flags*/) & 4261412863u));
                                            pp_st_s32(ply + 0 /*Ply.flags*/, pp_ld_s32(ply + 0 /*Ply.flags*/) | 16777216);
                                            pp_st_s32(0x80156BC8u, 1);
                                        }
                                }
                        if ((pp_ld_s32(ply + 0 /*Ply.flags*/) & 67108864) && pp_ld_f32(car + 876 /*PCar.vy*/) < 0.0f)
                            {
                                pp_st_s32(ply + 0 /*Ply.flags*/, (s32)((u32)pp_ld_s32(ply + 0 /*Ply.flags*/) & 4227858431u));
                                pp_st_s32(ply + 0 /*Ply.flags*/, pp_ld_s32(ply + 0 /*Ply.flags*/) | 134217728);
                                pp_st_s32(0x80156BD8u, 1);
                            }
                        else
                            if (pp_ld_s32(ply + 0 /*Ply.flags*/) & 134217728)
                                {
                                    if (pp_ld_f32(car + 876 /*PCar.vy*/) >= 0.0f)
                                        {
                                            pp_st_s32(ply + 0 /*Ply.flags*/, (s32)((u32)pp_ld_s32(ply + 0 /*Ply.flags*/) & 4160749567u));
                                            pp_st_s32(ply + 0 /*Ply.flags*/, pp_ld_s32(ply + 0 /*Ply.flags*/) | 67108864);
                                            pp_st_s32(0x80156BD8u, 1);
                                        }
                                }
                        if ((pp_ld_s32(ply + 0 /*Ply.flags*/) & 268435456) && pp_ld_f32(car + 880 /*PCar.vz*/) < 0.0f)
                            {
                                pp_st_s32(ply + 0 /*Ply.flags*/, (s32)((u32)pp_ld_s32(ply + 0 /*Ply.flags*/) & 4026531839u));
                                pp_st_s32(ply + 0 /*Ply.flags*/, pp_ld_s32(ply + 0 /*Ply.flags*/) | 536870912);
                                pp_st_s32(0x80156CE4u, 1);
                            }
                        else
                            if (pp_ld_s32(ply + 0 /*Ply.flags*/) & 536870912)
                                {
                                    if (pp_ld_f32(car + 880 /*PCar.vz*/) >= 0.0f)
                                        {
                                            pp_st_s32(ply + 0 /*Ply.flags*/, (s32)((u32)pp_ld_s32(ply + 0 /*Ply.flags*/) & 3758096383u));
                                            pp_st_s32(ply + 0 /*Ply.flags*/, pp_ld_s32(ply + 0 /*Ply.flags*/) | 268435456);
                                            pp_st_s32(0x80156CE4u, 1);
                                        }
                                }
                        pp_stunt_detect_roll(i);
                        pp_stunt_detect_spin(i);
                        pp_stunt_detect_flip(i);
                        pp_func_800C2428(i);
                        pp_func_800C2420(i);
                        pp_func_800C2418(i);
                        pp_stunt_detect_endo(i);
                        pp_stunt_detect_wheelie(i);
                        if (pp_ld_s32(ply + 0 /*Ply.flags*/) & 503)
                            {
                                pp_st_f32(ply + 84 /*Ply.t54*/, -1.0f);
                            }
                        else
                            if (pp_ld_s32(0x80157238u) >= 3)
                                {
                                    if (pp_ld_s32(0x80152038u + (u32)i * 120u + 24 /*Stunt.count*/) == 0)
                                        {
                                            pp_st_f32(0x80152038u + (u32)i * 120u + 96 /*Stunt.f60*/, 0.0f);
                                        }
                                    if (pp_ld_f32(ply + 84 /*Ply.t54*/) == -1.0f && pp_ld_s32(0x80152038u + (u32)i * 120u + 24 /*Stunt.count*/) != 0)
                                        {
                                            pp_st_f32(ply + 84 /*Ply.t54*/, pp_ld_f32(0x801543CCu));
                                        }
                                }
                        if (pp_ld_s32(0x80157238u) >= 3 && pp_ld_s32(0x80152038u + (u32)i * 120u + 24 /*Stunt.count*/) != 0)
                            {
                                if (pp_ld_f32(ply + 56 /*Ply.t38*/) != -1.0f && pp_ld_f32(0x801543CCu) - pp_ld_f32(ply + 56 /*Ply.t38*/) > (f32)1)
                                    {
                                        pp_st_f32(ply + 56 /*Ply.t38*/, -1.0f);
                                        pp_stunt_award(i, 11, 0);
                                    }
                            }
                        pp_st_s32(car + 232 /*PCar.fE8*/, (s32)((u32)pp_ld_s32(car + 232 /*PCar.fE8*/) & 4293918719u));
                    }
            }
    }
}

PPRet pp_thunk_race_stunt_frame(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_stunt_frame();
    return r;
}
const PPPortInfo pp_info_race_stunt_frame = { "race_stunt_frame", 0x800C2BE0u, "", 'v', 32, pp_thunk_race_stunt_frame, 'g' };
