/*
 * car_slots_clear — empties the 21 visual slots of a car record.
 *
 * Starting at arg0+272, for each of 21 slots of 24 bytes it sets the callback
 * word (+20) to 0 and the scene handle (+6) to -1.
 *
 * ROM: 0x800B27E4 (52 bytes)
 */
#include "pp_rt.h"

void pp_car_slots_clear(s32 arg0);

/* car_slots_clear @ 0x800B27E4 */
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
