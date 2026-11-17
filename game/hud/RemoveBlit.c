/*
 * RemoveBlit — releases a blit and the blits chained after it.
 *
 * For each blit of the chain (next pointer at +60) it marks the blit's draw slot (0x80140BF0 + 32 * slot) as free (state 2) and puts the blit
 * back in the pool 0x80149450 by swapping it with the last active entry and decrementing the count at 0x80149788.
 *
 * ROM: 0x800B358C (160 bytes)
 */
#include "pp_rt.h"

void pp_RemoveBlit(u32 voice);

void pp_RemoveBlit(u32 voice)
{
    {
        s32 i;
        s32 s;
        while (voice != 0)
            {
                for (i = 0; i < pp_ld_s32(0x80149788u); i++)
                    {
                        if (voice == pp_ld_u32(0x80149450u + (u32)i * 4u))
                            break;
                    }
                if (i)
                    {
                    }
                s = pp_ld_u16(voice + 52 /*Voice.slot*/);
                pp_st_u8(0x80140BF0u + (u32)s * 32u + 22 /*PadConfig.state*/, 2);
                pp_st_s32(0x80149788u, pp_ld_s32(0x80149788u) - 1);
                pp_st_u32(0x80149450u + (u32)i * 4u, pp_ld_u32(0x80149450u + (u32)pp_ld_s32(0x80149788u) * 4u));
                pp_st_u32(0x80149450u + (u32)pp_ld_s32(0x80149788u) * 4u, voice);
                voice = pp_ld_u32(voice + 60 /*Voice.next*/);
            }
    }
}

PPRet pp_thunk_RemoveBlit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_RemoveBlit(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_RemoveBlit = { "RemoveBlit", 0x800B358Cu, "i", 'v', 32, pp_thunk_RemoveBlit, 'g' };
