/*
 * osSetEventMesg — libultra osSetEventMesg: registers a message queue and message for a hardware event.
 *
 * With interrupts disabled it stores the queue and message in the event table at 0x80036710
 * (8 bytes per event) and has a special case for event 14. Host copy of the byte-matched C,
 * running on the RDRAM mirror, for the routine at 0x80006E10.
 *
 * ROM: 0x80006E10  osSetEventMesg (libultra)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_osSetEventMesg(u32 event, u32 mq, u32 msg);

/* osSetEventMesgAlt @ 0x80006E10 */
void pp_osSetEventMesg(u32 event, u32 mq, u32 msg)
{
    {
        u32 saveMask;
        u32 es;
        saveMask = __osDisableInt();
        es = 0x80036710u + event * 8u;
        pp_st_u32(es + 0 /*.messageQueue*/, mq);
        pp_st_u32(es + 4 /*.message*/, msg);
        if (event == 14)
            {
                if (LD(g___osShutdown) && !LD(g_gEventTypeFlag))
                    {
                        rom_osSendMesg(mq, msg, 0);
                    }
                ST(g_gEventTypeFlag, 1);
            }
        __osRestoreInt(saveMask);
    }
}

PPRet pp_thunk_osSetEventMesg(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_osSetEventMesg(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_osSetEventMesg = { "osSetEventMesg", 0x80006E10u, "iii", 'v', 32, pp_thunk_osSetEventMesg, 'g' };
