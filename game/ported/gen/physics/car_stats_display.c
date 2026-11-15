/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_stats_display
 *   ROM addr : 0x800D197C   size: 308 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/car_stats_display.c (byte-matched; lock src/blob/car_stats_display.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/car_stats_display.c (see docs/058). */
#include "pp_rt.h"

static f32 pp_get_time(void);
u32 pp_car_stats_display(s32 type, f32 delay, s32 func, s32 data, s32 _a_nargs);

static /* get_time @ 0x00000000: mechanically ported by port.py */
f32 pp_get_time(void)
{
    {
        return pp_ld_f32(0x80152748u);
    }
}

/* car_stats_display @ 0x800D197C: mechanically ported by port.py */
u32 pp_car_stats_display(s32 type, f32 delay, s32 func, s32 data, s32 _a_nargs)
{
    PP_FRAME(_fp, 8);
    pp_st_s32(_fp + 0, _a_nargs);
    {
        u32 e;
        u32 ap;
        s32 i;
        u32 handle;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
        (e = (u32)(pp_call_i(0x800D18D8u, "", "func_800D18D8", 0)));
        pp_st_u8((e + 52 /*Event.type*/), ((u8)(type)));
        pp_st_f32((e + 16 /*Event.start*/), pp_get_time());
        pp_st_f32((e + 20 /*Event.delay*/), delay);
        pp_st_s32((e + 48 /*Event.func*/), func);
        pp_st_s32((e + 44 /*Event.data*/), data);
        pp_st_u8((e + 14 /*Event.flag14*/), ((u8)(0)));
        pp_st_u8((e + 24 /*Event.flag24*/), ((u8)(0)));
        ((ap = (u32)((((u32)(((u32)((_fp + 0)))) + (u32)(4u) * 1u)))));
        for ((i = (s32)(0)); (i < pp_ld_s32((_fp + 0))); (i++))
            {
                pp_st_s32(((e + 28 /*Event.args*/) + (u32)(i) * 4u), pp_ld_s32(((((u32)(((ap = (u32)(((u32)(((((u32)((((4u > ((u32)(4))) ? (((((s32)(ap)) + 7)) & (-8)) : (((((s32)(ap)) + 3)) & (-4)))))) + 4u)))))))))) + (u32)((-1)) * 4u)));
            }
        for (; (i < 4); (i++))
            {
                pp_st_s32(((e + 28 /*Event.args*/) + (u32)(i) * 4u), (-1));
            }
        (void)(0);
        pp_st_s32((e + 56 /*Event.link*/), (-1));
        pp_call_v(0x80091FBCu, "iii", "func_80091FBC", 3, pp_ai((u32)(0x80149860u)), pp_ai((u32)(e)), pp_ai((u32)(pp_ld_u32((0x80149860u + 8 /*EventList.head*/)))));
        pp_st_u8((e + 13 /*Event.active*/), ((u8)(1)));
        (handle = (u32)(pp_ld_u32((e + 8 /*Event.handle*/))));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
        return handle;
    }
}

PPRet pp_thunk_car_stats_display(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_car_stats_display((s32)a[0].v.i, (f32)a[1].v.f, (s32)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_car_stats_display = { "car_stats_display", 0x800D197Cu, "ifiii", 'i', 32, pp_thunk_car_stats_display, 'g' };
