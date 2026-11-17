/*
 * vidInit — MusyX synth: initialises the public voice id tables.
 *
 * Resets the id counter (0x80050A4C), empties the sorted list of used ids
 * (0x80050C50) and links the 32 16-byte id nodes from 0x80050A50 into the
 * free list (0x80050C54).
 *
 * ROM: 0x8001E9B0 (240 bytes)
 */
#include "pp_rt.h"

void pp_vidInit(void);

void pp_vidInit(void)
{
    {
        u32 previous;
        s32 i;
        pp_st_u32(0x80050A4Cu, 0);
        pp_st_u32(0x80050C50u, 0);
        pp_st_u32(0x80050C54u, 0x80050A50u);
        previous = 0;
        for (i = 0; i < 32; i++)
            {
                pp_st_u32(0x80050A50u + (u32)i * 16u + 4 /*SequenceNode.previous*/, previous);
                if (previous != 0)
                    pp_st_u32(previous + 0 /*SequenceNode.next*/, 0x80050A50u + (u32)i * 16u);
                previous = 0x80050A50u + (u32)i * 16u;
            }
        pp_st_u32(previous + 0 /*SequenceNode.next*/, 0);
    }
}

PPRet pp_thunk_vidInit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_vidInit();
    return r;
}
const PPPortInfo pp_info_vidInit = { "vidInit", 0x8001E9B0u, "", 'v', 32, pp_thunk_vidInit, 'g' };
