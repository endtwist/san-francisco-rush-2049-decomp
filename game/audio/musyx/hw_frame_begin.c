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

void pp_hw_frame_begin(void);

void pp_hw_frame_begin(void)
{
    {
        u32 cursor;
        pp_st_u32(0x800382D4u, 0x800382E0u + pp_ld_u8(0x8003829Eu) * 2u);
        pp_st_u32(0x800382D0u, pp_ld_u32(0x800382D8u + pp_ld_u8(0x8003829Eu) * 4u));
        cursor = pp_ld_u32(0x800382D0u) + 16;
        pp_st_u32(0x80038034u, cursor & ~15u);
        pp_st_u32(0x80038030u, cursor);
        pp_st_u16(pp_ld_u32(0x800382D4u), 0);
        pp_st_u16(pp_ld_u32(0x800382D0u), 0);
    }
}

PPRet pp_thunk_hw_frame_begin(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_frame_begin();
    return r;
}
const PPPortInfo pp_info_hw_frame_begin = { "hw_frame_begin", 0x80013964u, "", 'v', 32, pp_thunk_hw_frame_begin, 'g' };
