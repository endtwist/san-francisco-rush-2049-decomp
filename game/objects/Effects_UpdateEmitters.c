/*
 * Effects_UpdateEmitters — per-frame update of the per-view records.
 *
 * For each view record (152 bytes at 0x80150B70, count in the s16 at
 * 0x80151AD0) it saves the position (+36..+44) as the previous position
 * (+84..+92), copies the 3x3 matrix at +0 to +48 and negates four of the copy's
 * elements (+52, +56, +60, +72). While the state word 0x801170FC is 0 it also
 * calls particles_spawn_emitter for that view. After the loop it runs
 * hud_icons_task and audio_doppler_full, passing whether the s16 at 0x80152032
 * is positive.
 *
 * ROM: 0x800B811C (256 bytes)
 */
#include "pp_rt.h"

void pp_Effects_UpdateEmitters(void);

/* Effects_UpdateEmitters @ 0x800B811C */
void pp_Effects_UpdateEmitters(void)
{
    {
        s32 i;
        u32 e;
        u32 b;
        for (i = 0; i < (s16)pp_ld_u16(0x80151AD0u); i++)
            {
                e = 0x80150B70u + (u32)i * 152u;
                b = 0x80150BA0u + (u32)i * 152u;
                pp_st_f32(e + 84 /*.f54*/, pp_ld_f32(e + 36 /*.f24*/));
                pp_st_f32(e + 88 /*.f58*/, pp_ld_f32(e + 40 /*.f28*/));
                pp_st_f32(e + 92 /*.f5C*/, pp_ld_f32(e + 44 /*.f2C*/));
                pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(e), pp_ai(b));
                pp_st_f32(e + 52 /*.f34*/, -pp_ld_f32(e + 52 /*.f34*/));
                pp_st_f32(e + 56 /*.f38*/, -pp_ld_f32(e + 56 /*.f38*/));
                pp_st_f32(e + 60 /*.f3C*/, -pp_ld_f32(e + 60 /*.f3C*/));
                pp_st_f32(e + 72 /*.f48*/, -pp_ld_f32(e + 72 /*.f48*/));
                if (pp_ld_s32(0x801170FCu) == 0)
                    {
                        pp_call_v(0x800B80C8u, "i", "particles_spawn_emitter", 1, pp_ai((u32)i));
                    }
            }
        pp_call_v(0x800B7FF8u, "", "hud_icons_task", 0);
        pp_call_v(0x800B61FCu, "i", "audio_doppler_full", 1, pp_ai((u32)(pp_ld_s16(0x80152032u) > 0)));
    }
}

PPRet pp_thunk_Effects_UpdateEmitters(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_Effects_UpdateEmitters();
    return r;
}
const PPPortInfo pp_info_Effects_UpdateEmitters = { "Effects_UpdateEmitters", 0x800B811Cu, "", 'v', 32, pp_thunk_Effects_UpdateEmitters, 'g' };
