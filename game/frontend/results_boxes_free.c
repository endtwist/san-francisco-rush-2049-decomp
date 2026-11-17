/*
 * results_boxes_free — releases the results screen's boxes and sound handles.
 *
 * Clears the sound handle arrays of the results screen (0x80146208, 0x80149418, 0x80149778, 0x80149798, one pass per player where an array is per player), then sets 0x801148A4 and the next game state
 * (0x801174B8).
 *
 * ROM: 0x800F1114 (252 bytes)
 */
#include "pp_rt.h"

void pp_results_boxes_free(void);

void pp_results_boxes_free(void)
{
    {
        s32 i;
        if (pp_ld_u32(0x80146208u) != 0)
            {
                pp_call_v(0x800DC720u, "i", "sound_handles_array_clear", 1, pp_ai(pp_ld_u32(0x80146208u)));
                pp_st_u32(0x80146208u, 0);
            }
        for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
            {
                if (pp_ld_u32(0x80149418u + (u32)i * 4u) != 0)
                    {
                        pp_call_v(0x800DC720u, "i", "sound_handles_array_clear", 1, pp_ai(pp_ld_u32(0x80149418u + (u32)i * 4u)));
                        pp_st_u32(0x80149418u + (u32)i * 4u, 0);
                    }
            }
        for (i = 0; i < 2; i++)
            {
                if (pp_ld_u32(0x80149778u + (u32)i * 4u) != 0)
                    {
                        pp_call_v(0x800DC720u, "i", "sound_handles_array_clear", 1, pp_ai(pp_ld_u32(0x80149778u + (u32)i * 4u)));
                        pp_st_u32(0x80149778u + (u32)i * 4u, 0);
                    }
            }
        for (i = 0; i < 3; i++)
            {
                if (pp_ld_u32(0x80149798u + (u32)i * 4u) != 0)
                    {
                        pp_call_v(0x800DC720u, "i", "sound_handles_array_clear", 1, pp_ai(pp_ld_u32(0x80149798u + (u32)i * 4u)));
                        pp_st_u32(0x80149798u + (u32)i * 4u, 0);
                    }
            }
        pp_st_u8(0x801148A4u, 0);
        pp_st_s32(0x801174B8u, 8388608);
    }
}

PPRet pp_thunk_results_boxes_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_boxes_free();
    return r;
}
const PPPortInfo pp_info_results_boxes_free = { "results_boxes_free", 0x800F1114u, "", 'v', 32, pp_thunk_results_boxes_free, 'g' };
