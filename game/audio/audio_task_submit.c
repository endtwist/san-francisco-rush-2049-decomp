/*
 * audio_task_submit — queues the audio task on the scheduler.
 *
 * Fills the scheduler's audio task record (gc_aud_sctask, an OSScTask): no next task, the flags of an RSP-only task (2), the reply queue the
 * audio reply queue (SERVICE_QUEUE_AUDIO_REPLY) with no reply message; the OSTask of the hardware layer (hw.task_*, which hw_task_submit wrote) is copied
 * into it. The record is sent to the scheduler's command queue and the command message (0x29E) to its interrupt queue, both blocking. The
 * scheduler appends the task to its audio list, starts it on the RSP (osSpTaskStartGo: the host mixer) and, when the RSP is done, sends the
 * reply message to the reply queue, which hw_task_wait receives.
 *
 * ROM: 0x8010FBE0 (128 bytes)
 * Native: the original's argument is the OSTask, always the hardware layer's (hw_task_submit, the only caller of the hook); its words are the
 * members hw.task_*.
 */
#include "native/types.h"
#include "native/service_queues.h"
#include "native/gbi.h"

#define SCHED_MSG_COMMAND 0x29Eu      /* the scheduler's command message (__scMain: run the command queue) */
#define TASK_NEEDS_RSP 2u             /* OSScTask.flags: an RSP task (OS_SC_NEEDS_RSP) */

void audio_task_submit(void)
{
    OSScTask *t = &gc_aud_sctask;

    t->next = NULL;
    t->reply_queue = service_queue(SERVICE_QUEUE_AUDIO_REPLY);
    t->reply_msg = NULL;
    t->flags = TASK_NEEDS_RSP;
    t->task_type = hw.task_type;
    t->task_flags = hw.task_flags;
    t->ucode_boot = hw.task_ucode_boot;
    t->ucode_boot_size = hw.task_ucode_boot_size;
    t->ucode = hw.task_ucode;
    t->ucode_size = hw.task_ucode_size;
    t->ucode_data = hw.task_ucode_data;
    t->ucode_data_size = hw.task_ucode_data_size;
    t->dram_stack = hw.task_dram_stack;
    t->dram_stack_size = hw.task_dram_stack_size;
    t->rdp_buffer = hw.task_output_buff;
    t->rdp_size = NULL;              /* the OSTask's output_buff_size word: no code writes it (the access trace of 22 sessions), so it is 0 */
    t->data_ptr = gfx_address_of(hw.task_data_ptr);   /* the task record word of the command run */
    t->data_size = hw.task_data_size;
    t->yield_data_ptr = hw.task_yield_data_ptr;
    t->yield_data_size = hw.task_yield_data_size;
    osSendMesg(sched.command_queue, (OSMesg)t, OS_MESG_BLOCK);
    osSendMesg(sched.interrupt_queue, (OSMesg)(uintptr_t)SCHED_MSG_COMMAND, OS_MESG_BLOCK);
}
