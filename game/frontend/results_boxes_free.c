/*
 * results_boxes_free — releases the results screen's boxes and sound handles.
 *
 * Clears the sound handle arrays of the results screen (0x80146208, 0x80149418, 0x80149778, 0x80149798, one pass per player where an array is per player), then sets 0x801148A4 and the next game state
 * (0x801174B8).
 *
 * ROM: 0x800F1114 (252 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_results_boxes_free(void);

void pp_results_boxes_free(void)
{
    {
        s32 i;
        if (LD(g_results.sound_handles) != 0)
            {
                ui_box_release(LD(g_results.sound_handles));
                ST(g_results.sound_handles, 0);
            }
        for (i = 0; i < LD(g_num_humans); i++)
            {
                if (pp_ld_u32(0x80149418u + (u32)i * 4u) != 0)
                    {
                        ui_box_release(pp_ld_u32(0x80149418u + (u32)i * 4u));
                        pp_st_u32(0x80149418u + (u32)i * 4u, 0);
                    }
            }
        for (i = 0; i < 2; i++)
            {
                if (pp_ld_u32(0x80149778u + (u32)i * 4u) != 0)
                    {
                        ui_box_release(pp_ld_u32(0x80149778u + (u32)i * 4u));
                        pp_st_u32(0x80149778u + (u32)i * 4u, 0);
                    }
            }
        for (i = 0; i < 3; i++)
            {
                if (pp_ld_u32(0x80149798u + (u32)i * 4u) != 0)
                    {
                        ui_box_release(pp_ld_u32(0x80149798u + (u32)i * 4u));
                        pp_st_u32(0x80149798u + (u32)i * 4u, 0);
                    }
            }
        ST(g_results.started, 0);
        ST(g_gstate_next, 8388608);
    }
}

PPRet pp_thunk_results_boxes_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_boxes_free();
    return r;
}
const PPPortInfo pp_info_results_boxes_free = { "results_boxes_free", 0x800F1114u, "", 'v', 32, pp_thunk_results_boxes_free, 'g' };
