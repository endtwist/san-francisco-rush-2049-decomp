/*
 * car_effect_pools_init — initialises the effect pools.
 *
 * Allocates 50 transforms into the table at 0x8013C238, marks the handles of
 * the six per-car effect records (60 bytes at 0x80154FD8) and of the five
 * particle slots of each of the six car particle pools (400 bytes at 0x80154660,
 * offsets 0, 84, 168, 252 and 336) as unused (-1), and clears the s16 at
 * 0x8013C094.
 *
 * ROM: 0x800AF51C (196 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_car_effect_pools_init(void);

/* car_effect_pools_init @ 0x800AF51C */
void pp_car_effect_pools_init(void)
{
    {
        s16 i;
        u32 p;
        u32 p2;
        u32 p3;
        p = 0x8013C238u;
        for (i = 0; i < 50; i++)
            {
                pp_st_s32(p + (u32)(i * 4) * 1u, xform_alloc());
            }
        p2 = 0x80154FD8u;
        p3 = 0x80154660u;
        for (i = 0; i < 6; i++)
            {
                pp_st_s32(p2 + (u32)(i * 60) * 1u, -1);
                pp_st_s32(p3 + (u32)(i * 400) * 1u + 336 * 1u, -1);
                pp_st_s32(p3 + (u32)(i * 400) * 1u, -1);
                pp_st_s32(p3 + (u32)(i * 400) * 1u + 84 * 1u, -1);
                pp_st_s32(p3 + (u32)(i * 400) * 1u + 168 * 1u, -1);
                pp_st_s32(p3 + (u32)(i * 400) * 1u + 252 * 1u, -1);
            }
        ST(blast_effects.next_slot, 0);
    }
}

PPRet pp_thunk_car_effect_pools_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_effect_pools_init();
    return r;
}
const PPPortInfo pp_info_car_effect_pools_init = { "car_effect_pools_init", 0x800AF51Cu, "", 'v', 32, pp_thunk_car_effect_pools_init, 'g' };
