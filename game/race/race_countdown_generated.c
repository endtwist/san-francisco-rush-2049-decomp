/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : race_countdown
 *   ROM addr : 0x800FBF2C   size: 92 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800FBF2C.c (byte-matched; lock src/blob/func_800FBF2C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/race/race_countdown_generated.c (see docs/058). */
#include "pp_rt.h"

void pp_race_countdown(void);

/* race_countdown @ 0x800FBF2C: mechanically ported by port.py */
void pp_race_countdown(void)
{
    {
        pp_st_s16(0x80152032u, (s16)pp_f2i_s32(pp_call_f(0x80001578u, "", "viGetTimeToDeadline", 0) + pp_ld_f32(0x801247F8u)));
        if (pp_ld_s16(0x80152032u) <= 0)
            {
                pp_st_s32(0x801174B8u, 1048576);
            }
    }
}

PPRet pp_thunk_race_countdown(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_countdown();
    return r;
}
const PPPortInfo pp_info_race_countdown = { "race_countdown", 0x800FBF2Cu, "", 'v', 32, pp_thunk_race_countdown, 'g' };
