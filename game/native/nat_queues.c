/*
 * nat_queues.c -- the queue and thread objects of nat_queues.h: one OSMesgQueue with its slot buffer per queue, one OSThread per thread.
 */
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
