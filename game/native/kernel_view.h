/*
 * kernel_view.h -- read-only views of the platform objects (threads, message queues, the event table, the VI manager, the clock) for a
 * serializer: tools/playable/kernel_image.c writes them into the G-ram image in the original's layouts. Nothing here creates, changes or
 * schedules anything; the game does not call these.
 */
#ifndef NATIVE_KERNEL_VIEW_H
#define NATIVE_KERNEL_VIEW_H

#include <stdint.h>
#include "native/platform.h"

/* platform.c: the threads in the order they were first created (the host program's own thread is not one of them) */
int kernel_threads(OSThread **out, int max);
/* platform.c: the queue and message osSetEventMesg gave event e */
void kernel_event(OSEvent e, OSMesgQueue **mq, OSMesg *msg);
/* platform.c: the queues osCreateMesgQueue has made, in the order of their first creation */
int kernel_queues(OSMesgQueue **out, int max);
/* platform.c: the thread that holds the processor, without taking the scheduler lock's side paths */
OSThread *kernel_running(void);

/* hw.c: the video manager (libultra __OSViContext pair, viMgrMain's countdown, its thread and queue) and the processor clock rate */
typedef struct ViView {
    int started;                        /* osCreateViManager has run */
    const void *context[2];             /* the two contexts (state u16, retrace_count u16, framep u32, modep, control u32, msgq, msg) */
    const void *curr, *next;            /* which of them is current / pending */
    uint16_t retrace_countdown;
    const OSThread *thread;
    const OSMesgQueue *queue;
    const void *retrace_message, *counter_message;   /* the u16 event messages the manager's queue gets */
} ViView;
void hw_vi_view(ViView *v);
/* the fields of one context of hw_vi_view */
void hw_vi_context(const void *context, uint16_t *state, uint16_t *retrace_count, uint32_t *framep, const struct OSViMode **modep, uint32_t *control,
                       OSMesgQueue **msgq, OSMesg *msg);
/* hw.c, for the differential harness: the fields of context k (0 or 1) as a recorded state holds them, and which context is current (the other one
 * is pending) */
void hw_vi_context_restore(int k, uint16_t state, uint16_t retrace_count, uint32_t framep, const struct OSViMode *modep, uint32_t control);
void hw_vi_current_restore(int curr);
extern uint64_t os_clock_rate;
/* hw.c, for the differential harness: whether the PI manager runs (osCreatePiManager has run) and the state a recorded image gives it */
int hw_pi_started(void);

/* hw.c: the PI manager (osCreatePiManager: the caller's command queue, the PI event queue, the one-token access queue) */
typedef struct PiView {
    int started;                        /* osCreatePiManager has run (libultra __osPiDevMgr.active) */
    int access_queue_made;              /* the access queue is made (__osPiAccessQueueEnabled) */
    const OSMesgQueue *cmd_queue, *event_queue, *access_queue;
} PiView;
void hw_pi_view(PiView *v);
/* hw.c, for the differential harness: the manager and the access queue as a recorded state has them */
void hw_pi_restore(int started, int access_queue_made);

/* platform.c, for the differential harness, which keeps thread records of a recorded state that no host thread runs: records-only mode (a message wakes a
 * parked record, nothing is dispatched, no call blocks) and a record parked on a queue */
void kernel_records_only(int on);
void kernel_park_record(OSThread *t, OSMesgQueue *mq);
/* platform.c, for the differential harness: the switch points of the kernel, the places where the baton can leave the calling thread.
 * switch_hook(point) runs once per call of the function `point` names (before a receive that would wait on an empty queue, else when the call
 * is done); the game leaves it unset. */
typedef enum SwitchPoint {
    SWITCH_START_THREAD, SWITCH_STOP_THREAD, SWITCH_DESTROY_THREAD, SWITCH_YIELD_THREAD, SWITCH_SET_THREAD_PRI,
    SWITCH_SEND_MESG, SWITCH_JAM_MESG, SWITCH_RECV_MESG, SWITCH_COUNT
} SwitchPoint;
extern void (*switch_hook)(SwitchPoint point);
extern OSMesgQueue *switch_queue;      /* during the hook of a receive that would wait: the queue it waits on */
/* records-only mode: the id of the thread the recorded call ran on (osGetThreadId of the calling thread answers it: the harness's own thread stands for it) */
void kernel_running_id(int32_t id);
/* platform.c: p points into the host stack of a thread (a local of the code it runs): the original has such an object on its N64 stack */
int kernel_on_stack(const void *p);

/* boot/boot_libultra.c: __osContPifRam (64 bytes) and the sentinel of the timer list (__osBaseTimer) */
struct OSTimer;
const uint8_t *bl_pif_block(void);
const struct OSTimer *bl_timer_sentinel(void);
/* input/pad_init.c: the message of the SI event (an s16) */
const void *pad_si_event_message(void);

/* boot/boot_spine.c: the spine's threads and its decompressor lock */
enum { BOOT_KT_IDLE, BOOT_KT_MAIN, BOOT_KT_LOADER, BOOT_KT_SIM, BOOT_KT_GAME, BOOT_KT_COUNT };
OSThread *boot_spine_thread_object(int which);
OSMesgQueue *boot_spine_decomp_lock_object(void);
int boot_spine_decomp_lock_made(void);                  /* the original's flag at 0x8002B030 (u8) */
void boot_spine_decomp_lock_restore(int made, int32_t valid, OSMesg token);   /* the harness: the lock as a recorded image has it */
/* track/frame_task_submit.c: the RDP output size record a graphics task points at (the original's 0x80084A50) */
const void *frame_task_rdp_size_object(void);
/* boot/boot_os.c: the power-on context (no OSThread of the original) */
const OSThread *boot_os_power_on_thread(void);
/* boot/boot_pfs_rom.c: the SI access queue and the EEPROM queue */
OSMesgQueue *pfs_rom_queue_object(int eeprom);
/* native/host.c: the one-token locks, without making them */
enum { HOST_LOCK_HEAP, HOST_LOCK_TEXT, HOST_LOCK_SND, HOST_LOCK_INPUT, HOST_LOCK_SI, HOST_LOCK_COUNT };
OSMesgQueue *host_lock_object(int which);

#endif
