/*
 * osScAddClient — libultra osScAddClient: adds a client to the scheduler's client list.
 *
 * With interrupts masked it stores the client's message queue and links the client at the head
 * of the scheduler's client list (scheduler +0x260). Host copy of the byte-matched C, running on the
 * RDRAM mirror, for the routine at 0x800005D4.
 *
 * ROM: 0x800005D4  osScAddClient (libultra)
 * Native: the scheduler and the client are platform objects (the scheduler's only field used here is its client list head; OSScClient is next + message queue), the queue an OSMesgQueue pointer that is only passed on; the interrupt mask calls stay registry calls. The model has none of these objects as typed state, so the thunk presents the words they occupy as the two objects.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
struct OSMesgQueue;                                  /* platform object (game/native/nat_platform.h): only passed on here */
#include "rom_calls.h"

typedef struct OSScClient OSScClient;
struct OSScClient { OSScClient *next; struct OSMesgQueue *msgQueue; };
typedef struct OSScHead { OSScClient *clientList; } OSScHead;   /* the part of the scheduler this routine uses (N64 +0x260) */

void pp_osScAddClient(OSScHead *scheduler, OSScClient *client, struct OSMesgQueue *queue);

/* Links `client` at the head of the scheduler's client list and gives it `queue`, with interrupts masked. */
void pp_osScAddClient(OSScHead *scheduler, OSScClient *client, struct OSMesgQueue *queue)
{
    u32 mask;
    mask = osSetIntMask(1);
    client->msgQueue = queue;
    client->next = scheduler->clientList;
    scheduler->clientList = client;
    osSetIntMask(mask);
}

PPRet pp_thunk_osScAddClient(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 sc = a[0].v.i, ca = a[1].v.i, head = nb_get_u32(sc + 608u);
    OSScHead s;
    OSScClient *c = (OSScClient *)calloc(1, sizeof *c);
    struct OSMesgQueue *q = (struct OSMesgQueue *)nat_ptr(a[2].v.i);
    nb_register(c, ca, (u32)sizeof *c);
    c->next = (OSScClient *)nat_map_host(nb_get_u32(ca));
    c->msgQueue = (struct OSMesgQueue *)nat_map_host(nb_get_u32(ca + 4u));
    s.clientList = (OSScClient *)nat_map_host(head);
    pp_osScAddClient(&s, c, q);
    nb_put_u32(ca + 4u, nat_map_n64(c->msgQueue));
    nb_put_u32(ca, nat_map_n64(c->next));
    nb_put_u32(sc + 608u, nat_map_n64(s.clientList));
    nb_free(c);
    return r;
}
const PPPortInfo pp_info_osScAddClient = { "osScAddClient", 0x800005D4u, "iii", 'v', 32, pp_thunk_osScAddClient, 'g' };
