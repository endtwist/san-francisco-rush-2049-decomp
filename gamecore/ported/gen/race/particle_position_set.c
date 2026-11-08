/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : particle_position_set
 *   ROM addr : 0x800B821C   size: 172 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/particle_position_set.c (byte-matched; lock src/blob/particle_position_set.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/particle_position_set.c (see docs/058). */
#include "pp_rt.h"

void pp_particle_position_set(s16 arg0);

/* particle_position_set @ 0x800B821C: mechanically ported by port.py */
void pp_particle_position_set(s16 arg0)
{
    {
        s32 i = (s32)(((((((s32)(arg0)) & 1)) ? 0 : (((((s32)(arg0)) & 2)) ? 1 : (((((s32)(arg0)) & 4)) ? 2 : 3)))));
        pp_st_s8(((0x80150B70u + (u32)(i) * 152u) + 148 /*PartSlot.f94*/), ((s8)(i)));
        pp_st_f32(((0x80150B70u + (u32)(i) * 152u) + 36 /*PartSlot.f24*/), 0x0.0p+0f);
        pp_st_f32(((0x80150B70u + (u32)(i) * 152u) + 40 /*PartSlot.f28*/), 0x0.0p+0f);
        pp_st_f32(((0x80150B70u + (u32)(i) * 152u) + 44 /*PartSlot.f2C*/), 0x0.0p+0f);
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(((u32)(0x8011418Cu)))), pp_ai((u32)(((u32)((0x80150B70u + (u32)(i) * 152u))))));
        pp_st_f32(((0x80150B70u + (u32)(i) * 152u) + 144 /*PartSlot.f90*/), 0x0.0p+0f);
    }
}

PPRet pp_thunk_particle_position_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_particle_position_set((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_particle_position_set = { "particle_position_set", 0x800B821Cu, "i", 'v', 32, pp_thunk_particle_position_set, 'g' };
