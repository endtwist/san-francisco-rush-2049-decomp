/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_slots_clear
 *   ROM addr : 0x800B27E4   size: 52 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_800B27E4.c (byte-matched; lock src/blob/func_800B27E4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/car_slots_clear.c (see docs/058). */
#include "pp_rt.h"

void pp_car_slots_clear(s32 arg0);

/* car_slots_clear @ 0x800B27E4: mechanically ported by port.py */
void pp_car_slots_clear(s32 arg0)
{
    {
        s16 i;
        u32 p;
        p = (u32)arg0 + 272 * 1u;
        for (i = 0; i < 21; i++)
            {
                p += 24 * 1u;
                pp_st_s32(p - 4 * 1u, 0);
                pp_st_s16(p - 18 * 1u, -1);
            }
    }
}

PPRet pp_thunk_car_slots_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_slots_clear((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_slots_clear = { "car_slots_clear", 0x800B27E4u, "i", 'v', 32, pp_thunk_car_slots_clear, 'g' };
