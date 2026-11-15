/* OVERRIDE of car_stats_display (ROM 0x800D197C, 308 bytes, subsystem physics) — hand-maintained.
 *   forked from: gen/physics/car_stats_display.c
 *   generated-hash: 72b0ffcd66de
 *   reason: VARARGS (known_failures car_stats_display@VARARGS; harvest10 walls findings): the ROM copies nargs varargs words from the caller's o32 stack (entry sp+0x14.., 0x800D1A08..0x800D1A28) into Event.args; port.py read them from its own shadow frame after _a_nargs, so the port stored frame garbage. Evidence: 20 real entry captures (race_passed_checkpoint 0x800D197C call, nargs=2, words lap+79 / 80): REF writes 0x51/0x50 at Event.args, port 0/0x1E. Override takes the words from the thunk's PPArg a[5..] (the caller's 6th.. argument).
 * Replaces the generated body in the build and the registry (docs/058).
 * Keep the pp_car_stats_display signature, pp_thunk_car_stats_display and pp_info_car_stats_display (origin 'o'). */
#include "pp_rt.h"
#include <stdarg.h>

static f32 pp_get_time(void);
u32 pp_car_stats_display(s32 type, f32 delay, s32 func, s32 data, s32 _a_nargs, ...);

static /* get_time @ 0x00000000: mechanically ported by port.py */
f32 pp_get_time(void)
{
    {
        return pp_ld_f32(0x80152748u);
    }
}

static u32 cs_body(s32 type, f32 delay, s32 func, s32 data, s32 nargs, const u32 *va);

/* car_stats_display @ 0x800D197C (hand fix of the port.py body: real varargs) */
u32 pp_car_stats_display(s32 type, f32 delay, s32 func, s32 data, s32 _a_nargs, ...)
{
    u32 va[PP_MAXARGS];
    s32 i, n = _a_nargs < 0 ? 0 : (_a_nargs > PP_MAXARGS - 5 ? PP_MAXARGS - 5 : _a_nargs);
    va_list ap;
    va_start(ap, _a_nargs);
    for (i = 0; i < n; i++)
        va[i] = va_arg(ap, u32);
    va_end(ap);
    return cs_body(type, delay, func, data, _a_nargs > n ? n : _a_nargs, va);
}

/* (placed between pp_car_stats_display and its thunk so tools/port/mutgate.py measures it: the thunk calls it
 * directly; docs/118) The body of car_stats_display @ 0x800D197C with the varargs words given as an array
 * (va[i] = the caller's (6+i)-th argument word, the o32 stack word at entry sp+0x14+4i). */
static u32 cs_body(s32 type, f32 delay, s32 func, s32 data, s32 nargs, const u32 *va)
{
    u32 e;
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
    /* 0x800D1A08..0x800D1A28: for (i = 0; i < nargs; i++) e->args[i] = va_arg(ap, int) (ROM re-reads nargs each pass) */
    for (i = 0; i < nargs; i++)
        pp_st_s32((e + 28 /*Event.args*/) + (u32)i * 4u, (s32)va[i]);
    for (; i < 4; i++)
        pp_st_s32((e + 28 /*Event.args*/) + (u32)i * 4u, (-1));
    pp_st_s32((e + 56 /*Event.link*/), (-1));
    pp_call_v(0x80091FBCu, "iii", "func_80091FBC", 3, pp_ai((u32)(0x80149860u)), pp_ai((u32)(e)), pp_ai((u32)(pp_ld_u32((0x80149860u + 8 /*EventList.head*/)))));
    pp_st_u8((e + 13 /*Event.active*/), ((u8)(1)));
    (handle = (u32)(pp_ld_u32((e + 8 /*Event.handle*/))));
    ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
    return handle;
}

PPRet pp_thunk_car_stats_display(const PPArg *a)
{
    PPRet r; u32 va[PP_MAXARGS - 5]; s32 i, n = (s32)a[4].v.i;
    memset(&r, 0, sizeof r);
    if (n > PP_MAXARGS - 5) n = PP_MAXARGS - 5;     /* a vararg word past the PPArg window: never in the game (max 2) */
    for (i = 0; i < PP_MAXARGS - 5; i++)
        va[i] = a[5 + i].v.i;
    r.i = (u32)cs_body((s32)a[0].v.i, (f32)a[1].v.f, (s32)a[2].v.i, (s32)a[3].v.i, n, va);
    return r;
}
const PPPortInfo pp_info_car_stats_display = { "car_stats_display", 0x800D197Cu, "ifiii", 'i', 32, pp_thunk_car_stats_display, 'o' };
