/*
 * mainui_ncols_update — sets the number of visible main-menu columns.
 *
 * Under the graphics lock it selects font 11, then sets ncols to
 * (menu height - 24) / 16, where the height comes from the table at
 * 0x80113E8C indexed by the s16 at 0x80151AD0. The value is lowered to
 * the number of enabled columns plus 2 (columns 0-11, column 8 disabled)
 * when that is smaller, or always when any debug_flags bit of the mask
 * 0x7C03FFFE is set.
 *
 * ROM: 0x800D9058 (328 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "native/nat_lock_ids.h"
s32 pp_text_font_set(s32 selection);

void pp_mainui_ncols_update(void);

void pp_mainui_ncols_update(void)
{
    s32 height = NAT_AT(results_layout, (nplayers - 1) * 4).height;
    s32 count = 2;
    s32 index;

    nat_lock_take(NAT_LOCK_FONT);
    pp_text_font_set(11);
    nat_lock_give(NAT_LOCK_FONT);
    ncols = (s16)pp_div_s32(height - 24, 16);
    for (index = 0; index < 12; index++) {
        if (index != 8)
            count++;
    }
    if (count < ncols || (gstate & 0x7C03FFFEu))
        ncols = (s16)count;
}

PPRet pp_thunk_mainui_ncols_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_mainui_ncols_update();
    return r;
}
const PPPortInfo pp_info_mainui_ncols_update = { "mainui_ncols_update", 0x800D9058u, "", 'v', 32, pp_thunk_mainui_ncols_update, 'g' };
