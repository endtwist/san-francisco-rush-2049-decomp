/*
 * osSetEventMesg — libultra osSetEventMesg: registers a message queue and message for a hardware event.
 *
 * With interrupts disabled it stores the queue and message in the event table at 0x80036710
 * (8 bytes per event) and has a special case for event 14. Host copy of the byte-matched C,
 * running on the RDRAM mirror, for the routine at 0x80006E10.
 *
 * ROM: 0x80006E10  osSetEventMesg (libultra)
 * Native: the queue is an OSMesgQueue pointer (platform object, only passed on and recorded); the event table is osEventStateTab[16] (index checked), whose queue word is still a u32 in the model.
 */
#include "pp_registry.h"
#include "native/types.h"
#include "native/layout.h"
#include "../tools/native/harness/n64_ser.h"
#include "native/array_bounds.h"
#include "native/platform.h"
#include "native/hw.h"

void pp_osSetEventMesg(u32 event, OSMesgQueue *mq, u32 msg);

/* Registers the message queue and message of OS event `event` (0..15); for event 14, once the system is shutting down (__osShutdown) and the event flag is not yet set, it also posts the message to the queue; then sets the flag. */
void pp_osSetEventMesg(u32 event, OSMesgQueue *mq, u32 msg)
{
    u32 saveMask;
    osEventStateTab_t *es;
    saveMask = __osDisableInt();
    es = &ARRAY_AT(osEventStateTab, event);
    es->messageQueue = n64_map(mq);                 /* the table keeps the queue's address word (a u32 in the model) */
    es->message = msg;
    if (event == 14) {
        if (__osShutdown && !gEventTypeFlag)
            osSendMesg(mq, (OSMesg)(uintptr_t)msg, OS_MESG_NOBLOCK);
        gEventTypeFlag = 1;
    }
    __osRestoreInt(saveMask);
}

PPRet pp_thunk_osSetEventMesg(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_osSetEventMesg(a[0].v.i, (OSMesgQueue *)n64_ptr(a[1].v.i), a[2].v.i);
    return r;
}
const PPPortInfo pp_info_osSetEventMesg = { "osSetEventMesg", 0x80006E10u, "iii", 'v', 32, pp_thunk_osSetEventMesg, 'g' };
