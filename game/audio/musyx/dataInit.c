/*
 * dataInit — MusyX: empties the sample, curve, keymap, layer, SFX and macro
 * registries.
 *
 * Zeroes the entry counts of all six registries, clears the 512-entry macro
 * range index at 0x8003DA28, then calls hw_data_init_noop() (an empty
 * hardware hook).
 *
 * ROM: 0x80017108 (184 bytes)
 */
#include "pp_rt.h"

void pp_dataInit(void);

void pp_dataInit(void)
{
    {
        s32 i;
        pp_st_s32(0x800385A0u, 0);
        pp_st_s32(0x80038608u, 0);
        pp_st_s32(0x8003C610u, 0);
        pp_st_s32(0x8003CE18u, 0);
        pp_st_s32(0x80042228u, 0);
        pp_st_s32(0x8003DA20u, 0);
        for (i = 0; i < 512; ++i)
            {
                pp_st_u16(0x8003DA28u + (u32)i * 4u + 0 /*ResourceRange.count*/, 0);
                pp_st_u16(0x8003DA28u + (u32)i * 4u + 2 /*ResourceRange.first*/, 0);
            }
        pp_call_v(0x80014CF4u, "", "hw_data_init_noop", 0);
    }
}

PPRet pp_thunk_dataInit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_dataInit();
    return r;
}
const PPPortInfo pp_info_dataInit = { "dataInit", 0x80017108u, "", 'v', 32, pp_thunk_dataInit, 'g' };
