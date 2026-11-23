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
 *
 * Native: the event node is the heap record heap_800992AC_384 (arg0..arg3 are the four argument words); the allocator, the
 * list insertion and the lock stay registry calls on N64 addresses (the node's address is its handle). The clock is the model's
 * f32 `clock`.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include <stdarg.h>
#include "native/nat_lock_ids.h"
#include "native/nat_event.h"
#include "rom_calls.h"
#undef event_post   /* rom_calls.h names every ROM function as a call macro; this file defines it */
EventNode *pp_event_alloc(void);

u32 pp_event_post(s32 type, f32 delay, s32 func, s32 data, s32 _a_nargs, ...);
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

/* Body of event_post with the variable arguments passed as an array (va[i] = the caller's (6+i)-th argument word, the o32 stack
 * word at entry sp+0x14+4i). Unfilled argument words are -1; the node is put at the head of the event list and marked active. */
static u32 cs_body(s32 type, f32 delay, s32 func, s32 data, s32 nargs, const u32 *va)
{
    EventNode *ev;
    s32 *arg[4];
    s32 i;
    u32 handle;

    nat_lock_take(NAT_LOCK_SOUND);
    ev = pp_event_alloc();
    arg[0] = &ev->arg0;
    arg[1] = &ev->arg1;
    arg[2] = &ev->arg2;
    arg[3] = &ev->arg3;
    ev->type = (u8)type;
    ev->start = clock;
    ev->delay = delay;
    ev->func = func;
    ev->data = data;
    ev->flag14 = 0;
    ev->flag24 = 0;
    /* 0x800D1A08..0x800D1A28: for (i = 0; i < nargs; i++) e->args[i] = va_arg(ap, int); the original wrote past the four words for nargs > 4 */
    for (i = 0; i < nargs; i++)
        *arg[nat_index(i, 4, __LINE__)] = (s32)va[i];
    for (; i < 4; i++)
        *arg[i] = -1;
    ev->link = -1;
    event_list_insert_before(unk_80149860, unk_80149861, &unk_80149864, &event_list.head, &unk_8014986C, ev, event_node_at(event_list.head));
    ev->active = 1;
    handle = ev->handle;
    nat_lock_give(NAT_LOCK_SOUND);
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
