/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : race_lap_state_reset
 *   ROM addr : 0x800F7EB0   size: 140 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_800F7EB0.c (byte-matched; lock src/blob/func_800F7EB0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/race/race_lap_state_reset.c (see docs/058). */
#include "pp_rt.h"

void pp_race_lap_state_reset(void);

/* race_lap_state_reset @ 0x800F7EB0: mechanically ported by port.py */
void pp_race_lap_state_reset(void)
{
    {
        s32 i;
        s32 j;
        for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
            {
                pp_st_u8(0x80144018u + (u32)i * 1u, 0);
                pp_st_f32(0x80144DA8u + (u32)i * 4u, 5999.999f);
            }
        for (i = 0; i < 3; i++)
            {
                for (j = 0; j < 5; j++)
                    {
                        pp_st_s8(0x80151AC0u + (u32)i * 5u + (u32)j * 1u, -1);
                    }
            }
    }
}

PPRet pp_thunk_race_lap_state_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_lap_state_reset();
    return r;
}
const PPPortInfo pp_info_race_lap_state_reset = { "race_lap_state_reset", 0x800F7EB0u, "", 'v', 32, pp_thunk_race_lap_state_reset, 'g' };
