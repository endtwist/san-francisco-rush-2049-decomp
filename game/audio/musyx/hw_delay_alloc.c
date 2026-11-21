/*
 * hw_delay_alloc — MusyX hardware layer: allocates the delay (echo) buffer.
 *
 * For a non-zero `duration` in milliseconds the length in frames is duration
 * * rate / 1000, rounded up to the next multiple of 192 (a length that is
 * already a multiple gets 192 more). The count goes to 0x800382F4, the
 * 2-byte-per-frame buffer to 0x800382F0 and the active delay pointer
 * 0x800382E8 is cleared. A duration of 0 leaves no buffer.
 *
 * ROM: 0x80010DD8 (168 bytes)
 * dc-direct: 0x8010FC80=memory/resource_alloc_init.c   (the service hook: musyx_hooks.h)
 */
#include "pp_rt.h"
#include "musyx_hooks.h"
#include "native/types.h"

void pp_hw_delay_alloc(u32 rate, u16 duration);

void pp_hw_delay_alloc(u32 rate, u16 duration)
{
    u32 count;
    if (duration != 0) {
        count = pp_div_u32(duration * rate, 1000);
        count = count + (192 - pp_rem_u32(count, 192));
        unk_800382F4 = count;
        hw.delay_loop = 0;
        hw.delay_buffer = mx_alloc(count * 2, 0);
    } else {
        hw.delay_buffer = 0;
    }
}

PPRet pp_thunk_hw_delay_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_delay_alloc(a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_hw_delay_alloc = { "hw_delay_alloc", 0x80010DD8u, "ii", 'v', 32, pp_thunk_hw_delay_alloc, 'g' };
