/*
 * nat_queues.c -- the queue and thread objects of nat_queues.h: one OSMesgQueue with its slot buffer per queue, one OSThread per thread.
 */
#include <string.h>
#include "native/nat_queues.h"

typedef struct QueueSlots { OSMesgQueue queue; OSMesg *slots; int32_t count; } QueueSlots;

static OSMesg slots_audio_reply[1];
static OSMesg slots_audio_client[8];
static OSMesg slots_ai_event[4];
static OSMesg slots_dma[1];
static OSMesg slots_snd_cmd[128];
static OSMesg slots_si_event[8];
static OSMesg slots_rumble[1];
static OSMesg slots_frame_request[60];
static OSMesg slots_frame_reply[8];
static OSMesg slots_loader_lock[1];
static OSMesg slots_loader_request[1];

static QueueSlots queues[NAT_Q_COUNT] = {
    [NAT_Q_AUDIO_REPLY] = { .slots = slots_audio_reply, .count = 1 },
    [NAT_Q_AUDIO_CLIENT] = { .slots = slots_audio_client, .count = 8 },
    [NAT_Q_AI_EVENT] = { .slots = slots_ai_event, .count = 4 },
    [NAT_Q_DMA] = { .slots = slots_dma, .count = 1 },
    [NAT_Q_SND_CMD] = { .slots = slots_snd_cmd, .count = 128 },
    [NAT_Q_SI_EVENT] = { .slots = slots_si_event, .count = 8 },
    [NAT_Q_RUMBLE] = { .slots = slots_rumble, .count = 1 },
    [NAT_Q_FRAME_REQUEST] = { .slots = slots_frame_request, .count = 60 },
    [NAT_Q_FRAME_REPLY] = { .slots = slots_frame_reply, .count = 8 },
    [NAT_Q_LOADER_LOCK] = { .slots = slots_loader_lock, .count = 1 },
    [NAT_Q_LOADER_REQUEST] = { .slots = slots_loader_request, .count = 1 },
};

static OSThread threads[NAT_T_COUNT];
static NatFrameMsg frame_request;

NatFrameMsg *nat_frame_request(void)
{
    return &frame_request;
}

/* the entry's .bss clear on a reset (boot/boot_spine.c bsp_entry): the queues and threads whose records the original keeps in the boot .bss
 * (original's 0x8002E8E0 .. 0x80086A50) to zero, with the slots that lie there: the frame request / reply queues (0x8002ECF8 / 0x8002ECC0, their slots after
 * them), the loader lock (original's 0x80035440, slot 0x8002F180), the SI event queue (0x80035458; its slots are in the game .bss) and the AI event queue
 * (original's 0x800381F8, slots 0x80038210); every thread of the table (0x80035260, 0x800350B0, 0x80038040, 0x80034F00, 0x800349F0). The units that own them
 * make them again. */
void nat_queues_bss_clear(void)
{
    static const NatQueueId in_bss[] = { NAT_Q_FRAME_REQUEST, NAT_Q_FRAME_REPLY, NAT_Q_LOADER_LOCK, NAT_Q_SI_EVENT, NAT_Q_AI_EVENT };
    for (unsigned i = 0; i < sizeof in_bss / sizeof in_bss[0]; i++) {
        nat_queue_zero(&queues[in_bss[i]].queue);
        if (in_bss[i] != NAT_Q_SI_EVENT) memset(queues[in_bss[i]].slots, 0, (size_t)queues[in_bss[i]].count * sizeof(OSMesg));
    }
    for (int t = 0; t < NAT_T_COUNT; t++) nat_thread_zero(&threads[t]);
}

OSMesgQueue *nat_queue(NatQueueId id)
{
    return &queues[id].queue;
}

void nat_queue_create(NatQueueId id)
{
    osCreateMesgQueue(&queues[id].queue, queues[id].slots, queues[id].count);
}

OSThread *nat_thread(NatThreadId id)
{
    return &threads[id];
}

static OSPfs pfs[MAXCONTROLLERS];

OSPfs *nat_pfs(int channel)
{
    return &pfs[channel];
}

void (*nat_snd_cmd_posted_hook)(void);

void osScAddClient(OSSched *sc, OSScClient *client, OSMesgQueue *queue);   /* boot/boot_sched.c */

void nat_sched_add_client(OSScClient *client, OSMesgQueue *queue)
{
    osScAddClient(&sched, client, queue);
}

OSScClient *nat_sched_clients(void)
{
    return sched.client_list;
}
