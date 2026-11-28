/*
 * osScAddClient — libultra osScAddClient: adds a client to the scheduler's client list.
 *
 * With interrupts masked it stores the client's message queue and links the client at the head
 * of the scheduler's client list (scheduler +0x260). Host copy of the byte-matched C for the
 * routine at 0x800005D4.
 *
 * ROM: 0x800005D4  osScAddClient (libultra)
 * Native: the scheduler is the model's OSSched, the client the model's OSScClient (next client, the queue its retrace messages go to) and the queue
 * an OSMesgQueue of the platform. The typed function is osScAddClient of boot/boot_sched.c; this file keeps the same three stores for the programs that
 * link the ported library without the boot code, and the thunk for the registry (the client record of the caller's frame becomes a host
 * record that stays registered at the caller's address: the scheduler's list points at it).
 */
#include "pp_registry.h"
#include "native/types.h"
#include "native/layout.h"
#include "../tools/native/harness/n64_ser.h"
#include "n64_nb.h"

void pp_osScAddClient(OSSched *scheduler, OSScClient *client, OSMesgQueue *queue);

/* Links `client` at the head of the scheduler's client list and gives it `queue`. */
void pp_osScAddClient(OSSched *scheduler, OSScClient *client, OSMesgQueue *queue)
{
    client->queue = queue;
    client->next = scheduler->client_list;
    scheduler->client_list = client;
}

PPRet pp_thunk_osScAddClient(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 ca = a[1].v.i;
    OSSched *scheduler = (OSSched *)n64_ptr(a[0].v.i);
    OSScClient *client = (OSScClient *)calloc(1, sizeof *client);
    OSMesgQueue *queue = (OSMesgQueue *)n64_ptr(a[2].v.i);
    nb_register(client, ca, (u32)sizeof *client);
    pp_osScAddClient(scheduler, client, queue);
    return r;
}
const PPPortInfo pp_info_osScAddClient = { "osScAddClient", 0x800005D4u, "iii", 'v', 32, pp_thunk_osScAddClient, 'g' };
