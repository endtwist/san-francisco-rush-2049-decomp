/*
 * hw_frame_begin — MusyX hardware layer: starts building a new audio frame.
 *
 * Picks the frame buffer for the current buffer index (byte 0x8003829E) and
 * its block counter, resets the record allocation cursors (0x80038030,
 * 0x80038034) to the first command of that buffer and zeroes the block
 * counter and the first block's command count.
 *
 * ROM: 0x80013964 (112 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "musyx_native.h"

void pp_hw_frame_begin(void);

/* Starts a frame of the audio command buffers: the buffer of the current index becomes the current one, its used-block counter (a halfword
 * of the hw block, reached through the address word sfd_used_ptr) and its first halfword are cleared, and the command cursor points 16
 * bytes into the buffer (and the 16-byte aligned cursor at that address rounded down). */
void pp_hw_frame_begin(void)
{
    u32 cursor;
    u8 index = hw.sfd_buffer_index;
    u16 *used = index == 0 ? &hw.sfd_used0 : &hw.sfd_used1;
    u32 buffer = index == 0 ? hw.sfd_buffer0 : hw.sfd_buffer1;
    (void)NAT_IDX(index, 2);
    hw.sfd_used_ptr = used;
    hw.sfd_current = (heap_8010FC80_7744 *)nat_obj_at(NAT_SID_heap_8010FC80_7744, buffer);
    cursor = MX_ADDR(hw.sfd_current) + 16;
    hw.cmd_cursor_aligned = cursor & ~15u;
    hw.cmd_cursor = cursor;
    *hw.sfd_used_ptr = 0;
    hw.sfd_current->counter = 0;   /* the halfword at +0 of the buffer */
    hw.sfd_used_ptr = MX_ADDR(used);
    hw.sfd_current = (AudioBlock *)nat_obj_at(NAT_SID_AudioBlock, buffer);
    cursor = MX_ADDR(hw.sfd_current) + 16;
    hw.cmd_cursor_aligned = cursor & ~15u;
    hw.cmd_cursor = cursor;
    *MX_PTR(u16, hw.sfd_used_ptr) = 0;
    hw.sfd_current->count = 0;   /* the command count of the first block (the halfword at +0 of the buffer) */
}

PPRet pp_thunk_hw_frame_begin(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_frame_begin();
    return r;
}
const PPPortInfo pp_info_hw_frame_begin = { "hw_frame_begin", 0x80013964u, "", 'v', 32, pp_thunk_hw_frame_begin, 'g' };
