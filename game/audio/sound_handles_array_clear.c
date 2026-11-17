/*
 * sound_handles_array_clear — releases the blits of one UI box record (the name
 * does not match).
 *
 * Does nothing for a null pointer or when the record's flag byte (+0) is zero.
 * Otherwise removes the five blits whose handles are the words at +12, +16, +20,
 * +24 and +28 (RemoveBlit; handles that are 0 are skipped, the others are
 * zeroed) and clears the flag byte. The record has the layout of the 32-byte
 * entries of the table at 0x80116DE4.
 *
 * ROM: 0x800DC720 (116 bytes)
 */
#include "pp_rt.h"

void pp_sound_handles_array_clear(u32 arg0);

void pp_sound_handles_array_clear(u32 arg0)
{
    {
        s32 temp_a0;
        s32 var_s1;
        u32 var_s0;
        if (arg0 != 0)
            {
                var_s1 = 0;
                var_s0 = arg0;
                if (pp_ld_s8(arg0) != 0)
                    {
                        do
                            {
                                temp_a0 = pp_ld_s32(var_s0 + 12 * 1u);
                                if (temp_a0 != 0)
                                    {
                                        pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai((u32)temp_a0));
                                        pp_st_s32(var_s0 + 12 * 1u, 0);
                                    }
                                var_s1 = var_s1 + 4;
                                var_s0 += 4 * 1u;
                            }
                        while (var_s1 != 20);
                        pp_st_s8(arg0, 0);
                    }
            }
    }
}

PPRet pp_thunk_sound_handles_array_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sound_handles_array_clear(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_sound_handles_array_clear = { "sound_handles_array_clear", 0x800DC720u, "i", 'v', 32, pp_thunk_sound_handles_array_clear, 'g' };
