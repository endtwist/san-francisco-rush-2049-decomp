/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : race_time_limit
 *   ROM addr : 0x800FBED8   size: 84 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800FBED8.c (byte-matched; lock src/blob/func_800FBED8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/race/race_time_limit.c (see docs/058). */
#include "pp_rt.h"

f32 pp_race_time_limit(void);

/* race_time_limit @ 0x800FBED8: mechanically ported by port.py */
f32 pp_race_time_limit(void)
{
    {
        f32 r;
        if (pp_ld_s32(0x8014A110u) == 2 && pp_ld_s8(0x8014978Cu) >= 0 && pp_ld_s8(0x8014978Cu) < 6)
            {
                r = pp_ld_f32(0x80111754u + (u32)pp_ld_s8(0x8014978Cu) * 4u);
            }
        else
            {
                r = 6.0e2f;
            }
        return r;
    }
}

PPRet pp_thunk_race_time_limit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_race_time_limit();
    return r;
}
const PPPortInfo pp_info_race_time_limit = { "race_time_limit", 0x800FBED8u, "", 'f', 32, pp_thunk_race_time_limit, 'g' };
