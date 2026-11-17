/*
 * road_data_load_and_ai_reset — reloads the track data and clears the AI float tables.
 *
 * Calls road_data_load, then zeroes the three 6-entry f32 arrays at
 * 0x80153F28, 0x80153F48 and 0x80153F68, copies the f32 at 0x801543CC to
 * 0x80154190 and sets the s16 at 0x80154182 to -1.
 *
 * ROM: 0x800BAD58 (136 bytes)
 */
#include "pp_rt.h"

void pp_road_data_load_and_ai_reset(void);

void pp_road_data_load_and_ai_reset(void)
{
    {
        s16 i;
        pp_call_v(0x800BAAA0u, "", "road_data_load", 0);
        for (i = 0; i < 6; i++)
            {
                pp_st_f32(0x80153F28u + (u32)i * 4u, 0.0f);
                pp_st_f32(0x80153F48u + (u32)i * 4u, 0.0f);
                pp_st_f32(0x80153F68u + (u32)i * 4u, 0.0f);
            }
        pp_st_f32(0x80154190u, pp_ld_f32(0x801543CCu));
        pp_st_s16(0x80154182u, -1);
    }
}

PPRet pp_thunk_road_data_load_and_ai_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_road_data_load_and_ai_reset();
    return r;
}
const PPPortInfo pp_info_road_data_load_and_ai_reset = { "road_data_load_and_ai_reset", 0x800BAD58u, "", 'v', 32, pp_thunk_road_data_load_and_ai_reset, 'g' };
