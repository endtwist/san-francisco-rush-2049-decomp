/*
 * event_post — posts a timed event and returns its handle.
 *
 * Under the sound lock it takes a node from event_alloc and fills in the type, the start
 * time (the clock), the delay, the callback func, a data word and four argument words. The
 * `nargs` variable arguments are copied into the argument words; words not filled are set to
 * -1. The node's link is set to -1, it is inserted at the head of event_list, marked active,
 * and its handle is returned. The original copies the variable arguments from the caller's
 * o32 stack; here the function is variadic. More than four arguments is a fault (the
 * original wrote past the four words).
 *
 * ROM: 0x800D197C (308 bytes)
 */
#include <stdarg.h>
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_lock_ids.h"
#include "native/nat_event.h"

#undef event_post   /* rom_calls.h names every ROM function as a call macro; this file defines it */
EventNode *pp_event_alloc(void);

u32 pp_event_post(s32 type, f32 delay, s32 func, s32 data, s32 nargs, ...);

u32 pp_event_post(s32 type, f32 delay, s32 func, s32 data, s32 nargs, ...)
{
    EventNode *ev;
    s32 *arg[4];
    s32 i;
    u32 handle;
    va_list ap;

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
    va_start(ap, nargs);
    for (i = 0; i < nargs; i++)
        *arg[nat_index(i, 4, __LINE__)] = (s32)va_arg(ap, u32);
    va_end(ap);
    for (; i < 4; i++)
        *arg[i] = -1;
    ev->link = -1;
    pp_list_insert_before((NatList *)&event_list, ev, event_list.head);
    ev->active = 1;
    handle = ev->handle;
    nat_lock_give(NAT_LOCK_SOUND);
    return handle;
}
