/*
 * osGetThreadId -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The native function takes a thread of the platform scheduler (NULL: the thread that runs); the original took the address of a thread record of the
 * image (NULL: the record __osRunningThread names). The entry builds the host thread record from the image: the id word at +0x14 of the record the
 * argument names, or of the running thread's record for NULL, and hands it over.
 */
#include "native/nat_platform.h"
#include "native/nat_thunk.h"

int32_t osGetThreadId(OSThread *t);

#define DC_RUNNING_THREAD 0x8002C3E0u      /* __osRunningThread */

static PPRet dc_thunk_osGetThreadId(const PPArg *a)
{
    PPRet r;
    OSThread t;
    u32 th = a[0].v.i != 0 ? a[0].v.i : nt_rd32(DC_RUNNING_THREAD);

    memset(&r, 0, sizeof r);
    memset(&t, 0, sizeof t);
    t.id = (int32_t)nt_rd32(th + 0x14);
    r.i = (u32)osGetThreadId(&t);
    return r;
}
const PPPortInfo dc_info_osGetThreadId = { "osGetThreadId", 0x8000BE50u, "i", 'i', 32, dc_thunk_osGetThreadId, 'g' };
