/*
 * frame_task_submit — closes the frame's display list and submits it to the RSP.
 *
 * Runs pp_text_cmd_queue_replay(1), ends the display list (ui_dl_end) and appends three commands to the list at gfxp. It fills the 128-byte
 * task record taskrec[frameidx] with the graphics task: display list range from the frame's block + 40128, ucode and data pointers, stack,
 * output buffer and yield buffer, the flags (0 or 2 depending on frame_events_pending), the reply queue 0x8002ECF8 and the next frame
 * buffer. It then stops and restarts the thread at 0x8002E998, increments taskcount, posts the record to the queue at 0x8002E960 and
 * saves the tick counter in ticks_02EB98.
 *
 * Native: the record is a taskrec_t (the OSTask words of the RSP interface are 32-bit N64 addresses of the boot code, the microcode and its
 * buffers: they are hardware words, so they stay u32 constants). The display list is the renderer's byte command buffer (output to the RSP,
 * not state): the commands go to it at the write pointer gfxp, and the range handed to the RSP is the block's N64 address and the size in
 * bytes.
 *
 * ROM: 0x800EDACC (540 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
void pp_text_cmd_queue_replay(s32 arg);

#undef frame_task_submit /* rom_calls.h: the registry call macro of this function */

#define DL_BLOCK_OFFSET 40128u          /* the frame's display list starts this far into the block */
#define UCODE_BOOT 0x80027DD0u
#define UCODE_BOOT_END 0x80027EA0u
#define UCODE 0x80028CC0u
#define UCODE_DATA 0x8002DDF0u
#define DRAM_STACK 0x8007BA50u
#define OUTPUT_BUFF 0x8007CA50u
#define OUTPUT_BUFF_END 0x80084A50u
#define YIELD_DATA 0x8007BE50u
#define REPLY_QUEUE 0x8002ECF8u         /* gRetraceMesgQueue */
#define GFX_THREAD 0x8002E998u
#define GFX_TASK_QUEUE 0x8002E960u

void frame_task_submit(void);

/* the word at byte `off` of the OSTask that starts at +16 of the record (the model holds it as three runs of words) */
static u32 *task_word(taskrec_t *record, u32 off)
{
    if (off < 36u)
        return &record->list_10[off / 4u];
    if (off < 56u)
        return &record->data_size[(off - 36u) / 4u];
    return &record->raw_48[(off - 56u) / 4u];
}

/* append one command to the display list at gfxp: the list is a byte command buffer of the renderer (not state), so the words go to
 * the image at the write pointer and the pointer advances by one command */
static void dl_append(u32 w0, u32 w1)
{
    u32 at = nat_map_n64(gfxp);

    nat_poke_u32(at, w0);
    nat_poke_u32(at + 4, w1);
    gfxp = (GfxCmd *)nat_map_host(at + 8);
}

void frame_task_submit(void)
{
    taskrec_t *record;
    u32 display;
    u32 record_n64;
    u32 block;

    unk_80156B88.unk_20 = nat_map_n64(gfxp);
    unk_80156B88.unk_44 = nat_map_n64(gfx2p);
    record = &taskrec[nat_idx(frameidx, 2)];
    record_n64 = nat_map_n64(record);
    pp_text_cmd_queue_replay(1);
    display = ui_dl_end();
    dl_append(3724541952u, display);
    dl_append(3909091328u, 0);
    dl_append(3741319168u, 0);
    block = nat_map_n64(gfx_frame.block) + DL_BLOCK_OFFSET;
    *task_word(record, 48) = block;                                                                   /* data_ptr */
    *task_word(record, 52) = (u32)((s32)(nat_map_n64(gfxp) - block) / 8) * 8u;                        /* data_size */
    *task_word(record, 0) = 1;                                                                        /* type */
    *task_word(record, 8) = UCODE_BOOT;                                                               /* ucode_boot */
    *task_word(record, 12) = (u32)((s32)(UCODE_BOOT_END - UCODE_BOOT) / 1);                          /* ucode_boot_size */
    *task_word(record, 28) = 2048;                                                                    /* ucode_data_size */
    *task_word(record, 32) = DRAM_STACK;                                                              /* dram_stack */
    *task_word(record, 36) = 1024;                                                                    /* dram_stack_size */
    if (frame_events_pending == 0)
        *task_word(record, 4) = 0;                                                                    /* flags */
    else
        *task_word(record, 4) = 2;
    *task_word(record, 24) = UCODE_DATA;                                                              /* ucode_data */
    *task_word(record, 16) = UCODE;                                                                   /* ucode */
    *task_word(record, 40) = OUTPUT_BUFF;                                                             /* output_buff */
    *task_word(record, 44) = OUTPUT_BUFF_END;                                                         /* output_buff_size */
    *task_word(record, 56) = YIELD_DATA;                                                              /* yield_data_ptr */
    *task_word(record, 60) = 3072;                                                                    /* yield_data_size */
    record->next = 0;
    record->flags = 99;
    record->msgq = REPLY_QUEUE;
    record->message = record_n64 + 92u;
    record->framebuffer = record->next_framebuffer;
    osStopThread(GFX_THREAD);
    taskcount = (s16)(taskcount + 1);
    osStartThread(GFX_THREAD);
    rom_osSendMesg(GFX_TASK_QUEUE, record_n64, 1);
    ticks_02EB98 = sched.retrace_count;
}

PPRet pp_thunk_frame_task_submit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    frame_task_submit();
    return r;
}
const PPPortInfo pp_info_frame_task_submit = { "frame_task_submit", 0x800EDACCu, "", 'v', 32, pp_thunk_frame_task_submit, 'g' };
