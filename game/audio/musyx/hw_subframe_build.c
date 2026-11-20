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
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "musyx_native.h"
#include "rom_calls.h"

void pp_hw_subframe_build(u32 output, u16 samples);

/* block `k` of the current command buffer (the blocks are 2576 bytes apart; hw.sfd_current is block 0). The buffer is a heap block outside
 * the model's roots, so a block is made as a record the first time it is reached. */
static AudioBlock *audio_block(u32 k)
{
    return (AudioBlock *)nat_obj_at(NAT_SID_AudioBlock, MX_ADDR(hw.sfd_current) + k * 2576u);
}

/* the number of blocks built so far in the buffer: the halfword the word hw.sfd_used_ptr points at (hw.sfd_used0 or sfd_used1) */
#define USED (*MX_PTR(u16, hw.sfd_used_ptr))

/* hw_subframe_build @ 0x800139D4 */
void pp_hw_subframe_build(u32 output, u16 samples)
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
            hw_voice_build_sfd(MX_ADDR(voice), samples, active);
            active++;
        }
    }
    block = audio_block(USED);
    if (block->count == 0) {
        block->cmd_status[0] = 0;
        block->cmd_output[0] = output;
    } else {
        NAT_AT(block->cmd_output, block->count - 1) = output;
    }
    block->work = hw.work_buffer;
    block->changed = changed;
    block->loop = hw.delay_loop != 0 ? (AudioLoop *)nat_obj_at(NAT_SID_AudioLoop, hw.delay_loop) : NULL;
    if (block->loop != NULL) {
        block->sample = (u16)pp_div_s32(hw.delay_position, 192);
        hw.delay_position = hw.delay_position + 192;
        if (hw.delay_position == block->loop->length)
            hw.delay_position = 0;
    }
    USED = (u16)(USED + 1);
    if (USED < hw.sfd_block_count) {
        u32 cursor = MX_ADDR(hw.sfd_current) + USED * 2576u + 16;
        hw.cmd_cursor_aligned = cursor & ~15u;
        hw.cmd_cursor = cursor;
        audio_block(USED)->count = 0;
    }
}

PPRet pp_thunk_hw_subframe_build(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_subframe_build(a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_hw_subframe_build = { "hw_subframe_build", 0x800139D4u, "ii", 'v', 32, pp_thunk_hw_subframe_build, 'g' };
