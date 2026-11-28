/*
 * hw_frame_begin — MusyX hardware layer: starts building a new audio frame.
 *
 * Picks the frame buffer for the current buffer index (byte hw.sfd_buffer_index) and
 * its block counter, resets the record allocation cursors (hw.cmd_cursor,
 * hw.cmd_cursor_aligned) to the first command of that buffer and zeroes the block
 * counter and the first block's command count.
 *
 * ROM: 0x80013964 (112 bytes)
 */
#include "native/types.h"
#include "native/array_idx.h"
#include "musyx_native.h"
#include "musyx.h"


/* Starts a frame of the audio command buffers: the buffer of the current index becomes the current one, its used-block counter (a halfword
 * of the hw block, reached through the address word sfd_used_ptr) and its command count are cleared, and the command cursor points at the
 * first command of the buffer's first block (16 bytes into it), the aligned cursor there too (the buffer is line aligned). */
void hw_frame_begin(void)
{
    u8 index = hw.sfd_buffer_index;
    u16 *used = index == 0 ? &hw.sfd_used0 : &hw.sfd_used1;
    AudioBlock *buffer = index == 0 ? hw.sfd_buffer0 : hw.sfd_buffer1;
    (void)ARRAY_IDX(index, 2);
    hw.sfd_used_ptr = used;
    hw.sfd_current = buffer;
    hw.cmd_cursor = &hw.sfd_current->cmd[0];
    hw.cmd_cursor_aligned = hw.cmd_cursor;   /* the cursor rounded down to its 16-byte line: the buffers are line aligned, so the cursor itself */
    *hw.sfd_used_ptr = 0;
    hw.sfd_current->count = 0;   /* the command count of the first block */
}
