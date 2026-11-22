/*
 * display_enable — turns the 3D display state on or off.
 *
 * With on set and the display flag clear, it frees the overlay block (under the heap lock) if the byte pp_ovl_flag_b is set, clears that byte,
 * calls sync_maxpath_to_checkpoint and sets the display flag. With on clear and the display flag set, it does the same free using byte
 * pp_ovl_flag_a and clears the display flag.
 *
 * ROM: 0x800C8FA4 (316 bytes)
 * Native: the overlay block is the fixed overlay region of the platform (OVERLAY_BASE, where the overlay loader puts a code overlay); heap_free
 * still takes its N64 address until the heap is converted.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "rom_calls.h"
#undef heap_free
void heap_free(u32 address, s32 tag);
#undef sync_maxpath_to_checkpoint
void sync_maxpath_to_checkpoint(void);

#define OVERLAY_BASE 0x8038A400u   /* the overlay region: loaded and released as one heap block */

void pp_display_enable(s32 on);

static void overlay_release(void)
{
    nat_heap_lock_take();
    heap_free(OVERLAY_BASE, 0);
    nat_heap_lock_give();
}

/* display_enable @ 0x800C8FA4 */
void pp_display_enable(s32 on)
{
    if (on) {
        if (display.enabled == 0) {
            if (pp_ovl_flag_b) {
                overlay_release();
                pp_ovl_flag_b = 0;
            }
            sync_maxpath_to_checkpoint();
            display.enabled = 1;
        }
    } else if (display.enabled) {
        if (pp_ovl_flag_a) {
            overlay_release();
            pp_ovl_flag_a = 0;
        }
        display.enabled = 0;
    }
}

PPRet pp_thunk_display_enable(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_display_enable((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_display_enable = { "display_enable", 0x800C8FA4u, "i", 'v', 32, pp_thunk_display_enable, 'g' };
