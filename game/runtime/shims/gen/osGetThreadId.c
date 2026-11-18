/*
 * osGetThreadId — libultra osGetThreadId: returns a thread's id (+0x14); with 0 it uses the running thread (0x8002C3E0).
 *
 * Host copy of the byte-matched C, running on the RDRAM mirror, for the routine at 0x8000BE50.
 *
 * ROM: 0x8000BE50  osGetThreadId (libultra)
 */
#include "pp_rt.h"
#include "state.h"

s32 pp_osGetThreadId(u32 thread);

/* osPfsReAllocate @ 0x8000BE50 */
s32 pp_osGetThreadId(u32 thread)
{
    {
        if (thread == 0)
            {
                thread = LD(g___osRunningThread);
            }
        return pp_ld_s32(thread + 20 /*OSThread_s.id*/);
    }
}

PPRet pp_thunk_osGetThreadId(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_osGetThreadId(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_osGetThreadId = { "osGetThreadId", 0x8000BE50u, "i", 'i', 32, pp_thunk_osGetThreadId, 'g' };
