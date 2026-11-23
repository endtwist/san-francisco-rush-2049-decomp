/*
 * hw_ai_init — MusyX hardware layer: starts the audio interface driver.
 *
 * Creates the AI event queue (NAT_Q_AI_EVENT, 4 messages) and registers it for
 * OS_EVENT_AI (the message is the event byte hw_ai_event_message), sets the DAC rate with pp_osAiSetFrequency(*frequency) and
 * writes the rate actually obtained both to hw.ai_sample_rate and back through
 * `frequency`. Then allocates a 1 KB stack through the allocation callback
 * (hw.alloc_fn: the block stays, the heap layout is game state; the platform thread has its own stack)
 * and creates and starts hw_ai_thread at priority 122.
 *
 * ROM: 0x80010C68 (212 bytes)
 * dc-direct: 0x8010FC80=memory/resource_alloc_init.c   (the service hook: musyx_hooks.h)
 */
#include "pp_rt.h"
#include "musyx_hooks.h"
#include "native/types.h"
#include "native/nat_queues.h"
s32 pp_osAiSetFrequency(u32 frequency);
void pp_hw_ai_thread(void *argument);

void pp_hw_ai_init(u32 *frequency);

void pp_hw_ai_init(u32 *frequency)
{
    hw_ai_event_message = 1;
    nat_queue_create(NAT_Q_AI_EVENT);
    osSetEventMesg(OS_EVENT_AI, nat_queue(NAT_Q_AI_EVENT), &hw_ai_event_message);
    hw.ai_sample_rate = (u32)pp_osAiSetFrequency(*frequency);
    *frequency = hw.ai_sample_rate;
    /* the allocation hook (word 6 of the snd_set_hooks table 0x8011EAAC) has the one static target resource_alloc_init: musyx_hooks.h */
    hw_ai_thread_stack = mx_alloc(1024, 128);
    osCreateThread(nat_thread(NAT_T_AI), 0, pp_hw_ai_thread, NULL, NULL, 122);
    osStartThread(nat_thread(NAT_T_AI));
}
