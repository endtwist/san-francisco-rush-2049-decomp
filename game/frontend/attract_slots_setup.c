/*
 * attract_slots_setup — fills the player slots for a demo race.
 *
 * Stores the owner in 0x8014978C and a player count of 6 (0x801543CA), and sets the six slot records (0x80153E88, 8 bytes each) to owner, ordinal 0..5 and flags 0xB0. It then advances the demo track
 * number (0x801163F4, wrapping at 6) and stores it in the first player record and 0x80150C04, and sets 0x80150F14 to 2.
 *
 * ROM: 0x800EC190 (224 bytes)
 */
#include "pp_rt.h"

void pp_attract_slots_setup(s8 owner);

void pp_attract_slots_setup(s8 owner)
{
    {
        s16 i;
        s16 n;
        s16 v;
        pp_st_s8(0x8014978Cu, owner);
        pp_st_s16(0x801543CAu, 6);
        for (i = 0, n = 0; i < 6; i++)
            {
                if (i >= 6)
                    {
                        pp_st_u8(0x80153E88u + (u32)i * 8u + 6 /*Slot.flags*/, 0);
                        pp_st_s8(0x80153E88u + (u32)i * 8u + 7 /*Slot.index*/, (s8)(i + 6));
                    }
                else
                    {
                        pp_st_s8(0x80153E88u + (u32)i * 8u + 7 /*Slot.index*/, 0);
                        pp_st_s8(0x80153E88u + (u32)i * 8u + 5 /*Slot.ordinal*/, (s8)n++);
                        pp_st_s8(0x80153E88u + (u32)i * 8u + 0 /*Slot.owner*/, pp_ld_s8(0x8014978Cu));
                        pp_st_u8(0x80153E88u + (u32)i * 8u + 6 /*Slot.flags*/, 176);
                    }
            }
        v = (s16)(pp_ld_s16(0x801163F4u) + 1);
        if (v >= 6)
            {
                v = 0;
            }
        pp_st_s8(0x8014A118u, (s8)v);
        pp_st_s8(0x80150C04u, (s8)v);
        pp_st_s8(0x80150F14u, 2);
        pp_st_s16(0x801163F4u, v);
    }
}

PPRet pp_thunk_attract_slots_setup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_attract_slots_setup((s8)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_attract_slots_setup = { "attract_slots_setup", 0x800EC190u, "i", 'v', 32, pp_thunk_attract_slots_setup, 'g' };
