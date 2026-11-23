/*
 * nat_queues.h -- the message queues and threads of the game's own services, as typed platform handles.
 *
 * The audio, sound command, DMA list, controller and rumble threads, the display and loader hand-off queues and the scheduler's
 * clients used to be named by N64 address (osCreateMesgQueue(0x80152788, 0x801527A8, 8), osCreateThread(0x80034F00, 10, 0x800992AC ...)).
 * Here every queue is an OSMesgQueue with its own slot buffer and every thread an OSThread of nat_platform.h; the code passes the
 * handle by pointer (nat_queue(NAT_Q_...), nat_thread(NAT_T_...)) and a thread starts from a function pointer.
 *
 * Messages are pointers. The scheduler's retrace and pre-NMI messages are NatSchedMsg records (the kind in the first s16), a sound
 * command is a SndCmdSlot (its first s16, id, is -1), the display request is a NatFrameMsg; a queue whose message carries nothing
 * holds NULL.
 *
 * Scheduler clients: nat_sched_add_client links an OSScClient (next client, the client's queue) at the head of the scheduler's client
 * list (osScAddClient on the scheduler record `sched`); nat_sched_clients is the head, which the scheduler walks to send its retrace message to
 * every client's queue.
 */
#ifndef NAT_QUEUES_H
#define NAT_QUEUES_H

#include <stdint.h>
/* rom_calls.h names some libultra functions as registry call macros; nat_platform.h declares them with typed parameters (a file that
 * includes both undefines the macros it replaces by the typed call) */
#pragma push_macro("osCreateThread")
#pragma push_macro("osStartThread")
#pragma push_macro("osStopThread")
#pragma push_macro("osSetThreadPri")
#pragma push_macro("osContInit")
#pragma push_macro("osMotorInit")
#pragma push_macro("__osMotorAccess")
#undef osCreateThread
#undef osStartThread
#undef osStopThread
#undef osSetThreadPri
#undef osContInit
#undef osMotorInit
#undef __osMotorAccess
#include "native/nat_platform.h"
#pragma pop_macro("osCreateThread")
#pragma pop_macro("osStartThread")
#pragma pop_macro("osStopThread")
#pragma pop_macro("osSetThreadPri")
#pragma pop_macro("osContInit")
#pragma pop_macro("osMotorInit")
#pragma pop_macro("__osMotorAccess")

typedef enum NatQueueId {
    NAT_Q_AUDIO_REPLY,      /* reply queue of the audio scheduler task (1 slot) */
    NAT_Q_AUDIO_CLIENT,     /* the audio thread's scheduler client queue (8) */
    NAT_Q_AI_EVENT,         /* OS_EVENT_AI of the audio interface thread (4) */
    NAT_Q_DMA,              /* completion queue of the DMA list thread (1) */
    NAT_Q_SND_CMD,          /* the sound command thread's queue: scheduler retrace messages and sound commands (128) */
    NAT_Q_SI_EVENT,         /* OS_EVENT_SI and the controller calls (8) */
    NAT_Q_RUMBLE,           /* the rumble thread's scheduler client queue (1) */
    NAT_Q_FRAME_REQUEST,    /* the display thread's queue: scheduler messages and frame requests (60) */
    NAT_Q_FRAME_REPLY,      /* the display thread's frame-done replies (8) */
    NAT_Q_LOADER_LOCK,      /* the resource loader's lock / completion queue (1) */
    NAT_Q_LOADER_REQUEST,   /* the resource loader thread's request queue (1) */
    NAT_Q_COUNT
} NatQueueId;

typedef enum NatThreadId {
    NAT_T_DMA,              /* DMA list thread (id 3, priority 10) */
    NAT_T_AUDIO,            /* audio thread (id 9, priority 9) */
    NAT_T_AI,               /* audio interface thread (id 0, priority 122) */
    NAT_T_SND_CMD,          /* sound command thread (id 10, priority 10) */
    NAT_T_PAK,              /* Controller Pak / rumble thread (id 2, priority 6) */
    NAT_T_COUNT
} NatThreadId;

OSMesgQueue *nat_queue(NatQueueId id);
void nat_queue_create(NatQueueId id);               /* osCreateMesgQueue on the queue's own slot buffer */
OSThread *nat_thread(NatThreadId id);

/* the Controller Pak file system record (OSPfs) of a controller port: the platform object the pak and rumble calls take */
OSPfs *nat_pfs(int channel);

/* the records the queues carry */
typedef struct NatSchedMsg { int16_t type; } NatSchedMsg;           /* first s16: the kind */
#define NAT_SCHED_MSG_RETRACE 1
#define NAT_SCHED_MSG_PRENMI 4
typedef struct NatFrameMsg { int16_t type; } NatFrameMsg;           /* the display request: 2750 */
#define NAT_FRAME_MSG_REQUEST 2750

/* the sound command thread's queue: a command is posted with nat_snd_cmd_send (nat_locks.h); a host that steps the thread itself sets
 * the hook, which runs after every post */
extern void (*nat_snd_cmd_posted_hook)(void);

/* the scheduler's clients: the client list of the scheduler record (boot_sched.c, osScAddClient); the scheduler sends its own record
 * (first s16: the retrace message kind) to every client's queue at a retrace */
void nat_sched_add_client(OSScClient *client, OSMesgQueue *queue);
OSScClient *nat_sched_clients(void);

#endif
