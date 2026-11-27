/*
 * osGetThreadId — libultra osGetThreadId: returns a thread's id (+0x14); with 0 it uses the running thread (0x8002C3E0).
 *
 * Host copy of the byte-matched C, running on the RDRAM mirror, for the routine at 0x8000BE50.
 *
 * ROM: 0x8000BE50  osGetThreadId (libultra)
 * Native: the thread is a platform object (struct OSThread, only its id is read here; the platform layer of game/native/nat_platform.h owns the full record); NULL means the running thread, which is the object __osRunningThread names (an address value in the model, resolved through the address map). The thunk presents the words of a thread record as that object.
 */
#include "pp_registry.h"
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"
#include "nat_nb.h"

struct OSThread { struct OSThread *next; s32 priority; s32 id; };

s32 pp_osGetThreadId(struct OSThread *thread);

/* The id of `thread`, or of the running thread when `thread` is NULL. */
s32 pp_osGetThreadId(struct OSThread *thread)
{
    if (thread == NULL)
        thread = (struct OSThread *)nat_map_host(__osRunningThread);
    return thread->id;
}

PPRet pp_thunk_osGetThreadId(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 ta = a[0].v.i ? a[0].v.i : __osRunningThread;
    struct OSThread *t = (struct OSThread *)calloc(1, sizeof *t);
    t->id = (s32)nb_get_u32(ta + 20u);          /* OSThread.id at +0x14 */
    nb_register(t, ta, (u32)sizeof *t);
    nat_foreign_add(ta, 0, t, (u32)sizeof *t, 0, 0, "OSThread");
    r.i = (u32)pp_osGetThreadId(a[0].v.i || nb_stack(ta) ? t : NULL);       /* NULL names the running thread through the address map; a record in a caller's frame has no host object there, so it is handed over */
    nat_foreign_remove(t);
    nb_free(t);
    return r;
}
const PPPortInfo pp_info_osGetThreadId = { "osGetThreadId", 0x8000BE50u, "i", 'i', 32, pp_thunk_osGetThreadId, 'g' };
