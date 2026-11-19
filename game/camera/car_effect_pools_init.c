/*
 * car_effect_pools_init — initialises the effect pools.
 *
 * Allocates 50 transforms into the table at 0x8013C238, marks the handles of
 * the six per-car effect records (60 bytes at 0x80154FD8) and of the five
 * particle slots of each of the six car particle pools (400 bytes at 0x80154660,
 * offsets 0, 84, 168, 252 and 336) as unused (-1), and clears the s16 at
 * 0x8013C094.
 *
 * Native: the transform table is blast_effects_8013C238[50] (the word is the handle xform_alloc returns, an address the model holds as
 * u32 until the xform pool is typed), the effect records car_effect_recs[] and the particle pools car_particle_pools[] (spec structs,
 * five slot handles each), the slot counter blast_effects.next_slot.
 *
 * ROM: 0x800AF51C (196 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#undef car_effect_pools_init   /* rom_calls.h names the callers' macro; this file defines the function */
#include "native/types.h"
#include "native/nat.h"

void car_effect_pools_init(void);

/* car_effect_pools_init @ 0x800AF51C */
void car_effect_pools_init(void)
{
    s16 i;

    for (i = 0; i < 50; i++)
        blast_effects_8013C238[i].node = (u32)xform_alloc();   /* the transform's handle word: the model holds it as u32 until the xform pool is typed */
    for (i = 0; i < 6; i++) {
        car_effect_recs[i].handle = -1;
        car_particle_pools[i].handle_4 = -1;
        car_particle_pools[i].handle_0 = -1;
        car_particle_pools[i].handle_1 = -1;
        car_particle_pools[i].handle_2 = -1;
        car_particle_pools[i].handle_3 = -1;
    }
    blast_effects.next_slot = 0;
}

PPRet pp_thunk_car_effect_pools_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    car_effect_pools_init();
    return r;
}
const PPPortInfo pp_info_car_effect_pools_init = { "car_effect_pools_init", 0x800AF51Cu, "", 'v', 32, pp_thunk_car_effect_pools_init, 'g' };
