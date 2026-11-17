/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800C3578
 *   ROM addr : 0x800C3578   size: 148 bytes   image: game (0x80086A50)
 *   subsystem: modes
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_camera_scene_manager/group.c (byte-matched; lock src/blob/groups/frontier_camera_scene_manager/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/modes/func_800C3578.c (see docs/058). */
#include "pp_rt.h"

static void pp_func_800C1B60(s32 idx, s32 code, s32 hits);
void pp_func_800C3578(s32 idx);

/* NOTE: func_800C3578: call to func_800C1B60 with 2 of 3 args, missing args passed as 0 */

/* NOTE: func_800C1B60.i: ROM stack slot 24(sp) of the 32-byte frame (data/romslots.txt, verified in retail code) */

static /* func_800C1B60 @ 0x800C1B60: mechanically ported by port.py */
void pp_func_800C1B60(s32 idx, s32 code, s32 hits)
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

/* func_800C3578 @ 0x800C3578: mechanically ported by port.py */
void pp_func_800C3578(s32 idx)
{
    {
        pp_st_s16(0x80152038u + (u32)idx * 120u + 2 /*Stunt.done*/, 1);
        if (pp_ld_s32(0x80152038u + (u32)idx * 120u + 24 /*Stunt.count*/) != 0)
            {
                pp_func_800C1B60(idx, 11, 0);
            }
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(0x801569B8u + (u32)idx * 124u), pp_ai(0), pp_ai(124));
        pp_st_s32(0x801569B8u + (u32)idx * 124u + 0 /*Ply.flags*/, pp_ld_s32(0x801569B8u + (u32)idx * 124u + 0 /*Ply.flags*/) | 352321536);
    }
}

PPRet pp_thunk_func_800C3578(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800C3578((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800C3578 = { "func_800C3578", 0x800C3578u, "i", 'v', 32, pp_thunk_func_800C3578, 'g' };
