/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : race_setup_2
 *   ROM addr : 0x800BEAA0   size: 908 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/race_setup_2.c (byte-matched; lock src/blob/race_setup_2.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/race_setup_2.c (see docs/058). */
#include "pp_rt.h"

void pp_race_setup_2(s16 _a_player);

/* race_setup_2 @ 0x800BEAA0: mechanically ported by port.py */
void pp_race_setup_2(s16 _a_player)
{
    PP_FRAME(_fp, 80);
    pp_st_s16(_fp + 0, _a_player);
    {
        u32 car;
        u32 node;
        u32 next;
        u32 obj;
        u32 type;
        u32 tree;
        s32 idx;
        s32 i;
        s32 shape;
        u32 a0;
        u32 a1;
        u32 a2;
        f32 x;
        f32 z;
        (car = (u32)((0x80152818u + (u32)(pp_ld_s16((_fp + 0))) * 952u)));
        if ((((pp_ld_s32(0x801174B4u) & 8)) && (((s32)(pp_ld_s8(0x80156994u))) == 0)))
            {
                return;
            }
        if ((pp_ld_s32(0x8014A110u) == 6))
            {
                for ((node = (u32)(pp_ld_u32((0x80151AA8u + 16 /*Pool.active*/)))); (node != ((u32)(0))); (node = (u32)(next)))
                    {
                        (obj = (u32)(pp_ld_u32((node + 4 /*Node.obj*/))));
                        (next = (u32)(pp_ld_u32((node + 0 /*Node.next*/))));
                        (type = (u32)((0x80117530u + (u32)(pp_ld_s16((obj + 16 /*Object.type*/))) * 48u)));
                        if (((s32)pp_call_i((u32)(pp_ld_u32((0x80117518u + (u32)(pp_ld_s16((type + 16 /*ObjType.shape*/))) * 4u))), "iiii", "indirect", 4, pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(((u32)((obj + 68 /*Object.unk44*/))))), pp_ai((u32)(((u32)((obj + 84 /*Object.unk54*/))))), pp_ai((u32)(0)))))
                            {
                                ({ u32 _t1 = (obj + 4 /*Object.flags*/); pp_st_u8(_t1, (u8)((s32)pp_ld_u8(_t1) | (s32)(4))); });
                                pp_st_s8((obj + 92 /*Object.player*/), ((s8)(pp_ld_s16((_fp + 0)))));
                                if ((pp_ld_u32((type + 8 /*ObjType.onHit*/)) != ((u32)(0))))
                                    {
                                        pp_call_v((u32)(pp_ld_u32((type + 8 /*ObjType.onHit*/))), "i", "indirect", 1, pp_ai((u32)(obj)));
                                    }
                                pp_call_v(0x800AFA84u, "ii", "func_800AFA84", 2, pp_ai((u32)(0x80151AA8u)), pp_ai((u32)(node)));
                            }
                    }
            }
        pp_st_f32(((_fp + 28) + (u32)(0) * 4u), pp_ld_f32(((car + 8 /*Car.pos*/) + (u32)(0) * 4u)));
        pp_st_f32(((_fp + 28) + (u32)(1) * 4u), pp_ld_f32(((car + 8 /*Car.pos*/) + (u32)(1) * 4u)));
        pp_st_f32(((_fp + 28) + (u32)(2) * 4u), pp_ld_f32(((car + 8 /*Car.pos*/) + (u32)(2) * 4u)));
        (idx = (s32)(0));
        for (; ; )
            {
                (tree = (u32)((pp_ld_u32(0x80149770u) + (u32)(idx) * 28u)));
                if (((((pp_ld_f32((tree + 4 /*Tree.minx*/)) <= pp_ld_f32(((_fp + 28) + (u32)(0) * 4u))) && (pp_ld_f32(((_fp + 28) + (u32)(0) * 4u)) < pp_ld_f32((tree + 8 /*Tree.maxx*/)))) && (pp_ld_f32((tree + 12 /*Tree.minz*/)) <= pp_ld_f32(((_fp + 28) + (u32)(2) * 4u)))) && (pp_ld_f32(((_fp + 28) + (u32)(2) * 4u)) < pp_ld_f32((tree + 16 /*Tree.maxz*/)))))
                    {
                        if ((((s32)(pp_ld_u8((tree + 3 /*Tree.flags*/)))) & 1))
                            {
                                (z = (f32)(pp_ld_f32(((pp_ld_u32(0x80149770u) + (u32)(pp_ld_u16((tree + 24 /*Tree.child2*/))) * 28u) + 16 /*Tree.maxz*/))));
                                (x = (f32)(pp_ld_f32(((pp_ld_u32(0x80149770u) + (u32)(pp_ld_u16((tree + 24 /*Tree.child2*/))) * 28u) + 8 /*Tree.maxx*/))));
                                if ((z <= pp_ld_f32(((_fp + 28) + (u32)(2) * 4u))))
                                    {
                                        if ((pp_ld_f32(((_fp + 28) + (u32)(0) * 4u)) < x))
                                            {
                                                (idx = (s32)(((s32)(pp_ld_u16((tree + 20 /*Tree.count*/))))));
                                            }
                                        else
                                            {
                                                (idx = (s32)(((s32)(pp_ld_u16((tree + 22 /*Tree.first*/))))));
                                            }
                                    }
                                else
                                    {
                                        if ((pp_ld_f32(((_fp + 28) + (u32)(0) * 4u)) < x))
                                            {
                                                (idx = (s32)(((s32)(pp_ld_u16((tree + 24 /*Tree.child2*/))))));
                                            }
                                        else
                                            {
                                                (idx = (s32)(((s32)(pp_ld_u16((tree + 26 /*Tree.child3*/))))));
                                            }
                                    }
                            }
                        else
                            {
                                break;
                            }
                    }
                else
                    {
                        return;
                    }
            }
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_u16((tree + 20 /*Tree.count*/))))); (i++))
            {
                (obj = (u32)(pp_ld_u32((pp_ld_u32(0x801497C0u) + (u32)((((s32)(pp_ld_u16((tree + 22 /*Tree.first*/)))) + i)) * 4u))));
                if ((((obj != ((u32)(0))) && ((((s32)(pp_ld_u8((obj + 4 /*Object.flags*/)))) & 2))) && ((((s32)(pp_ld_u8((obj + 4 /*Object.flags*/)))) & 8))))
                    {
                        (type = (u32)((0x80117530u + (u32)(pp_ld_s16((obj + 16 /*Object.type*/))) * 48u)));
                        (shape = (s32)(((s32)(pp_ld_s16((type + 16 /*ObjType.shape*/))))));
                        switch (shape)
                            {
                                case 0:
                                    case 1:
                                        case 2:
                                            (a0 = (u32)(((u32)((_fp + 0)))));
                                (a1 = (u32)(((u32)((obj + 68 /*Object.unk44*/)))));
                                (a2 = (u32)(((u32)((obj + 84 /*Object.unk54*/)))));
                                break;
                                case 3:
                                    case 4:
                                        case 5:
                                            (a0 = (u32)(((u32)(obj))));
                                (a1 = (u32)(((u32)((_fp + 0)))));
                                (a2 = (u32)(((u32)(0))));
                                break;
                                default:
                                    continue;
                            }
                        if (((s32)pp_call_i((u32)(pp_ld_u32((0x80117518u + (u32)(shape) * 4u))), "iiii", "indirect", 4, pp_ai((u32)(a0)), pp_ai((u32)(a1)), pp_ai((u32)(a2)), pp_ai((u32)(0)))))
                            {
                                ({ u32 _t2 = (obj + 4 /*Object.flags*/); pp_st_u8(_t2, (u8)((s32)pp_ld_u8(_t2) | (s32)(4))); });
                                pp_st_s8((obj + 92 /*Object.player*/), ((s8)(pp_ld_s16((_fp + 0)))));
                                if ((pp_ld_u32((type + 8 /*ObjType.onHit*/)) != ((u32)(0))))
                                    {
                                        pp_call_v((u32)(pp_ld_u32((type + 8 /*ObjType.onHit*/))), "i", "indirect", 1, pp_ai((u32)(obj)));
                                    }
                            }
                    }
            }
    }
}

PPRet pp_thunk_race_setup_2(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_setup_2((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_race_setup_2 = { "race_setup_2", 0x800BEAA0u, "i", 'v', 32, pp_thunk_race_setup_2, 'g' };
