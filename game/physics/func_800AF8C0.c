/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800AF8C0
 *   ROM addr : 0x800AF8C0   size: 452 bytes   image: game (0x80086A50)
 *   subsystem: effects
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_skid_marks/group.c (byte-matched; lock src/blob/groups/frontier_skid_marks/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800AF8C0.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800AF8C0(u32 slot, s16 player, u32 wheel, u32 color);

/* func_800AF8C0 @ 0x800AF8C0: mechanically ported by port.py */
void pp_func_800AF8C0(u32 slot, s16 player, u32 wheel, u32 color)
{
    PP_FRAME(_fp, 24);
    {
        u32 m = (u32)((0x8014A250u + (u32)(player) * 2056u));
        u32 obj = (u32)(pp_ld_u32((slot + 0 /*.obj*/)));
        s16 i;
        f32 up;
        f32 wid;
        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32(((((0x80152818u + (u32)(player) * 952u) + 116 /*.wheelPos*/) + (u32)((wheel | ((u32)(1)))) * 12u) + (u32)(0) * 4u)) - pp_ld_f32(((((0x80152818u + (u32)(player) * 952u) + 116 /*.wheelPos*/) + (u32)((wheel & ((u32)(2)))) * 12u) + (u32)(0) * 4u))));
        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32(((((0x80152818u + (u32)(player) * 952u) + 116 /*.wheelPos*/) + (u32)((wheel | ((u32)(1)))) * 12u) + (u32)(1) * 4u)) - pp_ld_f32(((((0x80152818u + (u32)(player) * 952u) + 116 /*.wheelPos*/) + (u32)((wheel & ((u32)(2)))) * 12u) + (u32)(1) * 4u))));
        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32(((((0x80152818u + (u32)(player) * 952u) + 116 /*.wheelPos*/) + (u32)((wheel | ((u32)(1)))) * 12u) + (u32)(2) * 4u)) - pp_ld_f32(((((0x80152818u + (u32)(player) * 952u) + 116 /*.wheelPos*/) + (u32)((wheel & ((u32)(2)))) * 12u) + (u32)(2) * 4u))));
        ({ u32 _t1 = ((_fp + 0) + (u32)(1) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)((pp_ld_f32(((m + 1884 /*.wheelHeight*/) + (u32)((wheel | ((u32)(1)))) * 4u)) - pp_ld_f32(((m + 1884 /*.wheelHeight*/) + (u32)((wheel & ((u32)(2)))) * 4u)))))); });
        pp_call_v(0x8008B474u, "ii", "vector_copy_scale", 2, pp_ai((u32)((_fp + 0))), pp_ai((u32)((_fp + 12))));
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 3); (i++))
            {
                (wid = (f32)((pp_ld_f32(((_fp + 12) + (u32)(i) * 4u)) * 0x1.8000000000000p-1f)));
                pp_st_f32(((slot + 16 /*.pos*/) + (u32)(i) * 4u), pp_ld_f32(((((0x80152818u + (u32)(player) * 952u) + 116 /*.wheelPos*/) + (u32)(wheel) * 12u) + (u32)(i) * 4u)));
                pp_st_f32(((slot + 68 /*.left*/) + (u32)(i) * 4u), (pp_ld_f32(((slot + 16 /*.pos*/) + (u32)(i) * 4u)) - wid));
                pp_st_f32(((slot + 80 /*.right*/) + (u32)(i) * 4u), (pp_ld_f32(((slot + 16 /*.pos*/) + (u32)(i) * 4u)) + wid));
            }
        (up = (f32)(pp_ld_f32(0x80123C08u)));
        ({ u32 _t2 = ((slot + 68 /*.left*/) + (u32)(1) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) + (f32)(up))); });
        ({ u32 _t3 = ((slot + 80 /*.right*/) + (u32)(1) * 4u); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) + (f32)(up))); });
        pp_st_f32((obj + 8 /*EffectObj.f8*/), pp_ld_f32(((u32)((((u32)((0x8002EB90u + (u32)(0) * 4u))))))));
        pp_st_u8(((obj + 28 /*EffectObj.color*/) + (u32)(0) * 1u), pp_ld_u8((color + (u32)(0) * 1u)));
        pp_st_u8(((obj + 28 /*EffectObj.color*/) + (u32)(1) * 1u), pp_ld_u8((color + (u32)(1) * 1u)));
        pp_st_u8(((obj + 28 /*EffectObj.color*/) + (u32)(2) * 1u), pp_ld_u8((color + (u32)(2) * 1u)));
        pp_st_u8(((obj + 28 /*EffectObj.color*/) + (u32)(3) * 1u), ((u8)(192)));
        pp_call_v(0x8008C074u, "iiiiiii", "func_8008C074", 7, pp_ai((u32)(pp_ld_u32((obj + 12 /*EffectObj.dl*/)))), pp_ai((u32)(4)), pp_ai((u32)((slot + 44 /*.quad*/))), pp_ai((u32)(0)), pp_ai((u32)((obj + 28 /*EffectObj.color*/))), pp_ai((u32)(0)), pp_ai((u32)(0)));
    }
}

PPRet pp_thunk_func_800AF8C0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800AF8C0((u32)a[0].v.i, (s16)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_800AF8C0 = { "func_800AF8C0", 0x800AF8C0u, "iiii", 'v', 32, pp_thunk_func_800AF8C0, 'g' };
