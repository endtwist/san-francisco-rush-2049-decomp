/*
 * event_post — posts a timed event and returns its handle.
 *
 * Under the lock at 0x80142728 it takes a node from event_alloc and fills in
 * the type byte, the start time (the clock at 0x80152748), the delay, the
 * callback (+48), a data word (+44) and four argument words. The nargs variable
 * arguments are copied into the argument words (+28, four slots); slots not
 * filled are set to -1. The node's link word is set to -1, it is
 * inserted at the head of the event list at 0x80149860, marked active, and its
 * handle is returned.
 * The ROM copies the variable arguments from the caller's o32 stack
 * (0x800D1A08..0x800D1A28), and the C version takes them from the extra
 * arguments of the call, so this function is variadic.
 *
 * ROM: 0x800D197C (308 bytes)
 */
#include "pp_rt.h"
#include <stdarg.h>

static f32 pp_get_time(void);
u32 pp_event_post(s32 type, f32 delay, s32 func, s32 data, s32 _a_nargs, ...);

static /* get_time (C helper) */
f32 pp_get_time(void)
{
    {
        return pp_ld_f32(0x80152748u);
    }
}

static u32 cs_body(s32 type, f32 delay, s32 func, s32 data, s32 nargs, const u32 *va);

/* event_post @ 0x800D197C: collects the variable arguments and calls cs_body */
u32 pp_event_post(s32 type, f32 delay, s32 func, s32 data, s32 _a_nargs, ...)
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

/* Body of event_post @ 0x800D197C with the variable arguments passed as an array
 * (va[i] = the caller's (6+i)-th argument word, the o32 stack word at entry sp+0x14+4i). */
static u32 cs_body(s32 type, f32 delay, s32 func, s32 data, s32 nargs, const u32 *va)
{
    u32 e;
    s32 i;
    u32 handle;
    (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
    e = pp_call_i(0x800D18D8u, "", "event_alloc", 0);
    pp_st_u8(e + 52 /*Event.type*/, (u8)type);
    pp_st_f32(e + 16 /*Event.start*/, pp_get_time());
    pp_st_f32(e + 20 /*Event.delay*/, delay);
    pp_st_s32(e + 48 /*Event.func*/, func);
    pp_st_s32(e + 44 /*Event.data*/, data);
    pp_st_u8(e + 14 /*Event.flag14*/, 0);
    pp_st_u8(e + 24 /*Event.flag24*/, 0);
    /* 0x800D1A08..0x800D1A28: for (i = 0; i < nargs; i++) e->args[i] = va_arg(ap, int) (ROM re-reads nargs each pass) */
    for (i = 0; i < nargs; i++)
        pp_st_s32(e + 28 /*Event.args*/ + (u32)i * 4u, (s32)va[i]);
    for (; i < 4; i++)
        pp_st_s32(e + 28 /*Event.args*/ + (u32)i * 4u, -1);
    pp_st_s32(e + 56 /*Event.link*/, -1);
    pp_call_v(0x80091FBCu, "iii", "list_insert_before", 3, pp_ai(0x80149860u), pp_ai(e), pp_ai(pp_ld_u32(0x80149860u + 8 /*EventList.head*/)));
    pp_st_u8(e + 13 /*Event.active*/, 1);
    handle = pp_ld_u32(e + 8 /*Event.handle*/);
    (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
    return handle;
}

PPRet pp_thunk_event_post(const PPArg *a)
{
    PPRet r; u32 va[PP_MAXARGS - 5]; s32 i, n = (s32)a[4].v.i;
    memset(&r, 0, sizeof r);
    if (n > PP_MAXARGS - 5) n = PP_MAXARGS - 5;     /* a vararg word past the PPArg window: never in the game (max 2) */
    for (i = 0; i < PP_MAXARGS - 5; i++)
        va[i] = a[5 + i].v.i;
    r.i = cs_body((s32)a[0].v.i, a[1].v.f, (s32)a[2].v.i, (s32)a[3].v.i, n, va);
    return r;
}
const PPPortInfo pp_info_event_post = { "event_post", 0x800D197Cu, "ifiii", 'i', 32, pp_thunk_event_post, 'o' };
