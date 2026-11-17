/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; game/tests/oracle_ui/STATUS.md)
 *   function : mainui_ncols_update
 *   ROM addr : 0x800D9058   size: 328 bytes   image: game
 *   source   : SFRush2049-decomp/cloud/work/dot_selector_d9058_20261006/candidate.c : mainui_ncols_update (attempt, slice)
 *   oracle   : PASS 32/32 differentials on game/tests/oracle_ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in game/ai/). Do not edit: fix the override. */
#include "pp_rt.h"

void pp_mainui_ncols_update(void);

/* mainui_ncols_update @ 0x800D9058: mechanically ported by port.py */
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
