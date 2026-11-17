/*
 * particle_position_set — resets one view record.
 *
 * The view index is the lowest set bit of the mask argument (3 if none of the
 * bits 0-2 is set). The record (152 bytes at 0x80150B70) gets its index byte
 * (+148), a zero position (+36..+44), a copy of the identity matrix at
 * 0x8011418C and a zero at +144.
 *
 * ROM: 0x800B821C (172 bytes)
 */
#include "pp_rt.h"

void pp_particle_position_set(s16 arg0);

/* particle_position_set @ 0x800B821C */
void pp_particle_position_set(s16 arg0)
{
    {
        s32 i = (arg0 & 1) ? 0 : ((arg0 & 2) ? 1 : ((arg0 & 4) ? 2 : 3));
        pp_st_s8(0x80150B70u + (u32)i * 152u + 148 /*PartSlot.f94*/, (s8)i);
        pp_st_f32(0x80150B70u + (u32)i * 152u + 36 /*PartSlot.f24*/, 0.0f);
        pp_st_f32(0x80150B70u + (u32)i * 152u + 40 /*PartSlot.f28*/, 0.0f);
        pp_st_f32(0x80150B70u + (u32)i * 152u + 44 /*PartSlot.f2C*/, 0.0f);
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(0x8011418Cu), pp_ai(0x80150B70u + (u32)i * 152u));
        pp_st_f32(0x80150B70u + (u32)i * 152u + 144 /*PartSlot.f90*/, 0.0f);
    }
}

PPRet pp_thunk_particle_position_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_particle_position_set((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_particle_position_set = { "particle_position_set", 0x800B821Cu, "i", 'v', 32, pp_thunk_particle_position_set, 'g' };
