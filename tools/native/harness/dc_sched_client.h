/*
 * dc_sched_client.h -- the scheduler client record of a thread main for the harness (dc-include: "dc_sched_client.h", dc-pre: dc_sched_client_install();).
 *
 * audio_thread_main, sound_cmd_thread and rumble_thread_main register a client record with the scheduler (osScAddClient 0x800005D4, run for real:
 * nat_sched_add_client) and loop on its queue. The original's record is a word pair of the thread's frame; the native one is a static of the thread's
 * file, which no model object holds. The scheduler's client list (sched.client_list, a model member) then points at it, and the export has to write
 * that pointer as the N64 address the original stored: the client argument of the recorded osScAddClient call. The hook answers only for the head of
 * the client list; any other pointer the map does not know stays unknown (0xFFFFFFFF).
 */
#ifndef DC_SCHED_CLIENT_H
#define DC_SCHED_CLIENT_H
#include "../tools/native/harness/nat_ser.h"
#include "native/nat_queues.h"

#define DC_SC_ADD_CLIENT 0x800005D4u                                    /* osScAddClient (sc, client, queue) */
int dc_case_kid_arg(u32 addr, u32 n, u32 arg, u32 *val);                /* dc_main.c */

static u32 dc_sched_client_n64_(const void *p)
{
    u32 a;

    if (p && p == (const void *)nat_sched_clients() && dc_case_kid_arg(DC_SC_ADD_CLIENT, 0, 1, &a)) return a;
    return 0xFFFFFFFFu;
}

static inline void dc_sched_client_install(void)
{
    nat_foreign_hook_add(dc_sched_client_n64_);
}
#endif
