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

void pp_mainui_ncols_update(void);


void pp_mainui_ncols_update(void)
{
    {
        s32 height;
        s32 count;
        s32 index;
        s32 enabled;
        height = pp_ld_s32(0x80113E8Cu + (u32)(pp_ld_s16(0x80151AD0u) * 24) * 4u);
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
        (s32)pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(11));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
        pp_st_s16(0x8014A10Au, (s16)pp_div_s32((s32)((u32)height - 24u), 16));
        count = 2;
        for (index = 0; index < 12; index++)
            {
                enabled = 1;
                if (index == 8)
                    {
                        enabled = 0;
                    }
                if (enabled)
                    {
                        count++;
                    }
            }
        if (count < pp_ld_s16(0x8014A10Au) || (pp_ld_u32(0x801174B4u) & 2080636926u))
            {
                pp_st_s16(0x8014A10Au, (s16)count);
            }
    }
}

PPRet pp_thunk_mainui_ncols_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_mainui_ncols_update();
    return r;
}
const PPPortInfo pp_info_mainui_ncols_update = { "mainui_ncols_update", 0x800D9058u, "", 'v', 32, pp_thunk_mainui_ncols_update, 'g' };
