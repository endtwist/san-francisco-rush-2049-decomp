/*
 * voiceInitPrioSort — MusyX synth: empties the priority lists.
 *
 * Marks every voice as not in a priority list, clears the 256 per-priority
 * list heads (0x80050548) and the list of used priority levels (head
 * 0x80050A48).
 *
 * ROM: 0x8001EE34 (104 bytes)
 */
#include "pp_rt.h"

void pp_voiceInitPrioSort(void);

void pp_voiceInitPrioSort(void)
{
    {
        u32 i;
        for (i = 0; i < pp_ld_u8(0x8004FA18u); i++)
            {
                pp_st_u16(0x800504C8u + i * 4u + 2 /*ChannelLink_8001EE9C.active*/, 0);
            }
        for (i = 0; i < 256; i++)
            {
                pp_st_u8(0x80050548u + i * 1u, 255);
            }
        pp_st_u16(0x80050A48u, 65535);
    }
}

PPRet pp_thunk_voiceInitPrioSort(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voiceInitPrioSort();
    return r;
}
const PPPortInfo pp_info_voiceInitPrioSort = { "voiceInitPrioSort", 0x8001EE34u, "", 'v', 32, pp_thunk_voiceInitPrioSort, 'g' };
