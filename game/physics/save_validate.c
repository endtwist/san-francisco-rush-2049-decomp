/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : save_validate
 *   ROM addr : 0x800AFB38   size: 540 bytes   image: game (0x80086A50)
 *   subsystem: modes
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_skid_marks/group.c (byte-matched; lock src/blob/groups/frontier_skid_marks/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/save_validate.c (see docs/058). */
#include "pp_rt.h"

static void pp_func_800AF8C0(u32 slot, s16 player, u32 wheel, u32 color);
static u32 pp_func_800AFB30(u32 color);
void pp_save_validate(u32 ns, s16 slot, u32 tire, u32 color);

static /* func_800AF8C0 @ 0x800AF8C0: mechanically ported by port.py */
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

static /* func_800AFB30 @ 0x800AFB30: mechanically ported by port.py */
u32 pp_func_800AFB30(u32 color)
{
    {
        s32 i;
        u32 s;
        u32 fars;
        f32 d;
        f32 dsq;
        f32 fardsq;
        (s = (u32)(pp_call_i(0x8008E3C0u, "i", "func_8008E3C0", 1, pp_ai((u32)(((u32)(0x80155220u)))))));
        if ((s == ((u32)(0))))
            {
                (fardsq = (f32)((-0x1.0000000000000p+0f)));
                (fars = (u32)(pp_ld_u32(((((u32)(0x80155220u))) + (u32)(4) * 4u))));
                for ((s = (u32)(pp_ld_u32(((((u32)(0x80155220u))) + (u32)(4) * 4u)))); pp_ld_u32((s + 0 /*EffectObj.next*/)); (s = (u32)(pp_ld_u32((s + 0 /*EffectObj.next*/)))))
                    {
                        for (((dsq = (f32)(0x0.0p+0f)), (i = (s32)(0))); (i < 3); (i++))
                            {
                                (d = (f32)((pp_ld_f32(((s + 16 /*EffectObj.pos*/) + (u32)(i) * 4u)) - pp_ld_f32(((0x80150B70u + 36 /*.pos*/) + (u32)(i) * 4u)))));
                                (dsq = (f32)((f32)dsq + (f32)((d * d))));
                            }
                        if ((dsq > fardsq))
                            {
                                (fardsq = (f32)(dsq));
                                (fars = (u32)(s));
                            }
                    }
                (s = (u32)(fars));
                pp_call_v(0x8008D0C0u, "i", "func_8008D0C0", 1, pp_ai((u32)(pp_ld_u32((s + 12 /*EffectObj.dl*/)))));
                pp_call_v(0x800AFA84u, "ii", "func_800AFA84", 2, pp_ai((u32)(((u32)(0x80155220u)))), pp_ai((u32)(s)));
                (s = (u32)(pp_call_i(0x8008E3C0u, "i", "func_8008E3C0", 1, pp_ai((u32)(((u32)(0x80155220u)))))));
            }
        pp_st_s32((s + 32 /*EffectObj.f20*/), 0);
        pp_st_u8(((s + 28 /*EffectObj.color*/) + (u32)(0) * 1u), pp_ld_u8((color + (u32)(0) * 1u)));
        pp_st_u8(((s + 28 /*EffectObj.color*/) + (u32)(1) * 1u), pp_ld_u8((color + (u32)(1) * 1u)));
        pp_st_u8(((s + 28 /*EffectObj.color*/) + (u32)(2) * 1u), pp_ld_u8((color + (u32)(2) * 1u)));
        pp_st_u8(((s + 28 /*EffectObj.color*/) + (u32)(3) * 1u), ((u8)(192)));
        pp_st_u32((s + 12 /*EffectObj.dl*/), pp_call_i(0x800A78BCu, "iiiiii", "func_800A78BC", 6, pp_ai((u32)(4)), pp_ai((u32)(0x8011AD90u)), pp_ai((u32)(pp_ld_u16(0x80161378u))), pp_ai((u32)(color)), pp_ai((u32)((((((pp_ld_s32(0x801174B4u) & 256)) ? 1 : 15)) | 4608))), pp_ai((u32)(1))));
        if ((pp_ld_u32((s + 12 /*EffectObj.dl*/)) == ((u32)(0))))
            {
                pp_call_v(0x800AFA84u, "ii", "func_800AFA84", 2, pp_ai((u32)(((u32)(0x80155220u)))), pp_ai((u32)(s)));
                return ((u32)(0));
            }
        return s;
    }
}

/* save_validate @ 0x800AFB38: mechanically ported by port.py */
void pp_save_validate(u32 ns, s16 slot, u32 tire, u32 color)
{
    {
        u32 s;
        (s = (u32)(pp_func_800AFB30(color)));
        if ((s == ((u32)(0))))
            {
                return;
            }
        pp_st_u32((ns + 0 /*.obj*/), s);
        pp_st_f32((ns + 28 /*.lenSq*/), 0x0.0p+0f);
        pp_func_800AF8C0(ns, slot, tire, color);
        pp_st_f32(((ns + 4 /*.start*/) + (u32)(0) * 4u), pp_ld_f32(((ns + 16 /*.pos*/) + (u32)(0) * 4u)));
        pp_st_f32(((ns + 4 /*.start*/) + (u32)(1) * 4u), pp_ld_f32(((ns + 16 /*.pos*/) + (u32)(1) * 4u)));
        pp_st_f32(((ns + 4 /*.start*/) + (u32)(2) * 4u), pp_ld_f32(((ns + 16 /*.pos*/) + (u32)(2) * 4u)));
        pp_st_f32(((ns + 44 /*.quad*/) + (u32)(0) * 4u), pp_ld_f32(((ns + 80 /*.right*/) + (u32)(0) * 4u)));
        pp_st_f32(((ns + 44 /*.quad*/) + (u32)(1) * 4u), pp_ld_f32(((ns + 80 /*.right*/) + (u32)(1) * 4u)));
        pp_st_f32(((ns + 44 /*.quad*/) + (u32)(2) * 4u), pp_ld_f32(((ns + 80 /*.right*/) + (u32)(2) * 4u)));
        pp_st_f32(((ns + 44 /*.quad*/) + (u32)(3) * 4u), pp_ld_f32(((ns + 68 /*.left*/) + (u32)(0) * 4u)));
        pp_st_f32(((ns + 44 /*.quad*/) + (u32)(4) * 4u), pp_ld_f32(((ns + 68 /*.left*/) + (u32)(1) * 4u)));
        pp_st_f32(((ns + 44 /*.quad*/) + (u32)(5) * 4u), pp_ld_f32(((ns + 68 /*.left*/) + (u32)(2) * 4u)));
        pp_call_v(0x8008C074u, "iiiiiii", "func_8008C074", 7, pp_ai((u32)(pp_ld_u32((s + 12 /*EffectObj.dl*/)))), pp_ai((u32)(4)), pp_ai((u32)((ns + 44 /*.quad*/))), pp_ai((u32)(0)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0)), pp_ai((u32)(0)));
    }
}

PPRet pp_thunk_save_validate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_save_validate((u32)a[0].v.i, (s16)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_save_validate = { "save_validate", 0x800AFB38u, "iiii", 'v', 32, pp_thunk_save_validate, 'g' };
