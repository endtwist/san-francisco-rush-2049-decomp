/*
 * hw_subframe_build — MusyX hardware layer: builds one 192-frame subframe of
 * audio commands.
 *
 * Every active voice gets a command record (hw_voice_build_sfd); voices
 * flagged as changed since the last subframe are collected into a bit mask
 * by their bit index. The current command block (header plus up to 32
 * 80-byte commands) is then closed: the output buffer address goes into its
 * last command, and the work area, change mask and delay buffer pointer are
 * stored in its header. With a delay active the block also records the delay
 * position in subframes, which advances by 192 frames and wraps at the delay
 * length. Finally the block counter moves on and, if more blocks fit in the
 * frame, the allocation cursors move to the start of the next block, whose
 * command count is cleared.
 *
 * ROM: 0x800139D4 (688 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "musyx_native.h"
#include "native/nat_gbi.h"
#include "musyx.h"
#include "native/nat_table.h"


/* block `k` of the current command buffer (also hw_task_submit, which hands the frame's blocks on) (the blocks are 2576 bytes apart; hw.sfd_current is block 0). The buffer is a heap block outside
 * the model's roots, so a block is made as a record the first time it is reached. */
AudioBlock *hw_command_block(u32 k)
{
    return NAT_TABLE_RECORD(AudioBlock, hw.sfd_current, k, 2576u);
}

/* the number of blocks built so far in the buffer: the halfword the word hw.sfd_used_ptr points at (hw.sfd_used0 or sfd_used1) */
#define USED (*hw.sfd_used_ptr)

/* hw_subframe_build: closes the current command block and starts the next */
void hw_subframe_build(u32 output, u16 samples)
{
    u16 i;
    u8 active;
    u32 changed;
    AudioBlock *block;
    active = 0;
    changed = 0;
    for (i = 0; i < hw.voice_count; i++) {
        AudioState *voice = MX_VOICE(i);
        if (voice->changed != 0) {
            voice->changed = 0;
            changed = changed | (1u << (voice->bit_index & 31));
        }
        if (voice->active != 0) {
            hw_voice_build_sfd(voice, samples, active);
            active++;
        }
    }
    block = hw_command_block(USED);
    if (block->count == 0) {
        block->cmd[0].pieces[0].len[0] = 0;
        block->cmd[0].output = output;
    } else {
        NAT_AT(block->cmd, block->count - 1).output = output;
    }
    block->work = gfx_address_of(hw.work_buffer);   /* the command word of the mixer work area */
    block->changed = changed;
    block->loop = hw.delay_loop;
    if (block->loop != NULL) {
        block->sample = (u16)pp_div_s32(hw.delay_position, 192);
        hw.delay_position = hw.delay_position + 192;
        if (hw.delay_position == block->loop->length)
            hw.delay_position = 0;
    }
    USED = (u16)(USED + 1);
    if (USED < hw.sfd_block_count) {
        hw.cmd_cursor = &hw_command_block(USED)->cmd[0];
        hw.cmd_cursor_aligned = hw.cmd_cursor;   /* line aligned: block USED starts 2576 (161 lines) after the line-aligned buffer */
        hw_command_block(USED)->count = 0;
    }
}
