/*
 * osScAddClient — libultra osScAddClient: adds a client to the scheduler's client list.
 *
 * With interrupts masked it stores the client's message queue and links the client at the head
 * of the scheduler's client list (scheduler +0x260). Host copy of the byte-matched C, running on the
 * RDRAM mirror, for the routine at 0x800005D4.
 *
 * ROM: 0x800005D4  osScAddClient (libultra)
 */
#include "pp_rt.h"

void pp_osScAddClient(u32 scheduler, u32 client, u32 queue);

/* osScAddClient @ 0x800005D4 */
void pp_osScAddClient(u32 scheduler, u32 client, u32 queue)
{
    {
        u32 mask;
        mask = pp_call_i(0x800071D0u, "i", "osSetIntMask", 1, pp_ai(1));
        pp_st_u32(client + 4 /*OSScClient_s.msgQueue*/, queue);
        pp_st_u32(client + 0 /*OSScClient_s.next*/, pp_ld_u32(scheduler + 608 /*.clientList*/));
        pp_st_u32(scheduler + 608 /*.clientList*/, client);
        pp_call_i(0x800071D0u, "i", "osSetIntMask", 1, pp_ai(mask));
    }
}

PPRet pp_thunk_osScAddClient(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_osScAddClient(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_osScAddClient = { "osScAddClient", 0x800005D4u, "iii", 'v', 32, pp_thunk_osScAddClient, 'g' };
