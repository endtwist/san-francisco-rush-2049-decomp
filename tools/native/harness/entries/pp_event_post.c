/*
 * pp_event_post -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The native function is variadic: type, delay, func, data, nargs, then nargs argument words. The recorded call lists the five fixed arguments and the
 * argument words after them (the original read them from the caller's o32 stack). The entry hands the first nargs of them over; more than four is the
 * fault of the native function (the original wrote past the four words of the node).
 */
#include "../tools/native/harness/n64_thunk.h"

u32 pp_event_post(s32 type, f32 delay, s32 func, s32 data, s32 nargs, ...);

static PPRet dc_thunk_pp_event_post(const PPArg *a)
{
    PPRet r;
    s32 type = (s32)a[0].v.i;
    f32 delay = a[1].v.f;
    s32 func = (s32)a[2].v.i;
    s32 data = (s32)a[3].v.i;
    s32 nargs = (s32)a[4].v.i;
    u32 v[4] = { 0, 0, 0, 0 };
    s32 i;

    memset(&r, 0, sizeof r);
    for (i = 0; i < nargs && i < 4; i++)
        v[i] = a[5 + i].v.i;
    switch (nargs) {
    case 0: r.i = pp_event_post(type, delay, func, data, nargs); break;
    case 1: r.i = pp_event_post(type, delay, func, data, nargs, v[0]); break;
    case 2: r.i = pp_event_post(type, delay, func, data, nargs, v[0], v[1]); break;
    case 3: r.i = pp_event_post(type, delay, func, data, nargs, v[0], v[1], v[2]); break;
    default: r.i = pp_event_post(type, delay, func, data, nargs, v[0], v[1], v[2], v[3]); break;
    }
    return r;
}
const PPPortInfo dc_info_pp_event_post = { "event_post", 0x800D197Cu, "ifiii", 'i', 32, dc_thunk_pp_event_post, 'g' };
