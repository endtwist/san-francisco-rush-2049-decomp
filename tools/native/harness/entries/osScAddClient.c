/*
 * osScAddClient -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The scheduler record and the client record are given to the function as host records holding the words of their N64 records (the client list head of
 * the scheduler, the two words of the client); the queue is the pointer the address maps to. The words the function changed go back through the address
 * accessors: the client's two words and the scheduler's list head (the address of the client).
 */
#include "../tools/native/harness/nat_ser.h"
#include "native/types.h"
#include "../tools/native/harness/nat_thunk.h"

void osScAddClient(OSSched *sc, OSScClient *client, OSMesgQueue *queue);

#define DC_SCHED_CLIENT_LIST 0x260u        /* OSSched.client_list in the N64 record */

static PPRet dc_thunk_osScAddClient(const PPArg *a)
{
    PPRet r;
    OSSched sched;
    OSScClient client;
    u32 head = nt_rd32(a[0].v.i + DC_SCHED_CLIENT_LIST);
    u32 next, queue;

    memset(&r, 0, sizeof r);
    memset(&sched, 0, sizeof sched);
    memset(&client, 0, sizeof client);
    sched.client_list = (OSScClient *)nat_map_host(head);
    osScAddClient(&sched, &client, (OSMesgQueue *)nat_map_host(a[2].v.i));
    next = client.next != NULL ? nat_map_n64(client.next) : 0;
    queue = client.queue != NULL ? nat_map_n64(client.queue) : 0;
    nt_wr32(a[1].v.i, next);
    nt_wr32(a[1].v.i + 4, queue);
    nt_wr32(a[0].v.i + DC_SCHED_CLIENT_LIST, sched.client_list == &client ? a[1].v.i : (sched.client_list != NULL ? nat_map_n64(sched.client_list) : 0));
    return r;
}
const PPPortInfo dc_info_osScAddClient = { "osScAddClient", 0x800005D4u, "iii", 'v', 32, dc_thunk_osScAddClient, 'g' };
